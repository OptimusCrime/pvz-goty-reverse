#pragma once
// Drawing on pictures in memory, as other files call it.
#include "framework/graphics/blit_shared.h"

namespace pvzre {
enum class BlitMode : int { over = 0, added = 1 };
struct Picture { void* table; bool isDrawn; };         // every kind begins like this
struct CoveredRow { int y, x, width; };

void MemoryImage_NormalBlt(MemoryPicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour);
void MemoryImage_AdditiveBlt(MemoryPicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour);
}  // namespace pvzre
