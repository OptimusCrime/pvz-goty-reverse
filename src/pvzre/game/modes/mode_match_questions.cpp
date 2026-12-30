// Three in a row: reading the field, runs and possible moves (re/puzzles.md).
#include "game/modes/mode_field.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
namespace {
// How many alike lie in a line that begins here; none if the square before belongs to it already.
int RunFrom(const MatchField& field, int column, int row, int stepColumn, int stepRow) {
    const PlantKind kind = field.At(column, row);
    if (kind == PlantKind::None || field.At(column - stepColumn, row - stepRow) == kind) return 0;
    int length = 1;
    while (field.At(column + length * stepColumn, row + length * stepRow) == kind) ++length;
    return length;
}
constexpr int kLastTurnColumn = 6, kLastTurnRow = 3;  // of the upper left plant of four
}  // namespace

int Beghouled_MatchAcross(MatchField* field, int column, int row) { return RunFrom(*field, column, row, 1, 0); }
REPLACE(0x425020, 0, Beghouled_MatchAcross, edi, ecx, edx)
int Beghouled_MatchDown(MatchField* field, int column, int row) { return RunFrom(*field, column, row, 0, 1); }
REPLACE(0x425080, 0, Beghouled_MatchDown, ecx, eax, edx)

bool Beghouled_AnyRun(MatchField* field) {
    for (int row = 0; row < kMatchRows; ++row)
        for (int column = 0; column < kMatchColumns; ++column)
            if (Beghouled_MatchAcross(field, column, row) >= 3 || Beghouled_MatchDown(field, column, row) >= 3) return true;
    return false;
}
REPLACE(0x4250F0, 0, Beghouled_AnyRun, eax)

bool Beghouled_AnyCrater(Challenge* challenge) {
    for (const auto& column : challenge->holes) for (int row = 0; row < kMatchRows; ++row) if (column[row]) return true;
    return false;
}
REPLACE(0x42B7C0, 0, Beghouled_AnyCrater, ecx)

void Beghouled_ReadField(MatchField* field, Challenge* challenge) {
    for (auto& column : field->squares) for (PlantKind& kind : column) kind = PlantKind::None;
    for (Plant& p : Each<Plant>(challenge->board)) field->squares[p.column][p.row] = p.type;
}
REPLACE_VOID(0x422EC0, 4, Beghouled_ReadField, ebx, s0)

// Would there be a run if these two changed places? Leaves the field as it was.
bool Beghouled_SwapMakesRun(MatchField* field, Challenge* challenge, int column, int row, int otherColumn, int otherRow) {
    if (!MatchField::Holds(column, row) || !MatchField::Holds(otherColumn, otherRow)) return false;
    if (challenge->holes[column][row] || challenge->holes[otherColumn][otherRow]) return false;
    PlantKind &one = field->squares[column][row], &other = field->squares[otherColumn][otherRow];
    const PlantKind was = one, otherWas = other;
    if (was == PlantKind::None) return false;
    one = otherWas; other = was;
    const bool run = Beghouled_AnyRun(field);
    one = was; other = otherWas;
    return run;
}
REPLACE(0x424260, 8, Beghouled_SwapMakesRun, esi, edx, eax, s0, ecx, s1)

// Can the four plants from this square to the right and down be turned?
bool Beghouled_CanTurnFour(MatchField* field, int column, int row) {
    if (row == -1 || column > kLastTurnColumn || row > kLastTurnRow) return false;
    const PlantKind* here = field->squares[column]; const PlantKind* right = field->squares[column + 1];
    return here[row] != PlantKind::None && right[row] != PlantKind::None && here[row + 1] != PlantKind::None && right[row + 1] != PlantKind::None;
}
REPLACE(0x423CE0, 0, Beghouled_CanTurnFour, ecx, eax, edx)

// Would there be a run after turning them clockwise? Leaves the field as it was.
bool Beghouled_TurnMakesRun(MatchField* field, int column, int row) {
    if (column == -1 || !Beghouled_CanTurnFour(field, column, row)) return false;
    PlantKind* here = &field->squares[column][row]; PlantKind* right = &field->squares[column + 1][row];
    const PlantKind topLeft = here[0], topRight = right[0], lowLeft = here[1], lowRight = right[1];
    right[0] = topLeft; right[1] = topRight; here[1] = lowRight; here[0] = lowLeft;
    const bool run = Beghouled_AnyRun(field);
    here[0] = topLeft; right[0] = topRight; here[1] = lowLeft; right[1] = lowRight;
    return run;
}
REPLACE(0x423D20, 0, Beghouled_TurnMakesRun, edi, eax, ecx)

bool Beghouled_AnyMove(Challenge* challenge, MatchField* field) {
    for (int row = 0; row < kMatchRows; ++row)
        for (int column = 0; column < kMatchColumns; ++column) {
            const Mode mode = challenge->app->mode;
            if (mode == Mode::Beghouled && (Beghouled_SwapMakesRun(field, challenge, column, row, column + 1, row) || Beghouled_SwapMakesRun(field, challenge, column, row, column, row + 1))) return true;
            if (mode == Mode::BeghouledTwist && Beghouled_TurnMakesRun(field, column, row)) return true;
        }
    return false;
}
REPLACE(0x4253E0, 8, Beghouled_AnyMove, s0, s1)

// The four plants round a point, by the upper left one's square; -1 and -1 where nothing can be turned.
bool Beghouled_SquareOfFourAt(int* column, int* row, Challenge* challenge, int x, int y) {
    constexpr int kHalfSquare = 40;
    *column = Board_PixelToColumn(challenge->board, x - kHalfSquare, y - kHalfSquare);
    *row = Board_PixelToRow(challenge->board, x - kHalfSquare, y - kHalfSquare);
    if (*column != -1 && *row != -1 && *column <= kLastTurnColumn && *row <= kLastTurnRow) return true;
    *column = *row = -1;
    return false;
}
REPLACE(0x423DB0, 8, Beghouled_SquareOfFourAt, ebx, s1, s0, ecx, eax)
}  // namespace pvzre
