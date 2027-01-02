// Surfaces to draw on and to show, in place of DirectDraw: pixels of 32 bits in ordinary memory. One of them is what the window shows (screen.h).
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <mutex>

#include "framework/graphics/direct3d_shared.h"
#include "portable/canvas.h"
#include "portable/objects.h"
#include "portable/screen.h"

namespace portable {
namespace {
using pvzre::graphics::SurfaceDescription;
constexpr int kBadPlace = static_cast<int>(0x88760096);  // DirectDraw's word for a rectangle that is not wholly on the surface
constexpr std::uint32_t kColour = 0xFFFFFF;              // the bits of a pixel that count
enum Ability : int { kBackSurface = 4, kPrimary = 0x200 };
enum Field : int { kAbilities = 1, kHeight = 2, kWidth = 4, kPitch = 8, kPixels = 0x1000 };
constexpr int kColoursInBits = 0x40;

struct Edges {
    int left, top, right, bottom;
    int Width() const { return right - left; }
    int Height() const { return bottom - top; }
};
struct ColourRange { std::uint32_t low, high; };

struct Surface : Object {
    Picture picture;
    int abilities;
    Surface* next = nullptr;  // that changes places with the one shown
    ColourRange clear{1, 0};  // pixels of these colours are left out when asked for; at first none
    Surface(Size size, int abilities);
    bool IsShown() const { return abilities & kPrimary; }
    std::uint32_t* Row(int y) { return picture.pixels.data() + static_cast<std::size_t>(y) * picture.size.width; }
};

// What is shown may be drawn on by the thread of the pointer as well.
std::mutex g_lock;
Surface* g_shown = nullptr;
std::atomic<bool> g_waits = false;  // the next picture is to come with the beat of the screen

// Always as large as the inside of the window.
void FitToWindow(Surface& surface) {
    const Size size = SizeOfPicture();
    if (size.width != surface.picture.size.width || size.height != surface.picture.size.height) surface.picture = Picture(size);
}
void ShowIt() {
    const std::scoped_lock held(g_lock);
    if (!g_shown) return;
    WaitForScreen(g_waits.exchange(false));
    ShowNow(g_shown->picture);
}
void ShowChanged() {
    if (SDL_IsMainThread()) ShowIt();
    else ShowSoon(ShowIt);
}

// ---- copying
Edges Whole(const Surface& surface) { return {0, 0, surface.picture.size.width, surface.picture.size.height}; }
Edges Moved(const Edges& edges, Corner by) { return {edges.left - by.x, edges.top - by.y, edges.right - by.x, edges.bottom - by.y}; }
bool IsWithin(const Edges& edges, Size size) { return edges.left >= 0 && edges.top >= 0 && edges.right <= size.width && edges.bottom <= size.height; }

// The places on what is shown are those of the desktop; of them only the part inside of the window exists here.
struct Area {
    Edges edges;
    bool isGood;
    Area(const Surface& surface, const Edges* wanted) : edges(wanted ? *wanted : Whole(surface)), isGood(true) {
        if (surface.IsShown()) {
            isGood = IsWithin(edges, SizeOfDesktop());
            if (wanted) edges = Moved(edges, CornerOfPicture());
        } else isGood = IsWithin(edges, surface.picture.size);
        isGood = isGood && edges.Width() > 0 && edges.Height() > 0;
    }
};
void CopyPixels(Surface& to, const Edges& there, Surface& from, const Edges& here, bool leavesOut) {
    const Size toSize = to.picture.size, fromSize = from.picture.size;
    const int width = there.Width(), height = there.Height();
    const int firstX = std::max(0, -there.left), lastX = std::min(width, toSize.width - there.left);
    const bool isSameWidth = here.Width() == width, isPlain = isSameWidth && !leavesOut && here.left + firstX >= 0 && here.left + lastX <= fromSize.width && firstX < lastX;
    const bool isUpward = &to == &from && there.top > here.top;  // onto itself: no row is read after it was written
    for (int i = 0; i < height; ++i) {
        const int line = isUpward ? height - 1 - i : i, y = there.top + line;
        const int fromY = here.top + static_cast<int>(std::int64_t{line} * here.Height() / height);
        if (y < 0 || y >= toSize.height || fromY < 0 || fromY >= fromSize.height) continue;
        std::uint32_t* const target = to.Row(y);
        const std::uint32_t* const source = from.Row(fromY);
        if (isPlain) {
            std::memmove(target + there.left + firstX, source + here.left + firstX, static_cast<std::size_t>(lastX - firstX) * sizeof *source);
            continue;
        }
        for (int x = firstX; x < lastX; ++x) {
            const int fromX = here.left + (isSameWidth ? x : static_cast<int>(std::int64_t{x} * here.Width() / width));
            if (fromX < 0 || fromX >= fromSize.width) continue;
            const std::uint32_t pixel = source[fromX], colour = pixel & kColour;
            if (!leavesOut || colour < from.clear.low || colour > from.clear.high) target[there.left + x] = pixel;
        }
    }
}
int Copy(Surface* to, const Edges* there, Surface* from, const Edges* here, std::uint32_t how, const void*) {
    constexpr std::uint32_t kLeavesOut = 0x8000;
    if (!to || !from) return kFailed;
    const bool touchesShown = to->IsShown() || from->IsShown();
    {
        std::unique_lock held(g_lock, std::defer_lock);
        if (touchesShown) held.lock();
        for (Surface* const surface : {to, from})
            if (surface->IsShown()) FitToWindow(*surface);
        const Area target(*to, there), source(*from, here);
        if (!target.isGood || !source.isGood) return kBadPlace;
        CopyPixels(*to, target.edges, *from, source.edges, (how & kLeavesOut) != 0);
    }
    if (to->IsShown()) ShowChanged();
    return kWentWell;
}
int ChangePlaces(Surface* shown, void*, int) {
    if (!shown->next) return kFailed;
    {
        const std::scoped_lock held(g_lock);
        std::swap(shown->picture, shown->next->picture);
    }
    ShowChanged();
    return kWentWell;
}

// ---- what a surface says of itself
void Tell(const Surface& surface, SurfaceDescription* description, void* bits) {
    SurfaceDescription facts{};
    facts.size = description->size;
    facts.flags = kAbilities | kHeight | kWidth | kPitch | kPixels;
    const bool isLocked = bits != nullptr;
    const Size size = surface.IsShown() && !isLocked ? SizeOfDesktop() : surface.picture.size;
    facts.width = size.width;
    facts.height = size.height;
    facts.pitch = surface.picture.size.width * static_cast<int>(sizeof(std::uint32_t));
    facts.bits = static_cast<unsigned char*>(bits);
    facts.pixels = {sizeof facts.pixels, kColoursInBits, 0, 32, 0xFF0000, 0xFF00, 0xFF, 0};
    facts.abilities = surface.abilities;
    std::memcpy(description, &facts, std::min(static_cast<std::size_t>(description->size), sizeof facts));
}
int Describe(const Surface* surface, SurfaceDescription* description) {
    Tell(*surface, description, nullptr);
    return kWentWell;
}
int Lock(Surface* surface, const Edges* part, SurfaceDescription* description, int, void*) {
    std::uint32_t* const first = part ? surface->Row(part->top) + part->left : surface->Row(0);
    Tell(*surface, description, first);
    return kWentWell;
}
int Unlock(Surface*, void*) { return kWentWell; }
int SetClearColour(Surface* surface, int, const ColourRange* range) {
    surface->clear = range ? ColourRange{range->low & kColour, range->high & kColour} : ColourRange{1, 0};
    return kWentWell;
}
int SetClipper(Surface*, void*) { return kWentWell; }  // what lies outside of the window is left out in any case
int NextSurface(Surface* surface, const int*, void** next) {
    if (!surface->next) return kFailed;
    Hold(surface->next);
    *next = surface->next;
    return kWentWell;
}
int GetCanvas(Surface* surface, void** canvas) {
    *canvas = new Canvas(surface->picture.pixels.data(), surface->picture.size);
    return kWentWell;
}
int GiveCanvasBack(Surface*, Canvas* canvas) {
    delete canvas;
    return kWentWell;
}

void* const* SurfaceTable() {
    static const auto table = MakeTable<49>({
        {kAskFor, AnswerSelf}, {kHold, Hold}, {kLeave, LeaveObject}, {0x14, Copy}, {0x2C, ChangePlaces}, {0x30, NextSurface}, {0x44, GetCanvas}, {0x58, Describe}, {0x64, Lock}, {0x68, GiveCanvasBack},
        {0x70, SetClipper}, {0x74, SetClearColour}, {0x80, Unlock},
    });
    return table.data();
}
void EndSurface(Object* object) {
    auto* const surface = static_cast<Surface*>(object);
    if (surface == g_shown) {
        const std::scoped_lock held(g_lock);
        g_shown = nullptr;
    }
    if (surface->next) LeaveObject(surface->next);
    delete surface;
}
Surface::Surface(Size size, int abilities) : Object(SurfaceTable(), EndSurface), picture(size), abilities(abilities) {}

// ---- keeps drawing inside of a window; here every picture stays there anyway
int SetWindow(Object*, int, void*) { return kWentWell; }
Object* NewClipper() {
    static const auto table = MakeTable<9>({{kAskFor, AnswerSelf}, {kHold, Hold}, {kLeave, LeaveObject}, {0x20, SetWindow}});
    return new Object(table.data(), [](Object* clipper) { delete clipper; });
}

// ---- the device
int MakeClipper(Object*, int, void** clipper, void*) {
    *clipper = NewClipper();
    return kWentWell;
}
int MakeSurface(Object*, const SurfaceDescription* wanted, void** surface, void*) {
    const bool isShown = wanted->abilities & kPrimary;
    const Size size = isShown ? SizeOfPicture() : Size{wanted->width, wanted->height};
    if (size.width <= 0 || size.height <= 0) return kFailed;
    auto* const made = new Surface(size, wanted->abilities);
    constexpr int kHasNext = 0x20;
    if (isShown) {
        if (wanted->flags & kHasNext) made->next = new Surface(size, kBackSurface);
        const std::scoped_lock held(g_lock);
        g_shown = made;
    }
    *surface = made;
    return kWentWell;
}
int ShowOrdinary(Object*) { return kWentWell; }
int Cooperate(Object*, void*, int) { return kWentWell; }
int SetScreenSize(Object*, int width, int height, int, int, int) {
    FillScreen({width, height});
    return kWentWell;
}
int RestoreScreen(Object*) {
    LeaveScreen();
    return kWentWell;
}
int TellBeat(Object*, int* beat) {
    *beat = BeatOfScreen();
    return *beat > 0 ? kWentWell : kFailed;
}
int NoRay(Object*, int*) { return kFailed; }  // where the screen's ray is nobody knows any more; then the game waits as below
int WaitForBeat(Object*, int, void*) {
    g_waits = true;
    return kWentWell;
}

int AskDevice(Object* device, const void* kind, void** other) {
    constexpr std::uintptr_t kDirect3D = 0x6FCEEC;
    constexpr std::size_t kKindBytes = 16;
    if (std::memcmp(kind, reinterpret_cast<const void*>(pvzre::InPlayerCopy(kDirect3D)), kKindBytes) != 0) return AnswerSelf(device, kind, other);
    *other = nullptr;
    return kNoSuchKind;  // the card does not draw yet; the game does it by itself then
}
Object* NewDevice() {
    static const auto table = MakeTable<32>({
        {kAskFor, AskDevice}, {kHold, Hold}, {kLeave, LeaveObject}, {0x10, MakeClipper}, {0x18, MakeSurface}, {0x28, ShowOrdinary}, {0x3C, TellBeat}, {0x40, NoRay}, {0x4C, RestoreScreen},
        {0x50, Cooperate}, {0x54, SetScreenSize}, {0x58, WaitForBeat},
    });
    return new Object(table.data(), [](Object* device) { delete device; });
}
int Start(const void*, void** device, void*) {
    *device = NewDevice();
    return kWentWell;
}
int StartNewer(const void*, void** device, const void*, void*) {
    *device = NewDevice();
    return kWentWell;
}
}  // namespace

int NotAnswered() {
    SDL_Log("The game has asked DirectX for something that there is no answer for.");
    return kNotAnswered;
}

Functions DirectDrawLibrary() {
    static const Named kFunctions[] = {{"DirectDrawCreate", Start}, {"DirectDrawCreateEx", StartNewer}};
    return kFunctions;
}
}  // namespace portable
