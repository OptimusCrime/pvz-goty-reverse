#pragma once
// Trails: a band behind something that moves (re/particles.md, "Trail"). One kind of the game's is read from a file.
#include "layout.h"
#include "game/effects/animation_shared.h"

namespace pvzre {
namespace effects {
enum TrailFlag { kTrailLoops = 0x1 };
constexpr int kFewestPoints = 2;

}  // namespace effects
}  // namespace pvzre
