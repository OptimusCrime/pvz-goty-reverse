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

struct TrailRecord {
    Point points[kMostPoints];                // 0x0: oldest first
    int count;                                // 0xa0
    bool gone;                                // 0xa4
    int drawOrder;                            // 0xa8
    int age;                                  // 0xac
    int duration;                             // 0xb0
    const TrailKind* kind;                    // 0xb4
    union {
        // where between lowest and highest each value lies, drawn once
        float chances[5];                     // 0xb8
        struct {
            char unknownB8[0x4];
            float widthOverLengthChance;      // 0xbc
            float widthOverTimeChance;        // 0xc0
            float alphaOverLengthChance;      // 0xc4
            float alphaOverTimeChance;        // 0xc8
        };
    };
    Point shift;                              // 0xcc
    bool hanging;                             // 0xd4
    Colour colour;                            // 0xd8
    std::uint32_t id;                         // 0xe8
};
static_assert(In32Bits(sizeof(TrailRecord) == sizeof(Trail)));
}  // namespace effects
}  // namespace pvzre
