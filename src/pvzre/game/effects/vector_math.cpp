// Length and direction of a vector (re/small_functions.md).
#include <cmath>

#include "game/records.h"
#include "replace.h"

namespace pvzre {
struct Direction { float x, y; };

float Vector_Length(const Direction* vector) {
    const float square = static_cast<float>(static_cast<double>(vector->x) * vector->x + static_cast<double>(vector->y) * vector->y);
    return static_cast<float>(std::sqrt(static_cast<double>(square)));
}
REPLACE(0x46E860, 0, Vector_Length, eax)

// One without a length stays as it is.
Direction* Vector_Normalise(Direction* result, const Direction* vector) {
    const double length = Vector_Length(vector);
    if (length == 0) *result = *vector;
    else *result = {static_cast<float>(vector->x / length), static_cast<float>(vector->y / length)};
    return result;
}
REPLACE(0x476ED0, 0, Vector_Normalise, edi, eax)
}  // namespace pvzre
