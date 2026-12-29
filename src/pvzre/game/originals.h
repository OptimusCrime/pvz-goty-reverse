#pragma once
// Functions of the original that ours call and that are not rewritten yet. When one is, its line goes and ours is declared instead.
#include "game/records.h"
#include "replace.h"

namespace pvzre {
// The game's one source of random numbers (Mersenne twister, re/framework.md). Order and number of the calls are part of the behaviour.
ORIGINAL(0x6052F0, int, RandomBelow, (int limit), STACK(0))
ORIGINAL(0x605310, float, RandomFloatBelow, (float limit), STACK(0))
}  // namespace pvzre
