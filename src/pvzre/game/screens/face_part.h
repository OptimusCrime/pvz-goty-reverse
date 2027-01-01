#pragma once
// The pieces of a face: for the screen, and for the zombie that wears it (re/almanac.md).
#include "layout.h"
#include "game/records.h"

namespace pvzre {
// One piece to choose from: a hat, a beard ... (0x723F00 and the tables behind it)
enum FacePlacing : int { kAtTop = 2, kAtBottom = 4, kAtLeft = 8, kAtRight = 16 };  // in its frame; else in the middle
struct Picture;
struct FacePart {
    Picture** picture;
    Picture** coloured;              // lies below the picture and takes the colour; without it the picture does
    int x, y;                        // on the face
    int colouredX, colouredY;        // from there
    int colourKind;                  // ZombatarColours::kind
    int placing;
    const char* track;               // of the zombie's head
    int order;                       // low ones are drawn first; also the group of the track
};
static_assert(In32Bits(sizeof(FacePart) == 0x28));
}  // namespace pvzre
