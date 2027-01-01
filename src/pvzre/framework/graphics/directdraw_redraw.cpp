// The finished picture goes to the screen: into the window, there following the ray of the screen, or by changing the surface shown (re/framework_pixels.md).
#include <climits>

#include "framework/tables/picture_tables.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/graphics/directdraw_shared.h"

namespace pvzre::graphics {
bool DDInterface_SetErrorText(DDInterface* drawing, int answer, const char* what);
void DDInterface_RestoreCursorArea(DDInterface* drawing, void* surface, bool onScreen);
void DDInterface_DrawCursor(DDInterface* drawing, void* surface, bool onScreen);

namespace {
constexpr int kLockToRead = 0x11;
constexpr std::uintptr_t kInWindowName = 0x6FD260, kToBackName = 0x6FD270, kFlipName = 0x6FD28C, kOnScreenName = 0x6FD2A8;  // for error messages

bool Went(DDInterface* drawing, int answer, std::uintptr_t what) { return !DDInterface_SetErrorText(drawing, answer, GameText(what)); }
bool IsOn(const DDInterface* drawing, AppField field) { return OfApp<bool>(drawing, field); }

// From one place to another, whole or in parts.
struct Path {
    Edges to, from;
    int how;  // of the copying
    int Copy(void* target, void* source) const { return CopyEdges(target, to, source, from, how); }
};

// Waits until the screen's ray goes from above the given line to below; false if that can not be found out.
bool WaitForLine(const DDInterface* drawing, int line, int screenHeight, int& ray) {
    constexpr int kBetweenPictures = static_cast<int>(0x88760219);  // the ray goes back to the top
    constexpr unsigned kPatience = 200;  // milliseconds
    ray = INT_MAX;
    const unsigned start = CallWindows<unsigned>(WindowsCall::Clock);
    for (bool wasAbove = false;;) {
        const int answer = CallDirectX(drawing->oldDirectDraw, kAskRayLine, &ray);
        if (answer == 0 && ray < line && ray < screenHeight) wasAbove = true;
        else if (answer != 0 && answer != kBetweenPictures) return false;
        else if (wasAbove) return true;
        if (CallWindows<unsigned>(WindowsCall::Clock) - start >= kPatience) return false;
    }
}

// Copies in two halves, each while the ray is in the other one, so that no cut is seen.
bool CopyBehindRay(DDInterface* drawing, void* source, const Path& path, int screenHeight, int& answer) {
    const int half = OfApp<int>(drawing, AppField::Height) / 2;
    const int line = path.to.top + half, bottom = path.to.top + drawing->height;
    int ray;
    if (!WaitForLine(drawing, line, screenHeight, ray)) {
        ++drawing->missedWaits;
        return false;
    }
    drawing->missedWaits = 0;
    Path upper = path, lower = path;
    upper.to.bottom = lower.to.top = line;
    upper.from.bottom = lower.from.top = half;
    upper.Copy(drawing->primary, source);
    const auto before = static_cast<unsigned>(ray);
    const auto hasPassed = [&] { return CallDirectX(drawing->oldDirectDraw, kAskRayLine, &ray) >= 0 && (static_cast<unsigned>(ray) < before || bottom - ray <= 0); };
    while (!hasPassed()) {}
    answer = lower.Copy(drawing->primary, source);
    return true;
}
void WaitForScreen(const DDInterface* drawing) {
    constexpr int kUntilItBegins = 1;
    CallDirectX(drawing->oldDirectDraw, kWaitForScreen, kUntilItBegins, nullptr);
}
bool FollowsScreen(const DDInterface* drawing) { return IsOn(drawing, AppField::WaitsForScreen) && !IsOn(drawing, AppField::NoWaiting); }

// For a smaller window the picture is halved step by step, last it gets the size that is shown. The path starts at the smallest then.
void* Shrink(const DDInterface* drawing, Path& path) {
    void* source = drawing->drawSurface;
    const Edges target = path.to;
    constexpr int kSteps = 4;
    for (int i = 0; i < kSteps && drawing->stretching[i]; ++i) {
        const bool isLast = i == kSteps - 1 || !drawing->stretching[i + 1];
        path.to = isLast ? Edges(drawing->shown) : Edges(0, 0, path.from.right / 2, path.from.bottom / 2);
        path.Copy(drawing->stretching[i], source);
        source = drawing->stretching[i];
        path.from = path.to;
    }
    path.to = target;
    return source;
}

bool RedrawInWindow(DDInterface* drawing, Path path) {
    constexpr int kScreenHeight = 1, kMostMissedWaits = 3;
    const int screenHeight = CallWindows(WindowsCall::Measure, kScreenHeight);
    int answer;
    if (drawing->drawsInVideo) {
        if (FollowsScreen(drawing)) WaitForScreen(drawing);
        drawing->cursor = drawing->nextCursor;
        DDInterface_DrawCursor(drawing, drawing->videoSurface, true);
        answer = path.Copy(drawing->primary, drawing->videoSurface);
    } else {
        void* const source = Shrink(drawing, path);
        drawing->cursor = drawing->nextCursor;
        DDInterface_DrawCursor(drawing, source, false);
        const bool follows = FollowsScreen(drawing);
        if (!follows || drawing->missedWaits >= kMostMissedWaits || !CopyBehindRay(drawing, source, path, screenHeight, answer)) {
            if (follows) WaitForScreen(drawing);
            answer = path.Copy(drawing->primary, source);
        }
        if (drawing->cursorShown) {
            DDInterface_RestoreCursorArea(drawing, source, false);
            drawing->cursorShown = true;
        }
    }
    drawing->redrawing = false;
    return Went(drawing, answer, kInWindowName);
}

// Into the surface behind the one shown, which then changes places with it.
bool RedrawByFlipping(DDInterface* drawing, const Path& path) {
    constexpr int kWaitForFlip = 1;
    const Colour* const kBlack = &GameVariable<const Colour>(0x7AACB8);
    const int copied = drawing->drawsInVideo ? 0 : path.Copy(drawing->videoSurface, drawing->drawSurface);
    if (copied < 0) {
        drawing->redrawing = false;
        return Went(drawing, copied, kToBackName);
    }
    if (drawing->usesCard && drawing->hasEdges) {  // black beside the picture
        const Rect left{0, 0, path.to.left, drawing->fullHeight}, right{path.to.right, 0, drawing->fullWidth - path.to.right, drawing->fullHeight};
        for (const Rect* side : {&left, &right})
            if (side->width > 0) CallVirtual(drawing->otherScreenImage, &SurfacePictureTable::NormalFillRect, side, kBlack);
    }
    drawing->cursor = drawing->nextCursor;
    DDInterface_DrawCursor(drawing, drawing->videoSurface, true);
    const int answer = CallDirectX(drawing->primary, kSurfaceFlip, nullptr, kWaitForFlip);
    drawing->redrawing = false;
    return Went(drawing, answer, kFlipName);
}
}  // namespace

// Shows a part of the picture, or all of it.
bool DDInterface_Redraw(DDInterface* drawing, const Rect* part) {
    const Held held(&drawing->busy);
    if (!drawing->ready) return false;
    drawing->redrawing = true;
    if (drawing->usesCard) {
        if (!String_IsEmpty(&g_lastError)) {  // from now on without the card
            drawing->redrawing = drawing->usesCard = false;
            return false;
        }
        D3DInterface_EndDraw(drawing->card);
    }
    Path path{};
    if (!part || drawing->hasEdges) path = {Edges(drawing->shown), {0, 0, drawing->width, drawing->height}, 0};
    else path = {Edges(*part), Edges(*part), 0};
    if (drawing->hasEdges) path.how = kStretchSmoothly;
    const Point corner = CornerOnScreen(drawing->window);
    path.to = {path.to.left + corner.x, path.to.top + corner.y, path.to.right + corner.x, path.to.bottom + corner.y};

    SurfaceDescription locked;  // waits until nothing draws any more
    locked.size = kOldDescriptionSize;
    CallDirectX(drawing->drawSurface, kSurfaceLock, 0, &locked, kLockToRead, 0);
    CallDirectX(drawing->drawSurface, kSurfaceUnlock, 0);

    if (drawing->inWindow) return RedrawInWindow(drawing, path);
    if (!IsOn(drawing, AppField::BoxOpen) && IsOn(drawing, AppField::HasBorder)) return RedrawByFlipping(drawing, path);
    const int answer = path.Copy(drawing->primary, drawing->drawSurface);
    drawing->redrawing = false;
    return Went(drawing, answer, kOnScreenName);
}
REPLACE(0x565400, 4, DDInterface_Redraw, ecx, s0)
}  // namespace pvzre::graphics
