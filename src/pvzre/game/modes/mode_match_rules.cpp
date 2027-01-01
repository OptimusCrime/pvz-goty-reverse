// Three in a row: points and sun, no moves left, craters, hints, upgrades, and the step of every update (re/puzzles.md).
#include "framework/widgets/widget_records.h"
#include "game/modes/mode_field.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
int Beghouled_MatchAcross(MatchField* field, int column, int row);
int Beghouled_MatchDown(MatchField* field, int column, int row);
bool Beghouled_AnyCrater(Challenge* challenge);
bool Beghouled_AnyMove(Challenge* challenge, MatchField* field);
bool Beghouled_CanTurnFour(MatchField* field, int column, int row);
void Beghouled_ReadField(MatchField* field, Challenge* challenge);
bool Beghouled_SquareOfFourAt(int* column, int* row, Challenge* challenge, int x, int y);
bool Beghouled_TurnMakesRun(MatchField* field, int column, int row);
void Beghouled_ClearMatches(Challenge* challenge, MatchField* field);
void Beghouled_DropPlants(Challenge* challenge, MatchField* field);
void Beghouled_FlashHint(Challenge* challenge, int column, int row, int oneColumn, int oneRow, int otherColumn, int otherRow);
void Beghouled_NewBoard(Challenge* challenge);
void Beghouled_RepairCrater(Challenge* challenge);
void Beghouled_ReplaceAllPlants(Challenge* challenge);
void Beghouled_StartMoving(Challenge* challenge, int state);
void Beghouled_UpdatePackets(Challenge* challenge);
void Challenge_PuzzleDone(Challenge* challenge, int column, int row);
int Curve_WholeNumber(int start, int end, int now, int from, int to, int curve);
int Board_SunOnTheWay(Board* board);
bool Board_SpendSun(Board* board, int amount);
int Plant_Cost(PlantKind type, PlantKind copied);

namespace {
enum State { kWaiting = 0, kMoving = 1, kFalling = 2, kNoMoves = 3 };
enum Advice { kAdviceDrag = 0x11, kAdviceGoal = 0x12, kAdviceUpgrades = 0x14, kAdviceCrater = 0x15, kAdviceBuyRepair = 0x16, kAdviceNearlyDone = 0x2F, kAdviceNoMoves = 0x3B };
constexpr int kGoal = 75, kNearlyDone = 70, kHintAfter = 1500, kNoMovesPause = 500, kHintFlash = 300;
constexpr int kSoundMatch = 15, kParticlesWholeField = 0x51;
constexpr PlantKind kNewPlants{54}, kRepair{55};

void Flash(Plant* plant) { if (plant->flash <= kHintFlash) plant->flash = kHintFlash; }

// All plants of a kind become the better one, now and later.
void Upgrade(Challenge* challenge, Packet* packet, int which, PlantKind from, PlantKind to) {
    challenge->board->challenge->upgrades[which] = true;
    for (Plant& p : Each<Plant>(challenge->board)) {
        if (p.type != from) continue;
        Plant_Remove(&p);
        Board_AddPlantWithEffects(challenge->board, p.column, p.row, to, PlantKind::None);
    }
    packet->ready = false;
    packet->waited = packet->wait = 0;
    packet->waiting = false;
}
// One step of a coordinate towards its goal.
int StepTowards(int now, int goal, int speed) {
    const int way = goal - now;
    if (way > 0) return speed < way ? speed : way;
    return way < 0 ? -(speed < -way ? speed : -way) : 0;
}
}  // namespace

// If nothing can be moved any more, all plants are replaced after a pause.
void Beghouled_NoMovesMessage(Challenge* challenge) {
    if (challenge->state != kWaiting || !IsPlaying(*challenge->board)) return;
    MatchField field;
    Beghouled_ReadField(&field, challenge);
    if (Beghouled_AnyMove(challenge, &field)) return;
    challenge->state = kNoMoves;
    challenge->stateTime = kNoMovesPause;
    NamedText text(names::matchNoMoves);
    Board_ShowAdviceOnce(kAdviceNoMoves, challenge->board, kAdviceStyle, &text);  // in spite of its name said every time
}
REPLACE_VOID(0x428010, 0, Beghouled_NoMovesMessage, esi)

