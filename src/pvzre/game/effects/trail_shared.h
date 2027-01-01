#pragma once
// Trails: a band behind something that moves (re/particles.md, "Trail"). One kind of the game's is read from a file.
#include "layout.h"
#include "game/effects/animation_shared.h"

namespace pvzre {
namespace effects {
struct TrailKind {
    void* picture;
    int mostPoints;
    float leastDistance;  // from one place to the next
    int flags;
    FloatTrack duration, widthOverLength, widthOverTime, alphaOverLength, alphaOverTime;
};
static_assert(In32Bits(sizeof(TrailKind) == 0x38));
enum TrailFlag { kTrailLoops = 0x1 };
constexpr int kFewestPoints = 2, kMostPoints = 20;

struct TrailRecord { union { char all[0xEC];
    Point points[kMostPoints];  // oldest first
    AT(0xA0, int, count);
    AT(0xA4, bool, gone);
    AT(0xA8, int, drawOrder);
    AT(0xAC, int, age);
    AT(0xB0, int, duration);
    AT(0xB4, const TrailKind*, kind);
    // where between lowest and highest each value lies, drawn once
    AT_LIST(0xB8, float, chances, [5]);
    AT(0xBC, float, widthOverLengthChance);
    AT(0xC0, float, widthOverTimeChance);
    AT(0xC4, float, alphaOverLengthChance);
    AT(0xC8, float, alphaOverTimeChance);
    AT(0xCC, Point, shift);
    AT(0xD4, bool, hanging);
    AT(0xD8, Colour, colour);
    AT(0xE8, std::uint32_t, id);
}; };
static_assert(In32Bits(sizeof(TrailRecord) == sizeof(Trail)));
}  // namespace effects
}  // namespace pvzre
