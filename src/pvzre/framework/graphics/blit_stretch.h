#pragma once
// Stretched pictures (re/framework_pixels.md; re/framework_blits.md, "Stretched").
#include "framework/graphics/blit_surface.h"

namespace pvzre {
struct RectDouble { double x, y, width, height; };

bool MemoryImage_ClipStretch(MemoryPicture* ground, const Rect* part, const Rect* clip, const Rect* where, RectDouble* seenPart, Rect* seenWhere);
bool MemoryImage_ClipStretchMirror(MemoryPicture* ground, const Rect* part, const Rect* clip, const Rect* where, RectDouble* seenPart, Rect* seenWhere);
void MemoryImage_FastStretchBlt(MemoryPicture* ground, Picture* source, const Rect* where, const RectDouble* part, const Colour* colour, BlitMode mode);
void MemoryImage_SlowStretchBlt(MemoryPicture* ground, Picture* source, const Rect* where, const RectDouble* part, const Colour* colour, BlitMode mode);
void MemoryImage_StretchBlt(MemoryPicture* ground, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast);
}  // namespace pvzre