void Beghouled_PlantEaten(Challenge* challenge, Plant* plant) {
    if (!IsMatchThree(challenge->app->mode)) return;
    challenge->holes[plant->column][plant->row] = true;
    Bank& bank = *challenge->board->bank;
    if (bank.count == 4) {
        SeedPacket_Set(&bank.packets[4], kRepair, PlantKind::None);
        bank.count = 5;
        ShowAdviceOnce(challenge->board, kAdviceCrater, names::matchCrater);
    }
    Beghouled_NoMovesMessage(challenge);
    Beghouled_UpdatePackets(challenge);
}
REPLACE_VOID(0x4280E0, 4, Beghouled_PlantEaten, s0, ecx)

// A run was found: a point, sun for it, and what the points bring.
void Beghouled_MatchFound(Challenge* challenge, int column, int row, int length, bool across) {
    Board* board = challenge->board;
    PlaySound(challenge->app, kSoundMatch);
    float x = static_cast<float>(Board_ColumnToPixelX(board, column, row)), y = static_cast<float>(Board_ColumnToPixelY(board, column, row));
    const Real toMiddle = length == 3 ? 80 : length == 4 ? 120 : 160;
    (across ? x : y) += static_cast<float>(toMiddle);
    ++challenge->points;
    Bank& bank = *board->bank;
    if (bank.count == 0) {
        static constexpr PlantKind kForSale[] = {PlantKind::Repeater, PlantKind::FumeShroom, PlantKind::TallNut, kNewPlants};
        for (int i = 0; i < 4; ++i) SeedPacket_Set(&bank.packets[i], kForSale[i], PlantKind::None);
        {
            NamedText text(names::matchUpgrades);
            bank.count = 4;
            ShowAdviceOnce(board, kAdviceUpgrades, &text);
        }
        if (Beghouled_AnyCrater(challenge)) {
            SeedPacket_Set(&bank.packets[4], kRepair, PlantKind::None);
            bank.count = 5;
        }
    } else {
        if (board->message->timeLeft == 0) {
            Text goal;
            { NamedText text(names::matchGoal); Text_ReplaceNumber(&goal, &text, names::matchGoalPlace, kGoal); }
            ShowAdviceOnce(board, kAdviceGoal, &goal);
            String_Free(&goal);
        }
        if (challenge->points >= kNearlyDone) ShowAdviceOnce(board, kAdviceNearlyDone, names::matchNearlyDone);
    }
    if (challenge->points >= kGoal) {
        challenge->points = kGoal;
        Challenge_PuzzleDone(challenge, column, row);
        EndMessage(challenge->board);
    } else {
        int suns = challenge->chain + length - 2 + (length >= 5 ? 2 : 0);
        suns = suns <= 1 ? 1 : suns >= 5 ? 5 : suns;
        for (int i = 0; i < suns; ++i) Board_AddCoin(challenge->board, static_cast<int>(x - 10.0_r + i * 20.0_r), static_cast<int>(y), CoinKind::Sun, 3);
    }
    ++challenge->chain;
}
REPLACE_VOID(0x424A60, 20, Beghouled_MatchFound, s0, s1, s2, s3, s4)

