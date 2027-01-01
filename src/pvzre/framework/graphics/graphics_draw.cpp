// Rectangles, lines and pictures on a canvas: it adds its shift, picks its colour, cuts, and hands over to the picture it draws on (re/framework_drawing.md).
#include <cmath>

#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
namespace {
int ShiftedX(const Graphics* g, int x) { return static_cast<int>(static_cast<double>(g->now.x) + x); }
int ShiftedY(const Graphics* g, int y) { return static_cast<int>(static_cast<double>(g->now.y) + y); }
Rect Shifted(const Graphics* g, const Rect& r) { return {ShiftedX(g, r.x), ShiftedY(g, r.y), r.width, r.height}; }
Rect WholeOf(const Image* image) { return {0, 0, image->width, image->height}; }
Rect Common(const Rect& a, const Rect& b) { Rect shared; Rect_Intersection(&shared, &a, &b); return shared; }
bool IsEmpty(const Rect& r) { return r.width <= 0 || r.height <= 0; }
bool Same(const Rect& a, const Rect& b) { return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height; }
bool IsScaled(const Graphics* g) { return g->now.scaleX != 1.0f || g->now.scaleY != 1.0f; }
bool ReachesOut(const Rect& part, const Image* image) { return part.x + part.width > image->width || part.y + part.height > image->height; }
const Colour* PictureColour(const Graphics* g) { return g->now.colorizeImages ? &g->now.colour : &g_white; }
float Floor(float value) { return static_cast<float>(std::floor(static_cast<double>(value))); }
float Ceiling(float value) { return static_cast<float>(std::ceil(static_cast<double>(value))); }

using StretchEntry = decltype(&PictureTable::StretchBlt);
void Stretch(const Graphics* g, Image* image, const Rect& to, const Rect* part, StretchEntry entry) {
    CallVirtual(g->now.target, entry, image, &to, part, &g->now.clip, PictureColour(g), g->now.mode, g->now.fastStretch);
}
template <class T> void Swap(T& a, T& b) { const T kept = a; a = b; b = kept; }

// Brings the lower end of a line to the clip's start and the upper one to its last pixel. False: nothing of it is inside.
bool ClipAlong(double& from, double& fromAcross, double& to, double& toAcross, int start, int length) {
    if (to < from) {
        Swap(from, to);
        Swap(fromAcross, toAcross);
    }
    if (start > from) {
        if (start > to) return false;
        const double slope = (toAcross - fromAcross) / (to - from);
        fromAcross += (start - from) * slope;
        from = start;
    }
    if (start + length <= to) {
        if (start + length <= from) return false;
        const double slope = (toAcross - fromAcross) / (to - from);
        toAcross += (start + length - 1 - to) * slope;
        to = start + length - 1;
    }
    return true;
}
}  // namespace

void Graphics_FillRect(Graphics* g, int x, int y, int width, int height) {
    if (g->now.colour.alpha == 0) return;
    const Rect visible = Common(Shifted(g, {x, y, width, height}), g->now.clip);
    CallVirtual(g->now.target, &PictureTable::FillRect, &visible, &g->now.colour, g->now.mode);
}
REPLACE_VOID(0x59EB80, 16, Graphics_FillRect, ecx, s0, s1, s2, s3)

void Graphics_FillRectOf(Graphics* g, const Rect* rect) { Graphics_FillRect(g, rect->x, rect->y, rect->width, rect->height); }
REPLACE_VOID(0x59EC10, 4, Graphics_FillRectOf, ecx, s0)

// Covers one pixel more than its width and height. Over the edge of the clip its sides are filled one by one.
void Graphics_DrawRect(Graphics* g, int x, int y, int width, int height) {
    if (g->now.colour.alpha == 0) return;
    const Rect frame = Shifted(g, {x, y, width, height}), covered{frame.x, frame.y, width + 1, height + 1};
    if (Same(covered, Common(covered, g->now.clip))) {
        CallVirtual(g->now.target, &PictureTable::DrawRect, &frame, &g->now.colour, g->now.mode);
        return;
    }
    Graphics_FillRect(g, x, y, width + 1, 1);
    Graphics_FillRect(g, x, y + height, width + 1, 1);
    Graphics_FillRect(g, x, y + 1, 1, height - 1);
    Graphics_FillRect(g, x + width, y + 1, 1, height - 1);
}
REPLACE_VOID(0x59EC40, 16, Graphics_DrawRect, ecx, s0, s1, s2, s3)

