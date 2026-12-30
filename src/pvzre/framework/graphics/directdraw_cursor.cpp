// The pointer the program draws itself into the window: what lies under it is kept and put back (re/framework_pixels.md).
#include <cstring>

#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
void Graphics_DrawImage(Graphics* g, Image* image, int x, int y);

namespace {
enum CursorSurface : int { kUnder = 0, kWith = 1 };  // what lies under the pointer; the same with the pointer on it

struct Effects { int size, unused[24]; };  // of a copy: none
static_assert(sizeof(Effects) == 0x64);

struct Edges {
    int left, top, right, bottom;
    explicit Edges(const Rect& r) : left(r.x), top(r.y), right(r.x + r.width), bottom(r.y + r.height) {}
};
int Copy(void* to, const Rect& toPlace, void* from, const Rect& fromPlace) {
    constexpr int kWait = 0x1000000;
    const Effects none{sizeof none, {}};
    const Edges toEdges(toPlace), fromEdges(fromPlace);
    return CallDirectX(to, kSurfaceCopy, &toEdges, from, &fromEdges, kWait, &none);
}
Rect Common(const Rect& a, const Rect& b) {
    Rect shared;
    Rect_Intersection(&shared, &a, &b);
    return shared;
}
Rect Around(const DDInterface* drawing, Point middle) { return {middle.x - drawing->cursorWidth / 2, middle.y - drawing->cursorHeight / 2, drawing->cursorWidth, drawing->cursorHeight}; }
Rect WholeCursor(const DDInterface* drawing) { return {0, 0, drawing->cursorWidth, drawing->cursorHeight}; }

// Where the pointer lies on the surface, and which part of it that is.
struct CursorPlace {
    Rect outside, part;
    CursorPlace(const DDInterface* drawing, const Rect& area, const Rect& window, bool onScreen) : outside(Common(area, window)) {
        part = {outside.x - area.x, outside.y - area.y, outside.width, outside.height};
        if (!onScreen) return;
        void* const kToScreen = reinterpret_cast<void*>(0x6D52E4);  // of Windows
        Point corner{0, 0};
        CallLibrary<int>(kToScreen, 0, drawing->window, &corner);
        outside.x += corner.x;
        outside.y += corner.y;
    }
    void CutAt(const Rect& whole) {
        const Rect before = outside;
        outside = Common(before, whole);
        part = {outside.x - before.x + part.x, outside.y - before.y + part.y, outside.width, outside.height};
    }
};

// The picture's corner, if its middle lies in the middle of the pointer's square.
Point CornerOfImage(const DDInterface* drawing) { return {(drawing->cursorWidth - drawing->cursorImage->width) / 2, (drawing->cursorHeight - drawing->cursorImage->height) / 2}; }
bool CanDraw(const DDInterface* drawing) { return drawing->cursorImage && drawing->primary && drawing->cursorSurfaces[kUnder] && drawing->cursorSurfaces[kWith]; }
Rect ShownPart(const DDInterface* drawing) { return drawing->unknown3D ? drawing->shown : Rect{0, 0, drawing->fullWidth, drawing->fullHeight}; }
Rect WholeScreen(const DDInterface* drawing) {
    SurfaceDescription screen{};
    screen.size = kOldDescriptionSize;
    screen.flags = kHasWidth | kHasHeight | kHasPixels;
    CallDirectX(drawing->primary, kSurfaceDescribe, &screen);
    return {0, 0, screen.width, screen.height};
}
// If the copy fails, the place reaches over the edge of the screen: once more without that.
int Keep(void* kept, CursorPlace& place, void* surface, const Rect& screen) {
    const int answer = Copy(kept, place.part, surface, place.outside);
    if (answer == 0) return answer;
    place.CutAt(screen);
    return Copy(kept, place.part, surface, place.outside);
}
}  // namespace

void DDInterface_RestoreCursorArea(DDInterface* drawing, void* surface, bool onScreen) {
    if (!drawing->cursorShown || !drawing->primary) return;
    const CursorPlace place(drawing, Around(drawing, drawing->cursor), {0, 0, drawing->width, drawing->height}, onScreen);
    Copy(surface, place.outside, drawing->cursorSurfaces[kUnder], place.part);
    drawing->cursorShown = false;
}
REPLACE_VOID(0x566500, 8, DDInterface_RestoreCursorArea, ecx, s0, s1)

void DDInterface_DrawCursor(DDInterface* drawing, void* surface, bool onScreen) {
    if (!CanDraw(drawing)) {
        drawing->cursorShown = false;
        return;
    }
    const Rect window = ShownPart(drawing), screen = WholeScreen(drawing), area = Around(drawing, drawing->cursor);
    CursorPlace place(drawing, area, window, onScreen);
    void* const under = drawing->cursorSurfaces[kUnder];
    void* const with = drawing->cursorSurfaces[kWith];
    drawing->cursorShown = Keep(under, place, surface, screen) == 0;
    const Point corner = CornerOfImage(drawing);
    if (surface == drawing->drawSurface && !drawing->usesCard) {
        OwnGraphics g(drawing->screenImage);
        Graphics_DrawImage(&g, drawing->cursorImage, area.x + corner.x, area.y + corner.y);
        return;
    }
    Copy(with, place.part, under, place.part);
    OwnGraphics g(drawing->cursorImages[kWith]);
    Graphics_DrawImage(&g, drawing->cursorImage, corner.x, corner.y);
    Copy(surface, place.outside, with, place.part);
}
REPLACE_VOID(0x566780, 8, DDInterface_DrawCursor, ecx, s0, s1)

// The old place is put back and the new one drawn without anything flickering where both share a part.
void DDInterface_MoveCursor(DDInterface* drawing, void* surface, bool onScreen, int x, int y) {
    if (!CanDraw(drawing)) {
        drawing->cursorShown = false;
        return;
    }
    const Rect window = ShownPart(drawing), screen = WholeScreen(drawing);
    const CursorPlace old(drawing, Around(drawing, drawing->cursor), window, onScreen);
    CursorPlace next(drawing, Around(drawing, {x, y}), window, onScreen);
    void* const under = drawing->cursorSurfaces[kUnder];
    void* const with = drawing->cursorSurfaces[kWith];
    Keep(with, next, surface, screen);

    const Rect whole = WholeCursor(drawing);
    const Point way{x - drawing->cursor.x, y - drawing->cursor.y}, corner = CornerOfImage(drawing);
    const Rect moved{way.x, way.y, whole.width, whole.height}, shared = Common(moved, whole);
    if (shared.width > 0 || shared.height > 0) {
        Copy(with, {shared.x - moved.x, shared.y - moved.y, shared.width, shared.height}, under, shared);
        OwnGraphics g(drawing->cursorImages[kUnder]);
        Graphics_DrawImage(&g, drawing->cursorImage, way.x + corner.x, way.y + corner.y);
    }
    Copy(surface, old.outside, under, old.part);
    Copy(under, whole, with, whole);
    OwnGraphics g(drawing->cursorImages[kWith]);
    Graphics_DrawImage(&g, drawing->cursorImage, corner.x, corner.y);
    Copy(surface, next.outside, with, next.part);
    drawing->cursor = {x, y};
}
REPLACE_VOID(0x566F60, 16, DDInterface_MoveCursor, ecx, s0, s1, s2, s3)
}  // namespace pvzre::graphics
