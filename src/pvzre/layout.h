#pragma once
// A record with pointers in it lies as in the original only where a pointer has four bytes. Its checks are written static_assert(In32Bits(sizeof(Widget) == 0x88)):
// with larger pointers they ask nothing. Records without pointers, and above all those in files, are checked without it: they are the same everywhere.
#include "real.h"

namespace pvzre {
constexpr bool In32Bits(bool asInTheOriginal) { return sizeof(void*) != 4 || asInTheOriginal; }
}  // namespace pvzre