void Graphics_DrawRectOf(Graphics* g, const Rect* rect) { Graphics_DrawRect(g, rect->x, rect->y, rect->width, rect->height); }
REPLACE_VOID(0x59EDB0, 4, Graphics_DrawRectOf, ecx, s0)

bool Graphics_ClipLine(const Graphics* g, double* x1, double* y1, double* x2, double* y2) {
    const Rect& clip = g->now.clip;
    PointD from{*x1, *y1}, to{*x2, *y2};
    if (!ClipAlong(from.x, from.y, to.x, to.y, clip.x, clip.width) || !ClipAlong(from.y, from.x, to.y, to.x, clip.y, clip.height)) return false;
    *x1 = from.x;
    *y1 = from.y;
    *x2 = to.x;
    *y2 = to.y;
    return true;
}
REPLACE(0x59EDE0, 16, Graphics_ClipLine, ecx, s0, s1, s2, s3)

void Graphics_DrawLine(Graphics* g, int x1, int y1, int x2, int y2) {
    PointD from{static_cast<double>(g->now.x) + x1, static_cast<double>(g->now.y) + y1}, to{static_cast<double>(g->now.x) + x2, static_cast<double>(g->now.y) + y2};
    if (Graphics_ClipLine(g, &from.x, &from.y, &to.x, &to.y)) CallVirtual(g->now.target, &PictureTable::DrawLine, from.x, from.y, to.x, to.y, &g->now.colour, g->now.mode);
}
REPLACE_VOID(0x59F080, 16, Graphics_DrawLine, ecx, s0, s1, s2, s3)

void Graphics_DrawImage(Graphics* g, Image* image, int x, int y) {
    const Rect whole = WholeOf(image);
    if (IsScaled(g)) return Graphics_DrawImagePart(g, image, x, y, &whole);
    const int left = ShiftedX(g, x), top = ShiftedY(g, y);
    const Rect visible = Common({left, top, image->width, image->height}, g->now.clip), part{visible.x - left, visible.y - top, visible.width, visible.height};
    if (!IsEmpty(part)) CallVirtual(g->now.target, &PictureTable::Blt, image, visible.x, visible.y, &part, PictureColour(g), g->now.mode);
}
REPLACE_VOID(0x59F180, 12, Graphics_DrawImage, ecx, s0, s1, s2)

// Nothing at all if the part reaches past the picture's right or lower edge.
void Graphics_DrawImagePart(Graphics* g, Image* image, int x, int y, const Rect* part) {
    if (ReachesOut(*part, image)) return;
    const int left = ShiftedX(g, x), top = ShiftedY(g, y);
    if (IsScaled(g)) {
        const float height = Ceiling(static_cast<float>(static_cast<double>(g->now.scaleY) * part->height)), width = Ceiling(static_cast<float>(static_cast<double>(g->now.scaleX) * part->width));
        const float down = Floor(static_cast<float>((top - static_cast<double>(g->now.originY)) * g->now.scaleY)), across = Floor(static_cast<float>((left - static_cast<double>(g->now.originX)) * g->now.scaleX));
        const Rect to{static_cast<int>(static_cast<double>(g->now.originX) + across), static_cast<int>(static_cast<double>(g->now.originY) + down), static_cast<int>(width), static_cast<int>(height)};
        Stretch(g, image, to, part, &PictureTable::StretchBlt);
        return;
    }
    const Rect visible = Common({left, top, part->width, part->height}, g->now.clip), source{part->x + visible.x - left, part->y + visible.y - top, visible.width, visible.height};
    if (!IsEmpty(source)) CallVirtual(g->now.target, &PictureTable::Blt, image, visible.x, visible.y, &source, PictureColour(g), g->now.mode);
}
REPLACE_VOID(0x59F2C0, 16, Graphics_DrawImagePart, ecx, s0, s1, s2, s3)

