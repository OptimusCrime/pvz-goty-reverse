// Points, letters' places and groups of triangles, made empty (re/drawing.md).
#include "game/effects/animation_shared.h"
#include "game/effects/triangles_shared.h"

namespace pvzre {
namespace effects {
Point* PointF_Clear(Point* point) { *point = {0, 0}; return point; }
REPLACE(0x44B260, 0, PointF_Clear, ecx)

// Only the colours of the corners are set: they say whether one is given.
void TriangleGroup_Clear(Triangles* triangles) {
    for (Corner& corner : triangles->corners) corner.colour = 0;
    triangles->picture = nullptr;
    triangles->count = triangles->mode = 0;
}
REPLACE_VOID(0x44A860, 0, TriangleGroup_Clear, eax)

struct CharacterPlace { char character; Rect place; };
CharacterPlace* CharRect_Set(CharacterPlace* entry, const Rect* place, const char* character) {
    entry->character = *character;
    entry->place = *place;
    return entry;
}
REPLACE(0x522B90, 0, CharRect_Set, eax, ecx, edx)
}  // namespace effects
}  // namespace pvzre
