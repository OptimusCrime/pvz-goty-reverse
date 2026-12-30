#pragma once
// From a list of triangles to the filler: cutting, choosing, handing over (re/drawing.md).
#include "framework/triangles/fill_shared.h"
#include "game/effects/triangles_shared.h"  // a corner as the program has it

namespace pvzre {
constexpr int kFillMostCorners = 64;

// The layouts by their names in the original.
enum class FillLayout : int { k555 = 0x555, k565 = 0x565, k888 = 0x888, k8888 = 0x8888 };

int Software_ClipTriangle(Corner** out, Corner** triangle, float left, float right, float top, float bottom);
void Software_PickDrawer(bool textured, bool alpha, bool corners, bool whole, FillCorner* triangle, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* tint, FillLayout layout, bool smooth);
void AddTriangleDrawer(bool textured, bool alpha, bool corners, bool whole, FillLayout layout, bool smooth, TriangleDrawer drawer);
}  // namespace pvzre
