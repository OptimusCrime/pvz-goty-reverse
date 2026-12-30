#pragma once
// Functions of the original that ours call and that are not rewritten yet. When one is, its line goes and ours is declared instead.
#include "game/records.h"
#include "replace.h"

namespace pvzre {
// The game's one source of random numbers (Mersenne twister, re/framework.md). Order and number of the calls are part of the behaviour.
int Random_GlobalBelow(std::uint32_t limit);
inline int RandomBelow(int limit) { return Same<int>(static_cast<int (*)(std::uint32_t)>(pvzre::Random_GlobalBelow), limit); }
float Random_GlobalFloatBelow(float limit);
inline float RandomFloatBelow(float limit) { return Same<float>(static_cast<float (*)(float)>(pvzre::Random_GlobalFloatBelow), limit); }
}  // namespace pvzre
