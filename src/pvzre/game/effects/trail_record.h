#pragma once
// A trail and its kind: how both lie in memory (re/particles.md, "Trail").
#include "layout.h"
#include "game/records.h"

namespace pvzre {
struct FloatNode { float time, low, high; CurveKind onward, spread; };
struct FloatTrack { FloatNode* nodes; int count; };
struct Point { float x, y; };

struct TrailKind {
    void* picture;
    int mostPoints;
    float leastDistance;  // from one place to the next
    int flags;
    FloatTrack duration, widthOverLength, widthOverTime, alphaOverLength, alphaOverTime;
};
static_assert(In32Bits(sizeof(TrailKind) == 0x38));
struct Trail {
    static constexpr int kMostPoints = 20;
    Point points[kMostPoints];                // 0x0: oldest first
    int count;                                // 0xa0
    bool gone;                                // 0xa4
    int drawOrder;                            // 0xa8
    int age;                                  // 0xac
    int duration;                             // 0xb0
    const TrailKind* kind;                    // 0xb4
    void* pool;                               // 0xb8: the trails it lies among
    // where between lowest and highest each value lies, drawn once
    float widthOverLengthChance;              // 0xbc
    float widthOverTimeChance;                // 0xc0
    float alphaOverLengthChance;              // 0xc4
    float alphaOverTimeChance;                // 0xc8
    Point shift;                              // 0xcc
    bool hanging;                             // 0xd4
    Colour colour;                            // 0xd8
    std::uint32_t id;                         // 0xe8
};
static_assert(In32Bits(sizeof(Trail) == 0xEC));
}  // namespace pvzre
