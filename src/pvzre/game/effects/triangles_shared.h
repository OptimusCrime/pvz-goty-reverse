#pragma once
// Pieces of one picture, collected to be drawn at once (re/drawing.md, "Batches of triangles").
#include "layout.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
struct Corner { float x, y, u, v; std::uint32_t colour; };
struct Triangles { void* picture; Corner corners[768]; int count, mode; };
static_assert(In32Bits(sizeof(Corner) == 0x14 && sizeof(Triangles) == 0x3C0C));
constexpr int kMostTriangles = 256, kPageWidth = 800, kPageHeight = 600;
void Triangles_DrawAll(Triangles* triangles, Graphics* g);
int Triangles_ClipAll(Corner* triangle, Corner** out, float left, float right, float top, float bottom);
}  // namespace pvzre
