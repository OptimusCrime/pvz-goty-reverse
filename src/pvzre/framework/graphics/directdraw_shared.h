#pragma once
// What the files about the window's surfaces share: calls into DirectDraw and Windows, descriptions of surfaces, copying (re/framework_pixels.md).
#include "framework/graphics/direct3d_shared.h"
#include "framework/library.h"
#include "framework/graphics/blit_surface.h"

namespace pvzre {  // written elsewhere
struct ScreenInterface; struct SurfacePicture; SurfacePicture* DDImage_Construct(SurfacePicture* picture, ScreenInterface* screen);
}  // namespace pvzre

namespace pvzre::graphics {
enum DrawingCall : int { kMakeClipper = 0x10, kShowOrdinarySurface = 0x28, kAskFrequency = 0x3C, kAskRayLine = 0x40, kSetCooperation = 0x50, kSetScreenMode = 0x54, kWaitForScreen = 0x58 };
enum WindowSurfaceCall : int { kSurfaceFlip = 0x2C, kSurfaceNext = 0x30, kSurfaceSetClipper = 0x70 };
constexpr int kClipperSetWindow = 0x20;
enum Cooperation : int { kOrdinaryWindow = 8, kWholeScreen = 0x11 };  // the second: exclusive, over the whole screen
enum WindowImageCall : int { kImageClear = 0x80, kImageFillWith = 0x94, kImageSetSurface = 0xC4 };
enum SurfaceAbility : int { kBackSurface = 4, kOfSeveral = 8, kFlips = 0x10, kOffScreen = 0x40, kPrimary = 0x200, kInMainMemory = 0x800, kFor3D = 0x2000, kInVideoMemory = 0x4000 };
constexpr int kWrongPixels = static_cast<int>(0x88760091);  // DirectDraw's word for a format that is not taken
constexpr int kNow = 0x1000000;  // the surface is waited for

// What starting DirectDraw came to; the original has a word for each but the last.
enum class DrawingStart : int { Fine, Failed, NoDrawing, NoSurface, NoWholeScreen, NoScreenMode, WrongColours, NoCard };

// Functions of Windows, by the place where the program keeps their addresses.
enum class WindowsCall : std::uintptr_t { Clock = 0x6D508C, MoveWindow = 0x6D52BC, Measure = 0x6D52C0, WithFrame = 0x6D52C4, Inside = 0x6D52D8, About = 0x6D52DC, ToScreen = 0x6D52E4 };
template <class Result = int, class... Arguments> Result CallWindows(WindowsCall call, Arguments... arguments) { return CallLibrary<Result>(reinterpret_cast<void*>(call), 0, arguments...); }

// What the program itself wants and is told, by place.
enum class AppField : int { Width = 0xC0, Height = 0xC4, ColourBits = 0xC8, BoxOpen = 0x39C, HasBorder = 0x39D, TooSlow = 0x655, WaitsForScreen = 0x664, NoWaiting = 0x665, KeepsShape = 0x674, Area = 0x678, HasShape = 0x688, Shape = 0x68C };
template <class T> T& OfApp(const DDInterface* drawing, AppField field) { return *reinterpret_cast<T*>(drawing->app + static_cast<int>(field)); }

struct Edges {
    int left, top, right, bottom;
    Edges() = default;
    Edges(int left, int top, int right, int bottom) : left(left), top(top), right(right), bottom(bottom) {}
    explicit Edges(const Rect& r) : left(r.x), top(r.y), right(r.x + r.width), bottom(r.y + r.height) {}
};
struct CopyEffects { int size, how, unused[23]; };
static_assert(sizeof(CopyEffects) == 0x64);
constexpr int kStretchSmoothly = 1;

inline int CopyEdges(void* to, const Edges& toPlace, void* from, const Edges& fromPlace, int how = 0) {
    const CopyEffects effects{sizeof effects, how, {}};
    return CallDirectX(to, kSurfaceCopy, &toPlace, from, &fromPlace, kNow, &effects);
}
inline int Copy(void* to, const Rect& toPlace, void* from, const Rect& fromPlace) { return CopyEdges(to, Edges(toPlace), from, Edges(fromPlace)); }

inline Point CornerOnScreen(void* window) {
    Point corner{0, 0};
    CallWindows(WindowsCall::ToScreen, window, &corner);
    return corner;
}

inline SurfaceDescription Describe(int width, int height, int abilities) {
    SurfaceDescription wanted{};
    wanted.size = sizeof wanted;
    wanted.flags = kHasAbilities | kHasHeight | kHasWidth;
    wanted.width = width;
    wanted.height = height;
    wanted.abilities = abilities;
    return wanted;
}
// Pictures are drawn into it: near the card if that draws, else in the program's own memory.
inline int DrawingAbilities(const DDInterface* drawing) { return drawing->usesCard ? kInVideoMemory | kFor3D | kOffScreen : kOffScreen | kInMainMemory; }

inline Image* DDImage_Construct(void* image, DDInterface* drawing) { return Same<Image*>(static_cast<SurfacePicture* (*)(SurfacePicture*, ScreenInterface*)>(pvzre::DDImage_Construct), image, drawing); }
inline Image* NewSurfaceImage(DDInterface* drawing) {
    return DDImage_Construct(Library_New(sizeof(SurfacePicture)), drawing);
}
}  // namespace pvzre::graphics
