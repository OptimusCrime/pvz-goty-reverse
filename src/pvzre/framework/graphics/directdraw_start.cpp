// Starting DirectDraw for the window or the whole screen: sizes and proportions, the surfaces, how the screen keeps colours (re/framework_pixels.md).
#include <algorithm>
#include <bit>
#include <climits>
#include <cstring>

#include "framework/graphics/directdraw_shared.h"

namespace pvzre::graphics {
void DDInterface_CleanUp(DDInterface* drawing);
bool DDInterface_SetErrorText(DDInterface* drawing, int answer, const char* what);
int DDInterface_CreateSurface(DDInterface* drawing, const SurfaceDescription* wanted, void** surface, void* outer);
void DDInterface_ClearSurface(DDInterface* drawing, void* surface);
bool DDInterface_TestDirect3D(DDInterface* drawing, void* window);
void DDInterface_MakeDrawSurface(DDInterface* drawing, int width, int height);
void DDInterface_SetVideoOnlyDraw(DDInterface* drawing, bool inVideo);
bool D3DInterface_InitFromDirectDraw(D3DInterface* card, const DDInterface* drawing);

namespace {
// Names of the calls for error messages and lines for the debugger, in the original's own data.
enum class Words : std::uintptr_t {
    Create = 0x6FCF0C, CreateEx = 0x6FCF20, FindOld = 0x6FCFDC, Wanted = 0x6FCFFC, Shape = 0x6FD028, Window = 0x6FD054, WindowPrimary = 0x6FD080, WindowDrawing = 0x6FD0A0, WindowClipper = 0x6FD0C4, Screen = 0x6FD0DC, Shown = 0x6FD108,
    TakeScreen = 0x6FD134, SetMode = 0x6FD154, ScreenPrimary = 0x6FD170, NextSurface = 0x6FD194, ScreenDrawing = 0x6FD1A8, ScreenClipper = 0x6FD1D0, Buffer = 0x6FD1EC, OldCursor = 0x6FD218, NewCursor = 0x6FD234, NoCard = 0x6FD250
};
const char* Letters(Words words) { return reinterpret_cast<const char*>(words); }

THIS_AND(0x612320, void, Ratio_Set, (Proportion* proportion, int across, int down), STACK(2) STACK(1))
THIS_AND(0x421880, void, String_AppendString, (Text* text, const Text* more), STACK(1))
ORIGINAL(0x6A00DB, void, Array_Free, (void* block), STACK(0))
ORIGINAL(0x68EAD7, void*, Array_New, (std::uint32_t bytes), STACK(0))
ORIGINAL(0x605240, void, Debug_OutputFormat, (const char* pattern, int first, int second, int third, int fourth), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
void Tell(Words words, int width, int height, const Proportion& proportion) { Debug_OutputFormat(Letters(words), width, height, proportion.across, proportion.down); }

bool Fails(DDInterface* drawing, int answer, Words what) { return DDInterface_SetErrorText(drawing, answer, Letters(what)); }

struct WindowFacts { int size; Edges outside, inside; int style, moreStyle, unused[4]; };  // as Windows tells them
static_assert(offsetof(WindowFacts, style) == 0x24 && sizeof(WindowFacts) == 0x3C);

// The starting function's answer; nothing if the newer DirectDraw is there but not its older side.
struct Started { DrawingStart result; int answer; };
Started StartDirectDraw(DDInterface* drawing) {
    void** const create = reinterpret_cast<void**>(0x731CC0);
    void** const createEx = reinterpret_cast<void**>(0x731CC4);  // of newer systems
    if (!*createEx) return {DrawingStart::Fine, CallLibrary<int>(create, 0, nullptr, &drawing->oldDirectDraw, nullptr)};
    const void* const kNewKind = reinterpret_cast<const void*>(0x6FCEBC);
    const void* const kOldKind = reinterpret_cast<const void*>(0x6FCEAC);
    int answer = CallLibrary<int>(createEx, 0, nullptr, &drawing->directDraw, kNewKind, nullptr);
    if (Fails(drawing, answer, Words::CreateEx)) return {DrawingStart::NoDrawing, answer};
    answer = CallDirectX(drawing->directDraw, kAskFor, kOldKind, &drawing->oldDirectDraw);
    if (Fails(drawing, answer, Words::FindOld)) return {DrawingStart::NoDrawing, answer};
    return {DrawingStart::Fine, answer};
}

// What the program wants and what the screen has; at first the picture is shown as large as it is.
void Measure(DDInterface* drawing, void* window, bool inWindow) {
    constexpr int kScreenWidth = 0, kScreenHeight = 1;
    Edges inside;
    CallWindows(WindowsCall::Inside, window, &inside);
    drawing->window = window;
    drawing->width = OfApp<int>(drawing, AppField::Width);
    drawing->height = OfApp<int>(drawing, AppField::Height);
    Ratio_Set(&drawing->proportion, drawing->width, drawing->height);
    drawing->screenWidth = CallWindows(WindowsCall::Measure, kScreenWidth);
    drawing->screenHeight = CallWindows(WindowsCall::Measure, kScreenHeight);
    Ratio_Set(&drawing->screenProportion, drawing->screenWidth, drawing->screenHeight);
    drawing->fullWidth = drawing->width;
    drawing->fullHeight = drawing->height;
    drawing->fullProportion = drawing->proportion;
    drawing->shown = {0, 0, drawing->width, drawing->height};
    OfApp<Rect>(drawing, AppField::Area) = drawing->shown;
    drawing->wantedBits = OfApp<int>(drawing, AppField::ColourBits);
    drawing->inWindow = inWindow;
    drawing->cursorShown = false;
}

// The window becomes as wide as the wanted proportion says, about the same middle.
void WidenWindow(DDInterface* drawing, void* window) {
    const Proportion wanted = OfApp<Proportion>(drawing, AppField::Shape);
    drawing->hasEdges = true;
    drawing->fullWidth = drawing->height * wanted.across / wanted.down;
    drawing->fullHeight = drawing->height;
    drawing->fullProportion = wanted;

    WindowFacts facts;
    Edges place;
    CallWindows(WindowsCall::About, window, &facts);
    CallWindows(WindowsCall::Inside, window, &place);
    Point corner{place.left, place.top};
    CallWindows(WindowsCall::ToScreen, window, &corner);
    place.left = corner.x - (drawing->fullWidth - drawing->width) / 2;
    place.top = corner.y - (drawing->fullHeight - drawing->height) / 2;
    place.right = place.left + drawing->fullWidth;
    place.bottom = place.top + drawing->fullHeight;
    CallWindows(WindowsCall::WithFrame, &place, facts.style, 0, facts.moreStyle);
    CallWindows(WindowsCall::MoveWindow, window, std::max(place.left, 0), std::max(place.top, 0), place.right - place.left, place.bottom - place.top, 0);

    if (OfApp<bool>(drawing, AppField::KeepsShape)) {
        drawing->width = drawing->fullWidth;
        drawing->height = drawing->fullHeight;
        drawing->proportion = drawing->fullProportion;
        drawing->shown = {0, 0, drawing->fullWidth, drawing->fullHeight};
    } else drawing->shown = {(drawing->fullWidth - drawing->width) / 2, 0, drawing->width, drawing->height};
}

// The card stretches the picture over a screen of another proportion or a smaller one: as wide as fits, or drawn wider at once.
void FitToScreen(DDInterface* drawing) {
    drawing->hasEdges = true;
    drawing->fullWidth = drawing->screenWidth;
    drawing->fullHeight = drawing->screenHeight;
    drawing->fullProportion = drawing->screenProportion;
    if (OfApp<bool>(drawing, AppField::KeepsShape)) {
        const Proportion own = drawing->proportion, full = drawing->fullProportion;
        const bool isWider = full.across * own.down / full.down > own.across || full.across > own.across * full.down / own.down;
        if (isWider) drawing->proportion = full;
        drawing->width = drawing->height * drawing->proportion.across / drawing->proportion.down;
        drawing->shown = {0, 0, drawing->fullWidth, drawing->fullHeight};
    } else {
        const int width = std::min(drawing->width * drawing->fullHeight / drawing->height, drawing->fullWidth);
        drawing->shown = {(drawing->fullWidth - width) / 2, 0, width, drawing->fullHeight};
    }
}

bool MakeDrawing(DDInterface* drawing, Words what) {
    const SurfaceDescription wanted = Describe(drawing->width, drawing->height, DrawingAbilities(drawing));
    return !Fails(drawing, DDInterface_CreateSurface(drawing, &wanted, &drawing->drawSurface, nullptr), what);
}
// What is copied to the screen stays inside of the window.
bool KeepInside(DDInterface* drawing, void* window, Words what) {
    void* clipper;
    if (Fails(drawing, CallDirectX(drawing->oldDirectDraw, kMakeClipper, 0, &clipper, nullptr), what)) return false;
    if (CallDirectX(clipper, kClipperSetWindow, 0, window) >= 0) CallDirectX(drawing->primary, kSurfaceSetClipper, clipper);
    CallDirectX(clipper, kRelease);
    return true;
}
SurfaceDescription DescribePrimary(const DDInterface* drawing, int flags, int abilities) {
    SurfaceDescription wanted = Describe(0, 0, abilities | (drawing->usesCard ? kFor3D : 0));
    wanted.flags = flags;
    wanted.backSurfaces = 1;
    return wanted;
}

DrawingStart StartInWindow(DDInterface* drawing, void* window) {
    const Proportion& wanted = OfApp<Proportion>(drawing, AppField::Shape);
    Tell(Words::Shape, wanted.across, wanted.down, {});
    if (OfApp<bool>(drawing, AppField::HasShape) && drawing->proportion != wanted) WidenWindow(drawing, window);
    Tell(Words::Window, drawing->fullWidth, drawing->fullHeight, drawing->fullProportion);
    CallDirectX(drawing->oldDirectDraw, kSetCooperation, window, kOrdinaryWindow);

    const SurfaceDescription primary = DescribePrimary(drawing, kHasAbilities, kPrimary);
    const int answer = DDInterface_CreateSurface(drawing, &primary, &drawing->primary, nullptr);
    if (answer == kWrongPixels) return DrawingStart::WrongColours;
    if (Fails(drawing, answer, Words::WindowPrimary) || !MakeDrawing(drawing, Words::WindowDrawing)) return DrawingStart::NoSurface;
    if (!KeepInside(drawing, window, Words::WindowClipper)) return DrawingStart::Failed;
    Edges inside;
    CallWindows(WindowsCall::Inside, drawing->window, &inside);
    if (inside.right != drawing->width || inside.bottom != drawing->height) DDInterface_MakeDrawSurface(drawing, inside.right, inside.bottom);
    return DrawingStart::Fine;
}

DrawingStart StartOnScreen(DDInterface* drawing, void* window) {
    Tell(Words::Screen, drawing->screenWidth, drawing->screenHeight, drawing->screenProportion);
    if (drawing->usesCard && (drawing->proportion != drawing->screenProportion || drawing->fullWidth > drawing->screenWidth || drawing->fullHeight > drawing->screenHeight)) FitToScreen(drawing);
    Tell(Words::Shown, drawing->fullWidth, drawing->fullHeight, drawing->fullProportion);
    if (Fails(drawing, CallDirectX(drawing->oldDirectDraw, kSetCooperation, window, kWholeScreen), Words::TakeScreen)) return DrawingStart::NoWholeScreen;
    if (Fails(drawing, CallDirectX(drawing->oldDirectDraw, kSetScreenMode, drawing->fullWidth, drawing->fullHeight, drawing->wantedBits), Words::SetMode)) return DrawingStart::NoScreenMode;

    const SurfaceDescription primary = DescribePrimary(drawing, kHasAbilities | kHasBackSurfaces, kPrimary | kFlips | kOfSeveral);
    if (Fails(drawing, DDInterface_CreateSurface(drawing, &primary, &drawing->primary, nullptr), Words::ScreenPrimary)) return DrawingStart::NoSurface;
    const int next = kBackSurface;
    if (Fails(drawing, CallDirectX(drawing->primary, kSurfaceNext, &next, &drawing->videoSurface), Words::NextSurface)) return DrawingStart::NoSurface;
    drawing->otherScreenImage = NewSurfaceImage(drawing);
    CallVirtual<void>(drawing->otherScreenImage, kImageSetSurface, drawing->videoSurface);
    if (drawing->hasEdges) {
        DDInterface_ClearSurface(drawing, drawing->primary);
        DDInterface_ClearSurface(drawing, drawing->videoSurface);
    }
    if (!MakeDrawing(drawing, Words::ScreenDrawing)) return DrawingStart::NoSurface;
    if (!KeepInside(drawing, window, Words::ScreenClipper)) return DrawingStart::Failed;
    if (!OfApp<bool>(drawing, AppField::HasBorder)) CallDirectX(drawing->oldDirectDraw, kShowOrdinarySurface);
    return DrawingStart::Fine;
}

// How often the screen shows a picture: a screen outside of the usual is not followed.
void AskFrequency(DDInterface* drawing) {
    constexpr int kLeast = 60, kMost = 100, kMillisecondsPerSecond = 1000;
    const auto use = [&](int frequency) {
        OfApp<bool>(drawing, AppField::TooSlow) = true;
        drawing->frequency = frequency;
    };
    const int answer = CallDirectX(drawing->oldDirectDraw, kAskFrequency, &drawing->frequency);
    if (answer < 0 || static_cast<unsigned>(drawing->frequency) < kLeast) use(kLeast);
    else if (static_cast<unsigned>(drawing->frequency) > kMost) use(kMost);
    drawing->millisecondsPerFrame = kMillisecondsPerSecond / static_cast<unsigned>(drawing->frequency);
}

bool MakeCursorSurfaces(DDInterface* drawing) {
    const SurfaceDescription wanted = Describe(drawing->cursorWidth, drawing->cursorHeight, kOffScreen | kInMainMemory);
    constexpr Words kNames[] = {Words::OldCursor, Words::NewCursor};
    for (int i = 0; i < 2; ++i)
        if (Fails(drawing, DDInterface_CreateSurface(drawing, &wanted, &drawing->cursorSurfaces[i], nullptr), kNames[i])) return false;
    for (int i = 0; i < 2; ++i) {
        drawing->cursorImages[i] = NewSurfaceImage(drawing);
        CallVirtual<void>(drawing->cursorImages[i], kImageSetSurface, drawing->cursorSurfaces[i]);
        CallVirtual<void>(drawing->cursorImages[i], kImageClear, 0, 0);
    }
    return true;
}

// The places of red, green and blue in the screen's pixels, and tables for adding and for shades of them.
bool ReadColours(DDInterface* drawing) {
    SurfaceDescription screen{};
    screen.size = kOldDescriptionSize;
    screen.flags = kHasPixels | kHasHeight | kHasWidth;
    CallDirectX(drawing->primary, kSurfaceDescribe, &screen);
    if (screen.pixels.bits != 16 && screen.pixels.bits != 32) return false;
    drawing->pixelBits = screen.pixels.bits;
    const int masks[] = {screen.pixels.red, screen.pixels.green, screen.pixels.blue};
    for (int i = 0; i < 3; ++i) {
        const auto mask = drawing->colourMasks[i] = static_cast<std::uint32_t>(masks[i]);
        if (mask == 0) continue;  // what was there stays
        drawing->colourShifts[i] = std::countr_zero(mask);
        drawing->colourBits[i] = std::bit_width(mask) - drawing->colourShifts[i];
    }
    for (int* limit : drawing->limits) Array_Free(limit);
    int most[3];
    for (int i = 0; i < 3; ++i) {
        most[i] = (1 << (drawing->colourBits[i] & 31)) - 1;
        drawing->limits[i] = static_cast<int*>(Array_New((2 * most[i] + 1) * sizeof(int)));
    }
    for (int i = 0; i < 3; ++i)
        for (int sum = 0; sum <= 2 * most[i]; ++sum) drawing->limits[i][sum] = std::min(sum, most[i]);
    constexpr std::uint32_t kFull = 255;
    for (std::uint32_t part = 0; part <= kFull; ++part)
        for (int i = 0; i < 3; ++i) drawing->shades[i][part] = part * drawing->colourMasks[i] / kFull & drawing->colourMasks[i];
    return true;
}
}  // namespace

DrawingStart DDInterface_Init(DDInterface* drawing, void* window, bool inWindow) {
    constexpr int kCardWasTested = 0x160;  // of the program: it writes down what the test found
    const Held held(&drawing->busy);
    drawing->ready = false;
    DDInterface_CleanUp(drawing);
    const Started started = StartDirectDraw(drawing);
    if (started.result != DrawingStart::Fine) return started.result;
    if (DDInterface_TestDirect3D(drawing, window) && drawing->tester->works) CallVirtual<void>(drawing->app, kCardWasTested);
    Measure(drawing, window, inWindow);
    Tell(Words::Wanted, drawing->width, drawing->height, drawing->proportion);
    if (Fails(drawing, started.answer, Words::Create)) return DrawingStart::NoDrawing;

    const DrawingStart surfaces = inWindow ? StartInWindow(drawing, window) : StartOnScreen(drawing, window);
    if (surfaces != DrawingStart::Fine) return surfaces;
    Tell(Words::Buffer, drawing->width, drawing->height, drawing->proportion);
    AskFrequency(drawing);
    if (!MakeCursorSurfaces(drawing)) return DrawingStart::NoSurface;
    if (drawing->primary && !ReadColours(drawing)) return DrawingStart::WrongColours;
    DDInterface_SetVideoOnlyDraw(drawing, drawing->drawsInVideo);
    if (drawing->usesCard && !D3DInterface_InitFromDirectDraw(drawing->card, drawing)) {
        String_AssignLetters(&drawing->error, Letters(Words::NoCard));
        String_AppendString(&drawing->error, &g_lastError);
        return DrawingStart::NoCard;
    }
    ++drawing->starts;
    drawing->ready = true;
    return DrawingStart::Fine;
}
REPLACE(0x562B40, 8, DDInterface_Init, ecx, s0, s1)
}  // namespace pvzre::graphics
