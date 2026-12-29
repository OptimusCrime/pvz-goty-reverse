// Rectangles in whole pixels: place and size (re/small_functions.md, re/data_details.md).
#include "game/records.h"
#include "replace.h"

namespace pvzre {
namespace {
constexpr int Larger(int a, int b) { return a > b ? a : b; }
constexpr int Smaller(int a, int b) { return a < b ? a : b; }
constexpr int Square(int v) { return static_cast<int>(static_cast<unsigned>(v) * static_cast<unsigned>(v)); }
int RightOf(const Rect* r) { return r->x + r->width; }
int BottomOf(const Rect* r) { return r->y + r->height; }
// How far a place lies outside of a stretch, 0 within it. Its far end still counts as within.
int Outside(int at, int start, int length) { return at < start ? start - at : at > start + length ? at - length - start : 0; }
}  // namespace

Rect* Rect_Set(Rect* rect, int x, int y, int width, int height) {
    *rect = {x, y, width, height};
    return rect;
}
REPLACE(0x4019C0, 8, Rect_Set, eax, ecx, edx, s0, s1)

Rect* Rect_Clear(Rect* rect) {
    *rect = {0, 0, 0, 0};
    return rect;
}
REPLACE(0x4019E0, 0, Rect_Clear, eax)

Rect* Rect_Copy(Rect* rect, const Rect* from) {
    rect->x = from->x;
    rect->y = from->y;
    rect->width = from->width;
    rect->height = from->height;
    return rect;
}
REPLACE(0x4058A0, 0, Rect_Copy, eax, ecx)

int Rect_Contains(const Rect* rect, int x, int y) { return x >= rect->x && x < RightOf(rect) && y >= rect->y && y < BottomOf(rect); }
REPLACE(0x4019F0, 0, Rect_Contains, eax, edx, esi)

// How many columns two rectangles share; below 0: so far apart.
int Rect_OverlapX(const Rect* a, const Rect* b) {
    const bool first = a->x < b->x;
    const int from = first ? b->x : a->x, end = RightOf(first ? a : b), otherEnd = RightOf(first ? b : a);
    return (end > from && end > otherEnd ? otherEnd : end) - from;
}
REPLACE(0x4203D0, 0, Rect_OverlapX, edi, ecx)

bool Rect_NearCircle(const Rect* rect, int x, int y, int radius) {
    const int sideways = Outside(x, rect->x, rect->width), down = Outside(y, rect->y, rect->height);
    if (sideways == 0) return down <= radius;
    if (down == 0) return sideways <= radius;
    return static_cast<int>(static_cast<unsigned>(Square(sideways)) + Square(down)) <= Square(radius);
}
REPLACE(0x420400, 0, Rect_NearCircle, eax, ecx, edx, s0)

// What two rectangles share; all 0 if they lie apart.
Rect* Rect_Intersection(Rect* shared, const Rect* a, const Rect* b) {
    const int left = Larger(a->x, b->x), top = Larger(a->y, b->y);
    const int width = Smaller(RightOf(a), RightOf(b)) - left, height = Smaller(BottomOf(a), BottomOf(b)) - top;
    if (width < 0 || height < 0) *shared = {0, 0, 0, 0};
    else *shared = {left, top, width, height};
    return shared;
}
REPLACE(0x45CAA0, 0, Rect_Intersection, eax, edi, ecx)

int Rect_Overlap(const Rect* a, const Rect* b) { return RightOf(a) > b->x && BottomOf(a) > b->y && a->x < RightOf(b) && a->y < BottomOf(b); }
REPLACE(0x478800, 0, Rect_Overlap, eax, ecx)
}  // namespace pvzre