// Moves a plant towards its square, faster the longer the falling lasts. Did it move?
bool Beghouled_FillGaps(Challenge* challenge, Plant* plant) {
    const int goalX = Board_ColumnToPixelX(challenge->board, plant->column, plant->row), goalY = Board_ColumnToPixelY(challenge->board, plant->column, plant->row);
    const int speed = challenge->state == kMoving ? 3 : Curve_WholeNumber(90, 30, challenge->stateTime, 1, 20, 2);
    const int stepX = StepTowards(plant->place.x, goalX, speed), stepY = StepTowards(plant->place.y, goalY, speed);
    if (goalX == plant->place.x && goalY == plant->place.y) return false;
    plant->place.x += stepX;
    plant->place.y += stepY;
    if (plant->state == PlantState::MagnetPulls || plant->state == PlantState::MagnetRests) {  // the piece of metal on its way comes along
        plant->metal[0].x += static_cast<float>(stepX);
        plant->metal[0].y += static_cast<float>(stepY);
    }
    return true;
}
REPLACE(0x425E30, 8, Beghouled_FillGaps, s0, s1)

// Shows a run that would come from this exchange. Is there one?
bool Beghouled_HintSwap(Challenge* challenge, MatchField* field, int column, int row, int otherColumn, int otherRow) {
    if (challenge->holes[column][row] || challenge->holes[otherColumn][otherRow]) return false;
    PlantKind &one = field->squares[column][row], &other = field->squares[otherColumn][otherRow];
    const PlantKind was = one, otherWas = other;
    one = otherWas; other = was;
    bool found = false;
    for (int r = 0; r < kMatchRows && !found; ++r)
        for (int c = 0; c < kMatchColumns && !found; ++c) {
            const bool across = Beghouled_MatchAcross(field, c, r) >= 3;
            if (!across && Beghouled_MatchDown(field, c, r) < 3) continue;
            for (int i = 0; i < 3; ++i) Beghouled_FlashHint(challenge, across ? c + i : c, across ? r : r + i, column, row, otherColumn, otherRow);
            found = true;
        }
    one = was; other = otherWas;
    return found;
}
REPLACE(0x4262B0, 16, Beghouled_HintSwap, s0, eax, ebx, s1, s2, s3)

// Shows four plants that make a run when turned.
bool Beghouled_HintTurn(Challenge* challenge, MatchField* field, int column, int row) {
    if (!Beghouled_TurnMakesRun(field, column, row)) return false;
    Board* board = challenge->board;
    Plant* const four[] = {TopPlant(board, column, row), TopPlant(board, column + 1, row), TopPlant(board, column, row + 1), TopPlant(board, column + 1, row + 1)};
    for (Plant* plant : four) Flash(plant);
    return true;
}
REPLACE(0x426050, 8, Beghouled_HintTurn, s0, ecx, s1, eax)

// Shows the first possible move.
void Beghouled_CheckBoard(Challenge* challenge) {
    MatchField field;
    Beghouled_ReadField(&field, challenge);
    if (challenge->app->mode == Mode::Beghouled) {
        for (int row = 0; row < kMatchRows; ++row)
            for (int column = 0; column < kMatchColumns; ++column) {
                if (column < kMatchColumns - 1 && Beghouled_HintSwap(challenge, &field, column, row, column + 1, row)) return;
                if (row < kMatchRows - 1 && Beghouled_HintSwap(challenge, &field, column, row, column, row + 1)) return;
            }
    } else if (challenge->app->mode == Mode::BeghouledTwist) {
        for (int row = 0; row < kMatchRows - 1; ++row)
            for (int column = 0; column < kMatchColumns - 1; ++column) if (Beghouled_HintTurn(challenge, &field, column, row)) return;
    }
}
REPLACE_VOID(0x426470, 4, Beghouled_CheckBoard, s0)

// The button is let go; who only clicks is told to drag.
bool Beghouled_EndDrag(Challenge* challenge) {
    if (challenge->dragging && challenge->board->message->timeLeft == 0 && challenge->points == 0) ShowAdviceOnce(challenge->board, kAdviceDrag, names::matchDrag);
    challenge->dragging = false;
    return false;
}
REPLACE(0x425D20, 0, Beghouled_EndDrag, edi)

