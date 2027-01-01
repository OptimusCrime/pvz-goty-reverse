// The window's surfaces in DirectDraw: making and giving them back, the picture of the screen, the test of the card (re/framework_pixels.md).
#include <algorithm>
#include <cstring>

#include "framework/tables/picture_tables.h"
#include "framework/tables/virtual_call.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/graphics/directdraw_shared.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"

namespace pvzre {  // written elsewhere
void CriticalSection_Destruct(void* section);
void* CriticalSection_Construct(void* section);
}  // namespace pvzre

namespace pvzre::graphics {
struct NativeDisplay;
NativeDisplay* NativeDisplay_Construct(NativeDisplay* display);
void NativeDisplay_Destruct(NativeDisplay* display);
D3DInterface* D3DInterface_Construct(D3DInterface* card);
void D3DInterface_CleanUp(D3DInterface* card);
void D3DInterface_RemoveImage(D3DInterface* card, PixelImage* image);
Tester* D3DTester_Construct(Tester* tester);
void D3DTester_SetMemoryLimits(Tester* tester, int least, int wanted);
bool D3DTester_HasNoErrorText(const Tester* tester);

void DDInterface_DrawCursor(DDInterface* drawing, void* surface, bool onScreen);
void DDInterface_MoveCursor(DDInterface* drawing, void* surface, bool onScreen, int x, int y);

namespace {
constexpr GamePlace<void> kDrawingTable{0x6FDE7C};
constexpr int kUsualFrequency = 60, kMillisecondsPerSecond = 1000, kUsualCursorSide = 64;

inline void CriticalSection_Construct(CriticalSection* section) { return Same<void>(static_cast<void* (*)(void*)>(pvzre::CriticalSection_Construct), section); }
inline void CriticalSection_Destruct(CriticalSection* section) { return Same<void>(static_cast<void (*)(void*)>(pvzre::CriticalSection_Destruct), section); }
inline void Images_Find(ImageSet* images, TreePlace<ImageSet::Node>* place, PixelImage* const* image) { return Same<void>(containers::NumberSet_Find, images, place, image); }
inline void Images_Erase(ImageSet* images, TreePlace<ImageSet::Node>* next, TreePlace<ImageSet::Node> place) {
    containers::NumberSet_Erase(reinterpret_cast<containers::NumberSet*>(images), reinterpret_cast<containers::NumberSet::Place*>(next), containers::PlaceAt<containers::NumberSet::Place>(place.owner, place.node));
}

constexpr int kLockToWrite = 0x21;

template <class Object> void Destroy(Object*& object) {
    if (object) CallVirtual(object, &DeletableTable::Delete, 1);
    object = nullptr;
}
}  // namespace

DDInterface* DDInterface_Construct(DDInterface* drawing, char* app) {
    NativeDisplay_Construct(reinterpret_cast<NativeDisplay*>(drawing));
    drawing->table = kDrawingTable;
    CriticalSection_Construct(&drawing->busy);
    for (Proportion* proportion : {&drawing->proportion, &drawing->screenProportion, &drawing->fullProportion}) *proportion = {1, 1};
    drawing->shown = {};
    Images_Construct(&drawing->images, &kEmpty, &kEmpty);
    MakeEmpty(drawing->error);
    drawing->app = app;
    drawing->primary = drawing->drawSurface = drawing->videoSurface = drawing->oldDirectDraw = drawing->directDraw = nullptr;
    drawing->screenImage = drawing->otherScreenImage = nullptr;
    std::fill(std::begin(drawing->limits), std::end(drawing->limits), nullptr);
    drawing->ready = drawing->drawsInVideo = drawing->redrawing = drawing->cursorShown = drawing->usesCard = false;
    drawing->missedWaits = drawing->starts = 0;
    drawing->nextCursor = drawing->cursor = {0, 0};
    drawing->cursorWidth = drawing->cursorHeight = kUsualCursorSide;
    drawing->cursorImage = nullptr;
    for (int i = 0; i < 2; ++i) {
        drawing->cursorSurfaces[i] = nullptr;
        drawing->cursorImages[i] = nullptr;
    }
    drawing->frequency = kUsualFrequency;
    drawing->millisecondsPerFrame = kMillisecondsPerSecond / kUsualFrequency;
    std::fill(std::begin(drawing->stretching), std::end(drawing->stretching), nullptr);
    drawing->card = D3DInterface_Construct(static_cast<D3DInterface*>(Library_New(sizeof(D3DInterface))));
    drawing->tester = nullptr;

    // the two ways to start DirectDraw, from its library
    void* const kFindFunction = WindowsFunction(0x6D50C8);  // of Windows
    void* const library = GameVariable<void*>(0x731CE0);
    struct { std::uintptr_t variable, name; } constexpr kStarters[] = {{0x731CC0, 0x6FCF0C}, {0x731CC4, 0x6FCF20}};
    for (const auto& starter : kStarters) GameVariable<void*>(starter.variable) = CallLibrary<void*>(kFindFunction, 0, library, GameText(starter.name));
    return drawing;
}
REPLACE(0x561EA0, 4, DDInterface_Construct, ecx, s0)

void DDInterface_CleanUp(DDInterface* drawing) {
    const Held held(&drawing->busy);
    drawing->ready = false;
    D3DInterface_CleanUp(drawing->card);
    for (Image*& image : drawing->cursorImages) Destroy(image);
    for (void*& surface : drawing->cursorSurfaces) Release(surface);
    for (void*& surface : drawing->stretching) Release(surface);
    Destroy(drawing->screenImage);
    Destroy(drawing->otherScreenImage);
    for (void** surface : {&drawing->drawSurface, &drawing->videoSurface, &drawing->primary}) Release(*surface);
    if (drawing->oldDirectDraw) {
        CallDirectX(drawing->oldDirectDraw, kSetCooperation, drawing->window, kOrdinaryWindow);
        Release(drawing->oldDirectDraw);
    }
    Release(drawing->directDraw);
}
REPLACE_VOID(0x5650C0, 0, DDInterface_CleanUp, ecx)

void DDInterface_FreeImageSet(ImageSet* images) { FreeMap(images, Images_Destruct); }
REPLACE_VOID(0x5621E0, 0, DDInterface_FreeImageSet, ecx)

void DDInterface_Destruct(DDInterface* drawing) {
    drawing->table = kDrawingTable;
    for (int* table : drawing->limits) Library_DeleteArray(table);
    DDInterface_CleanUp(drawing);
    // both stay set: nothing looks at them any more
    if (drawing->card) CallVirtual(drawing->card, &DeletableTable::Delete, 1);
    if (drawing->tester) CallVirtual(drawing->tester, &DeletableTable::Delete, 1);
    String_Free(&drawing->error);
    DDInterface_FreeImageSet(&drawing->images);
    CriticalSection_Destruct(&drawing->busy);
    NativeDisplay_Destruct(reinterpret_cast<NativeDisplay*>(drawing));
}
REPLACE_VOID(0x562250, 0, DDInterface_Destruct, ecx)

DDInterface* DDInterface_Delete(DDInterface* drawing, int how) { return DeleteWith(drawing, how, DDInterface_Destruct); }
REPLACE(0x5621B0, 4, DDInterface_Delete, ecx, s0)

// What starting DirectDraw came to, in the original's words.
Text* DDInterface_ResultToText(Text* text, unsigned result) {
    constexpr std::uintptr_t kWords[] = {0x6FCF34, 0x6FCF40, 0x6FCF4C, 0x6FCF64, 0x6FCF78, 0x6FCF90, 0x6FCFA8}, kUnknown = 0x6FCFC4;
    String_FromC(text, GameText(result < std::size(kWords) ? kWords[result] : kUnknown));
    return text;
}
REPLACE(0x5623E0, 0, DDInterface_ResultToText, s0, s1)

// Whether the call failed; if so, its name and DirectX's word for the answer are kept.
bool DDInterface_SetErrorText(DDInterface* drawing, int answer, const char* what) {
    if (answer >= 0) return false;
    const char* const kPattern = GameText(0x6FCFD4);
    Text name, error;
    DirectX_GetErrorName(&name, answer);
    Text_Format(&error, kPattern, what, LettersOf(name));
    String_AssignString(&drawing->error, &error);
    String_Free(&error);
    String_Free(&name);
    return true;
}
REPLACE(0x562510, 8, DDInterface_SetErrorText, ecx, s0, s1)

Image* DDInterface_GetScreenImage(const DDInterface* drawing) { return drawing->screenImage; }
REPLACE(0x5625E0, 0, DDInterface_GetScreenImage, ecx)

// A surface of the older kind, from the newer DirectDraw if there is one. The screen's pixels must have 16 or 32 bits.
int DDInterface_CreateSurface(DDInterface* drawing, const SurfaceDescription* wanted, void** surface, void*) {
    const Held held(&drawing->busy);
    int answer;
    if (drawing->directDraw) {
        const void* const kOldSurface = GameAddress(0x6FCECC);  // the number of that kind of object
        void* made;
        answer = CallDirectX(drawing->directDraw, kDrawMakeSurface, wanted, &made, nullptr);
        if (answer < 0) return answer;
        answer = CallDirectX(made, kAskFor, kOldSurface, surface);
        CallDirectX(made, kRelease);
        if (answer < 0) return answer;
    } else {
        SurfaceDescription old{};
        std::memcpy(&old, wanted, offsetof(SurfaceDescription, unused2));
        old.size = kOldDescriptionSize;
        old.pixels = wanted->pixels;
        old.abilities = wanted->abilities;
        answer = CallDirectX(drawing->oldDirectDraw, kDrawMakeSurface, &old, surface, nullptr);
        if (answer < 0) return answer;
    }
    SurfaceDescription screen{};
    screen.size = kOldDescriptionSize;
    screen.flags = kHasPixels;
    CallDirectX(drawing->primary, kSurfaceDescribe, &screen);
    const auto [size, flags, code, bits, red, green, blue, alpha] = screen.pixels;
    g_redIsHighest = static_cast<unsigned>(blue) < static_cast<unsigned>(green) && static_cast<unsigned>(green) < static_cast<unsigned>(red);
    if (bits == 16 || bits == 32) return answer;
    CallDirectX(*surface, kRelease);
    *surface = nullptr;
    return kWrongPixels;
}
REPLACE(0x562600, 12, DDInterface_CreateSurface, ecx, s0, s1, s2)

void DDInterface_ClearSurface(DDInterface*, void* surface) {
    if (!surface) return;
    SurfaceDescription locked{};
    locked.size = kOldDescriptionSize;
    if (CallDirectX(surface, kSurfaceLock, 0, &locked, kLockToWrite, 0) != 0) return;
    const unsigned bytes = static_cast<unsigned>(locked.pixels.bits) / 8;
    for (int row = 0; row < locked.height; ++row) std::memset(locked.bits + row * locked.pitch, 0, bytes * locked.width);
    CallDirectX(surface, kSurfaceUnlock, 0);
}
REPLACE_VOID(0x562930, 4, DDInterface_ClearSurface, ecx, s0)

// Tests the card once and keeps whether the program may use it. The answer: was it tested now?
bool DDInterface_TestDirect3D(DDInterface* drawing, void* window) {
    constexpr int kUseCard = 0x667, kTestCard = 0x668, kLeastMemory = 0x66C, kWantedMemory = 0x670;  // of the program
    const auto wish = [&](int at) { return *reinterpret_cast<const bool*>(drawing->app + at); };
    const auto number = [&](int at) { return *reinterpret_cast<const int*>(drawing->app + at); };
    if (drawing->tester || (!wish(kTestCard) && !wish(kUseCard))) return false;
    Tester* const tester = drawing->tester = D3DTester_Construct(static_cast<Tester*>(Library_New(sizeof(Tester))));
    D3DTester_SetMemoryLimits(tester, number(kLeastMemory), number(kWantedMemory));
    D3DTester_TestOrReadResults(tester, window, drawing->directDraw);
    if (wish(kUseCard) && D3DTester_HasNoErrorText(tester)) drawing->usesCard = true;
    if (tester->error.size != 0) drawing->usesCard = false;
    if (tester->works && !D3DTester_HasNoErrorText(tester)) drawing->usesCard = false;
    return true;
}
REPLACE(0x5629F0, 4, DDInterface_TestDirect3D, ecx, s0)

// Surfaces for a window of another size: the picture is halved step by step, then brought to the size.
void DDInterface_MakeDrawSurface(DDInterface* drawing, int width, int height) {
    const char* const kWhat = GameText(0x6FD0A0);
    constexpr int kMostHalvings = 3;
    for (void*& surface : drawing->stretching) Release(surface);
    if (drawing->inWindow && (drawing->width != width || drawing->height != height)) {
        SurfaceDescription wanted = Describe(0, 0, DrawingAbilities(drawing));
        int made = 0;
        const auto make = [&](int across, int down) {
            wanted.width = across;
            wanted.height = down;
            const int answer = DDInterface_CreateSurface(drawing, &wanted, &drawing->stretching[made++], nullptr);
            return !DDInterface_SetErrorText(drawing, answer, kWhat);
        };
        for (int across = drawing->width, down = drawing->height; down > height * 2 && made < kMostHalvings;) {
            across /= 2;
            down /= 2;
            if (!make(across, down)) return;
        }
        if (!make(width, height)) return;
    }
    drawing->shown = {0, 0, width, height};
}
REPLACE_VOID(0x564A00, 8, DDInterface_MakeDrawSurface, ecx, s0, s1)

// Whether the screen's picture lies in the card's memory. It is made anew, and empty.
void DDInterface_SetVideoOnlyDraw(DDInterface* drawing, bool inVideo) {
    const Held held(&drawing->busy);
    drawing->drawsInVideo = inVideo;
    if (!drawing->videoSurface) {
        const SurfaceDescription wanted = Describe(drawing->width, drawing->height, kInVideoMemory);
        if (DDInterface_CreateSurface(drawing, &wanted, &drawing->videoSurface, nullptr) < 0) drawing->drawsInVideo = false;
    }
    if (drawing->screenImage) CallVirtual(drawing->screenImage, &DeletableTable::Delete, 1);
    drawing->screenImage = NewSurfaceImage(drawing);
    CallVirtual(drawing->screenImage, &SurfacePictureTable::SetSurface, drawing->drawsInVideo ? drawing->videoSurface : drawing->drawSurface);
    constexpr int kNoLocking = 0x75, kInVideoOnly = 0x76;  // of a DirectDraw picture
    for (const int at : {kNoLocking, kInVideoOnly}) reinterpret_cast<bool*>(drawing->screenImage)[at] = drawing->drawsInVideo;
    CallVirtual(drawing->screenImage, &MemoryPictureTable::SetImageMode, false, false);
}
REPLACE_VOID(0x564C90, 4, DDInterface_SetVideoOnlyDraw, ecx, s0)

void DDInterface_AddImage(DDInterface* drawing, PixelImage* image) {
    const Held held(&drawing->busy);
    TreeAdded<ImageSet::Node> added;
    Images_Add(&drawing->images, &added, &image);
}
REPLACE_VOID(0x564F20, 4, DDInterface_AddImage, ecx, s0)

void DDInterface_RemoveImage(DDInterface* drawing, PixelImage* image) {
    const Held held(&drawing->busy);
    TreePlace<ImageSet::Node> place, next;
    Images_Find(&drawing->images, &place, &image);
    if (place.node != drawing->images.head) Images_Erase(&drawing->images, &next, place);
}
REPLACE_VOID(0x564FA0, 4, DDInterface_RemoveImage, ecx, s0)

void DDInterface_Remove3DData(DDInterface* drawing, PixelImage* image) { D3DInterface_RemoveImage(drawing->card, image); }
REPLACE_VOID(0x5650A0, 4, DDInterface_Remove3DData, ecx, s0)

// Whether that is another picture for the pointer than before.
bool DDInterface_SetCursorImage(DDInterface* drawing, Image* image) {
    const Held held(&drawing->busy);
    if (drawing->cursorImage == image) return false;
    drawing->cursorImage = image;
    return true;
}
REPLACE(0x567B40, 4, DDInterface_SetCursorImage, ecx, s0)

void DDInterface_SetCursorPosition(DDInterface* drawing, int x, int y) {
    drawing->nextCursor = {x, y};
    if (drawing->redrawing) return;
    const Held held(&drawing->busy);
    if (drawing->cursorShown) DDInterface_MoveCursor(drawing, drawing->primary, true, x, y);
    else {
        drawing->cursor = {x, y};
        DDInterface_DrawCursor(drawing, drawing->primary, true);
    }
}
REPLACE_VOID(0x567BB0, 8, DDInterface_SetCursorPosition, ecx, s0, s1)
}  // namespace pvzre::graphics
