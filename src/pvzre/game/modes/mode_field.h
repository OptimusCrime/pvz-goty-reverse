#pragma once
// The field of the puzzle with three in a row (modes 20 and 24), as a picture of its own: the kind of plant on each square, None where there is none.
#include "game/kinds.h"

namespace pvzre {
constexpr int kMatchColumns = 8, kMatchRows = 5;
struct MatchField {
    PlantKind squares[9][6];
    static bool Holds(int column, int row) { return column >= 0 && column <= 8 && row >= 0 && row <= 5; }
    PlantKind At(int column, int row) const { return Holds(column, row) ? squares[column][row] : PlantKind::None; }
};
}  // namespace pvzre