// Left and right changed over: what is cut at the left is missing at the right of the part.
void Graphics_DrawImageMirror(Graphics* g, Image* image, int x, int y, const Rect* part, bool mirrored) {
    if (!mirrored) return Graphics_DrawImagePart(g, image, x, y, part);
    const int left = ShiftedX(g, x), top = ShiftedY(g, y);
    if (ReachesOut(*part, image)) return;
    const Rect visible = Common({left, top, part->width, part->height}, g->now.clip);
    const int cutAtRight = part->width - visible.width - (visible.x - left);
    const Rect source{part->x + cutAtRight, part->y + visible.y - top, visible.width, visible.height};
    if (!IsEmpty(source)) CallVirtual(g->now.target, &PictureTable::BltMirror, image, visible.x, visible.y, &source, PictureColour(g), g->now.mode);
}
REPLACE_VOID(0x59F560, 20, Graphics_DrawImageMirror, ecx, s0, s1, s2, s3, s4)

void Graphics_DrawImagePartStretched(Graphics* g, Image* image, const Rect* to, const Rect* part) { Stretch(g, image, Shifted(g, *to), part, &PictureTable::StretchBlt); }
REPLACE_VOID(0x59F850, 12, Graphics_DrawImagePartStretched, ecx, s0, s1, s2)

void Graphics_DrawImageMirrorStretched(Graphics* g, Image* image, const Rect* to, const Rect* part, bool mirrored) { Stretch(g, image, Shifted(g, *to), part, mirrored ? &PictureTable::StretchBltMirror : &PictureTable::StretchBlt); }
REPLACE_VOID(0x59F6C0, 16, Graphics_DrawImageMirrorStretched, ecx, s0, s1, s2, s3)

void Graphics_DrawImageStretched(Graphics* g, Image* image, int x, int y, int width, int height) {
    const Rect whole = WholeOf(image);
    Stretch(g, image, Shifted(g, {x, y, width, height}), &whole, &PictureTable::StretchBlt);
}
REPLACE_VOID(0x59F790, 20, Graphics_DrawImageStretched, ecx, s0, s1, s2, s3, s4)

void Graphics_DrawImagePartF(Graphics* g, Image* image, float x, float y, const Rect* part) {
    CallVirtual(g->now.target, &PictureTable::BltF, image, x + g->now.x, y + g->now.y, part, &g->now.clip, PictureColour(g), g->now.mode);
}
REPLACE_VOID(0x59F9A0, 16, Graphics_DrawImagePartF, ecx, s0, s1, s2, s3)

void Graphics_DrawImageF(Graphics* g, Image* image, float x, float y) {
    const Rect whole = WholeOf(image);
    Graphics_DrawImagePartF(g, image, x, y, &whole);
}
REPLACE_VOID(0x59F900, 12, Graphics_DrawImageF, ecx, s0, s1, s2)

void Graphics_DrawTrianglesTex(Graphics* g, Image* texture, const void* triangles, int count) {
    CallVirtual(g->now.target, &PictureTable::BltTrianglesTex, texture, triangles, count, &g->now.clip, PictureColour(g), g->now.mode, g->now.x, g->now.y, g->now.linearBlend);
}
REPLACE_VOID(0x59FA30, 12, Graphics_DrawTrianglesTex, ecx, s0, s1, s2)

void Graphics_DrawImageCelAt(Graphics* g, Image* image, int x, int y, int column, int row) {
    if (row < 0 || column < 0 || row >= image->rows || column >= image->columns) return;
    const int width = image->width / image->columns, height = image->height / image->rows;
    const Rect cell{width * column, height * row, width, height};
    Graphics_DrawImagePart(g, image, x, y, &cell);
}
REPLACE_VOID(0x5A03E0, 20, Graphics_DrawImageCelAt, ecx, s0, s1, s2, s3, s4)

// Cells are counted row by row.
void Graphics_DrawImageCel(Graphics* g, Image* image, int x, int y, int cell) { Graphics_DrawImageCelAt(g, image, x, y, cell % image->columns, cell / image->columns); }
REPLACE_VOID(0x5A03A0, 16, Graphics_DrawImageCel, ecx, s0, s1, s2, s3)
}  // namespace pvzre::graphics
