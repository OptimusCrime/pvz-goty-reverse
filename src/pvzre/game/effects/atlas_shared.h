#pragma once
// Pictures of an animation gathered in one (re/drawing.md, "Atlas").
#include "layout.h"
#include "game/drawing/draw_picture_records.h"

namespace pvzre {
struct AtlasEntry : Rect { MemoryPicture* picture; };  // where the picture lies in the one they were gathered in
struct AnimationAtlas { AtlasEntry entries[64]; int count; MemoryPicture* picture; };
static_assert(In32Bits(sizeof(AtlasEntry) == 0x14 && sizeof(AnimationAtlas) == 0x508));
using AtlasOrder = bool (*)(const AtlasEntry*, const AtlasEntry*);

bool Atlas_Compare(const AtlasEntry* a, const AtlasEntry* b);
void Atlas_Sort(AtlasEntry* first, AtlasEntry* end, int depth, AtlasOrder before);
}  // namespace pvzre
