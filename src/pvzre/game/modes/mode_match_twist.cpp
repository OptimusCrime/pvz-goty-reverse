// A click in the match three where four plants turn round a point (re/minigames.md).
#include "game/modes/mode_field.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
bool Beghouled_CanTurnFour(MatchField* field, int column, int row);
void Beghouled_ReadField(MatchField* field, Challenge* challenge);
bool Beghouled_SquareOfFourAt(int* column, int* row, Challenge* challenge, int x, int y);
bool Beghouled_TurnMakesRun(MatchField* field, int column, int row);
void Beghouled_StartMoving(Challenge* challenge, int state);

// Turns the four plants round the point clicked if that makes a run; if not, they only start to.
void BeghouledTwist_Click(Challenge* challenge, int x, int y) {
    Board* board = challenge->board;
    if (!IsPlaying(*board)) return;
    MatchField field;
    Beghouled_ReadField(&field, challenge);
    int column, row;
    if (!Beghouled_SquareOfFourAt(&column, &row, challenge, x, y) || column == -1 || row == -1 || !Beghouled_CanTurnFour(&field, column, row)) return;
    Plant* a = TopPlant(board, column, row);
    Plant* b = TopPlant(board, column + 1, row);
    Plant* c = TopPlant(board, column, row + 1);
    Plant* d = TopPlant(board, column + 1, row + 1);
    if (!Beghouled_TurnMakesRun(&field, column, row)) {
        constexpr int kSoundNoRun = 0x44, kNudge = 20;
        a->place.x = Board_ColumnToPixelX(board, a->column, a->row) + kNudge;
        b->place.y = Board_ColumnToPixelY(board, b->column, b->row) + kNudge;
        c->place.y = Board_ColumnToPixelY(board, c->column, c->row) - kNudge;
        d->place.x = Board_ColumnToPixelX(board, d->column, d->row) - kNudge;
        PlaySound(challenge->app, kSoundNoRun);
        return;
    }
    ++a->column;
    a->drawOrder = Plant_DrawOrder(a);
    ++b->row;
    b->drawOrder = Plant_DrawOrder(b);
    --c->row;
    c->drawOrder = Plant_DrawOrder(c);
    --d->column;
    d->drawOrder = Plant_DrawOrder(d);
    constexpr int kMoving = 1;
    Beghouled_StartMoving(challenge, kMoving);
}
REPLACE_VOID(0x423E10, 12, BeghouledTwist_Click, s0, s1, s2)
}  // namespace pvzre