void Beghouled_ClickUpgrade(Challenge* challenge, Packet* packet) {
    Board* board = challenge->board;
    const int cost = Board_PlantCostNow(board, packet->type, PlantKind::None);
    if (cost > Board_SunOnTheWay(board) + board->sun) return;
    const bool atRest = challenge->state != kMoving && challenge->state != kFalling;
    const bool* bought = board->challenge->upgrades;
    if (packet->type == PlantKind::Repeater && !bought[0]) Upgrade(challenge, packet, 0, PlantKind::Peashooter, PlantKind::Repeater);
    else if (packet->type == PlantKind::FumeShroom && !bought[1]) Upgrade(challenge, packet, 1, PlantKind::PuffShroom, PlantKind::FumeShroom);
    else if (packet->type == PlantKind::TallNut && !bought[2]) Upgrade(challenge, packet, 2, PlantKind::WallNut, PlantKind::TallNut);
    else if (packet->type == kNewPlants) {
        if (!atRest) return;
        Beghouled_ReplaceAllPlants(challenge);
    } else if (packet->type == kRepair) {
        if (!Beghouled_AnyCrater(challenge) || !atRest) return;
        Beghouled_RepairCrater(challenge);
        Beghouled_StartMoving(challenge, kFalling);
    }
    Board_SpendSun(challenge->board, cost);
}
REPLACE_VOID(0x42B520, 4, Beghouled_ClickUpgrade, s0, eax)

void Beghouled_Update(Challenge* challenge) {
    Board* board = challenge->board;
    board->meter = Curve_WholeNumber(0, kGoal, challenge->points, 0, 150, 1);
    bool moving = false;
    for (Plant& p : Each<Plant>(board)) if (Beghouled_FillGaps(challenge, &p)) moving = true;

    if (board->bank->count > 4 && board->message->timeLeft == 0 && !board->adviceShown[kAdviceBuyRepair]) {
        const int price = Plant_Cost(kRepair, PlantKind::None);
        if (price <= Board_SunOnTheWay(board) + board->sun && Beghouled_AnyCrater(challenge) && IsPlaying(*board)) ShowAdviceOnce(board, kAdviceBuyRepair, names::matchBuyRepair);
    }

    MatchField field;
    if (challenge->app->mode == Mode::BeghouledTwist && challenge->state == kWaiting) {
        const WidgetManager& pointer = *challenge->app->windows;
        if (Beghouled_SquareOfFourAt(&challenge->column, &challenge->row, challenge, pointer.mouseX, pointer.mouseY)) {
            Beghouled_ReadField(&field, challenge);
            if (challenge->column == -1 || !Beghouled_CanTurnFour(&field, challenge->column, challenge->row)) challenge->column = challenge->row = -1;
        }
    } else challenge->column = challenge->row = -1;

    if (!moving && (challenge->state == kFalling || challenge->state == kMoving)) {  // all have arrived
        challenge->state = kWaiting;
        challenge->stateTime = kHintAfter;
        Beghouled_ReadField(&field, challenge);
        Beghouled_ClearMatches(challenge, &field);
        Beghouled_ReadField(&field, challenge);
        Beghouled_DropPlants(challenge, &field);
        Beghouled_NewBoard(challenge);
        if (challenge->state == kFalling) return;
        challenge->stateTime = kHintAfter;
        challenge->chain = 0;
        Beghouled_NoMovesMessage(challenge);
    }
    if (challenge->stateTime == 0 || --challenge->stateTime > 0 || !IsPlaying(*challenge->board)) return;
    if (challenge->state == kWaiting) {
        Beghouled_CheckBoard(challenge);
        challenge->stateTime = kHintAfter;
    } else if (challenge->state == kNoMoves) {
        AddParticles(challenge->app, 400, 300, 400000, kParticlesWholeField);
        Beghouled_ReplaceAllPlants(challenge);
    }
}
REPLACE_VOID(0x426520, 0, Beghouled_Update, ecx)
}  // namespace pvzre
