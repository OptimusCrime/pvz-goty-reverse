// Cutting triangles off at the edges of the clip rectangle (re/drawing.md).
#include "game_data.h"
#include "game/effects/triangles_shared.h"

namespace pvzre {
inline int& g_madeCornerCount = GameVariable<int>(0x731C4C);       // corners that cutting one triangle has made so far
inline constexpr GamePlace<Corner> g_madeCorners{0x732140};

namespace {
// A colour's byte between two others. The difference counts as a number without sign, so with a smaller second one the sum goes round 2^32.
std::uint32_t Mix(std::uint32_t from, std::uint32_t to, int shift, float part) {
    const std::uint32_t start = from >> shift & 255;
    const double apart = static_cast<double>((to >> shift & 255) - start);
    return static_cast<std::uint32_t>(static_cast<std::int64_t>(apart * part + static_cast<int>(start)));
}
void CutAt(const Corner* a, const Corner* b, Corner* out, float part) {
    const auto between = [part](float from, float to) { return static_cast<float>((static_cast<double>(to) - from) * part + from); };
    out->x = between(a->x, b->x);
    out->y = between(a->y, b->y);
    out->u = between(a->u, b->u);
    out->v = between(a->v, b->v);
    std::uint32_t colour = 0;
    for (int shift = 24; shift >= 0; shift -= 8) colour = colour << 8 | Mix(a->colour, b->colour, shift, part);
    out->colour = colour;
}
using Cut = void (*)(const Corner* a, const Corner* b, Corner* out, float at);

// Goes round a shape and keeps what is not outside; where a side crosses the edge it gets a new corner. Returns how many corners are left.
template <class F> int Clip(Corner** out, Corner** in, float at, Cut cut, const F& outside) {
    Corner** next = out;
    if (*in) {
        int made = g_madeCornerCount;
        for (Corner** place = in; *place; ++place) {
            Corner* const here = place[0];
            Corner* const there = place[1] ? place[1] : in[0];
            const bool hereOut = outside(*here), thereOut = outside(*there);
            if (!hereOut) *next++ = here;
            if (hereOut == thereOut) continue;
            Corner* const corner = &g_madeCorners[made++];
            if (hereOut) cut(here, there, corner, at);
            else cut(there, here, corner, at);
            *next++ = corner;
        }
        g_madeCornerCount = made;
    }
    *next = nullptr;
    return static_cast<int>(next - out);
}
}  // namespace

void Triangles_CutAtX(const Corner* a, const Corner* b, Corner* out, float at) {
    CutAt(a, b, out, static_cast<float>((static_cast<double>(at) - a->x) / (static_cast<double>(b->x) - a->x)));
}
REPLACE_VOID(0x44A060, 0, Triangles_CutAtX, eax, ecx, edx, s0)

void Triangles_CutAtY(const Corner* a, const Corner* b, Corner* out, float at) {
    CutAt(a, b, out, static_cast<float>((static_cast<double>(at) - a->y) / (static_cast<double>(b->y) - a->y)));
}
REPLACE_VOID(0x44A200, 0, Triangles_CutAtY, eax, ecx, edx, s0)

int Triangles_ClipLeft(Corner** out, Corner** in, float at) { return Clip(out, in, at, Triangles_CutAtX, [at](const Corner& c) { return c.x < at; }); }
REPLACE(0x44A3B0, 0, Triangles_ClipLeft, eax, s0, s1)
int Triangles_ClipRight(Corner** out, Corner** in, float at) { return Clip(out, in, at, Triangles_CutAtX, [at](const Corner& c) { return c.x > at; }); }
REPLACE(0x44A4B0, 0, Triangles_ClipRight, eax, s0, s1)
int Triangles_ClipTop(Corner** out, Corner** in, float at) { return Clip(out, in, at, Triangles_CutAtY, [at](const Corner& c) { return c.y < at; }); }
REPLACE(0x44A5B0, 0, Triangles_ClipTop, eax, s0, s1)
int Triangles_ClipBottom(Corner** out, Corner** in, float at) { return Clip(out, in, at, Triangles_CutAtY, [at](const Corner& c) { return c.y > at; }); }
REPLACE(0x44A6B0, 0, Triangles_ClipBottom, eax, s0, s1)

// What is left of a triangle within the edges: up to seven corners. 0 if nothing is.
int Triangles_ClipAll(Corner* triangle, Corner** out, float left, float right, float top, float bottom) {
    Corner* whole[4] = {triangle, triangle + 1, triangle + 2, nullptr};
    Corner* half[64];
    g_madeCornerCount = 0;
    if (Triangles_ClipLeft(half, whole, left) < 3 || Triangles_ClipRight(out, half, right) < 3 || Triangles_ClipTop(half, out, top) < 3) return 0;
    return Triangles_ClipBottom(out, half, bottom);
}
REPLACE(0x44A7B0, 0, Triangles_ClipAll, eax, esi, s0, s1, s2, s3)
}  // namespace pvzre
