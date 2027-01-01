// Cutting a triangle off at the edges of the clip before it is filled without 3D (re/drawing.md): the framework's own copy of what the game has in triangles_clip.cpp.
#include "game_data.h"
#include "framework/triangles/fill_list.h"
#include "replace.h"

namespace pvzre {
inline int& g_fillMadeCount = GameVariable<int>(0x731DA8);  // corners that cutting one triangle has made so far
inline constexpr GamePlace<Corner> g_fillMadeCorners{0x731738};

namespace {
std::uint32_t Between(std::uint32_t from, std::uint32_t to, int shift, float part) {
    const int start = from >> shift & 255;
    return static_cast<std::uint32_t>(CutToWhole(static_cast<double>(static_cast<int>(to >> shift & 255) - start) * part + start));
}
void CutAt(Corner* out, const Corner* to, const Corner* from, float part) {
    const auto between = [part](float a, float b) { return static_cast<float>((static_cast<double>(b) - a) * part + a); };
    out->x = between(from->x, to->x);
    out->y = between(from->y, to->y);
    out->u = between(from->u, to->u);
    out->v = between(from->v, to->v);
    std::uint32_t colour = 0;
    for (int shift = 24; shift >= 0; shift -= 8) colour |= Between(from->colour, to->colour, shift, part) << shift;
    out->colour = colour;
}
using Cut = void (*)(Corner* out, const Corner* to, const Corner* from, float at);

// Goes round a shape and keeps what is not outside; where a side crosses the edge it gets a new corner. Returns how many corners are left.
template <class Outside> int Clip(Corner** in, Corner** out, float at, Cut cut, const Outside& outside) {
    Corner** next = out;
    for (Corner** place = in; *place; ++place) {
        Corner* const here = place[0];
        Corner* const there = place[1] ? place[1] : in[0];
        const bool hereOut = outside(*here), thereOut = outside(*there);
        if (!hereOut) *next++ = here;
        if (hereOut == thereOut) continue;
        Corner* const corner = &g_fillMadeCorners[g_fillMadeCount++];
        if (hereOut) cut(corner, there, here, at);
        else cut(corner, here, there, at);
        *next++ = corner;
    }
    *next = nullptr;
    return static_cast<int>(next - out);
}
}  // namespace

void Software_CutAtX(Corner* out, const Corner* to, const Corner* from, float at) {
    CutAt(out, to, from, static_cast<float>((static_cast<double>(at) - from->x) / (static_cast<double>(to->x) - from->x)));
}
REPLACE_VOID(0x63E670, 0, Software_CutAtX, s0, s1, s2, s3)

void Software_CutAtY(Corner* out, const Corner* to, const Corner* from, float at) {
    CutAt(out, to, from, static_cast<float>((static_cast<double>(at) - from->y) / (static_cast<double>(to->y) - from->y)));
}
REPLACE_VOID(0x63E820, 0, Software_CutAtY, s0, s1, s2, s3)

int Software_ClipLeft(Corner** in, Corner** out, float at) { return Clip(in, out, at, Software_CutAtX, [at](const Corner& c) { return c.x < at; }); }
REPLACE(0x63E9D0, 0, Software_ClipLeft, s0, s1, s2)
int Software_ClipRight(Corner** in, Corner** out, float at) { return Clip(in, out, at, Software_CutAtX, [at](const Corner& c) { return c.x > at; }); }
REPLACE(0x63EB70, 0, Software_ClipRight, s0, s1, s2)
int Software_ClipTop(Corner** in, Corner** out, float at) { return Clip(in, out, at, Software_CutAtY, [at](const Corner& c) { return c.y < at; }); }
REPLACE(0x63ED10, 0, Software_ClipTop, s0, s1, s2)
int Software_ClipBottom(Corner** in, Corner** out, float at) { return Clip(in, out, at, Software_CutAtY, [at](const Corner& c) { return c.y > at; }); }
REPLACE(0x63EEB0, 0, Software_ClipBottom, s0, s1, s2)

// What is left of a triangle within the edges: up to seven corners. 0 if nothing is.
int Software_ClipTriangle(Corner** out, Corner** triangle, float left, float right, float top, float bottom) {
    Corner* whole[4] = {triangle[0], triangle[1], triangle[2], nullptr};
    Corner* half[kFillMostCorners];
    g_fillMadeCount = 0;
    if (Software_ClipLeft(whole, half, left) < 3 || Software_ClipRight(half, out, right) < 3 || Software_ClipTop(out, half, top) < 3) return 0;
    return Software_ClipBottom(half, out, bottom);
}
REPLACE(0x63F050, 0, Software_ClipTriangle, s0, s1, s2, s3, s4, s5)
}  // namespace pvzre
