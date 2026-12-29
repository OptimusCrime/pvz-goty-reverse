// Random numbers in a range (re/small_functions.md).
#include "game/originals.h"

namespace pvzre {
float Random_Between(float from, float to) { return static_cast<float>(RandomFloatBelow(static_cast<float>(to - from)) + from); }
REPLACE_VOID(0x520010, 0, Random_Between, s0, s1)
}  // namespace pvzre
