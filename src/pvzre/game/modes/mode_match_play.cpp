// Three in a row: moving, falling, new plants, craters (re/puzzles.md).
#include "game/modes/mode_field.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
void Beghouled_MatchFound(Challenge* challenge, int column, int row, int length, bool across);
int Beghouled_MatchAcross(MatchField* field, int column, int row);
int Beghouled_MatchDown(MatchField* field, int column, int row);
bool Beghouled_AnyRun(MatchField* field);
bool Beghouled_AnyCrater(Challenge* challenge);
bool Beghouled_AnyMove(Challenge* challenge, MatchField* field);
void Beghouled_ReadField(MatchField* field, Challenge* challenge);
bool Beghouled_SwapMakesRun(MatchField* field, Challenge* challenge, int column, int row, int otherColumn, int otherRow);

namespace {
enum State { kMoving = 1, kFalling = 2 };
constexpr int kLongestMove = 100, kStillFlash = 25, kHintFlash = 300, kSquareHeight = 100;
constexpr int kSoundNoMove = 0x44;
enum Advice { kAdviceDrag = 0x11, kAdviceCrater = 0x15, kAdviceCraterBought = 0x16, kAdviceNoMoves = 0x3B };

void PutOnSquare(Plant& plant, int column, int row) {
    plant.column = column;
    plant.row = row;
    plant.drawOrder = Plant_DrawOrder(&plant);
}
// Takes the plants away along a line, as far as they are of the same kind.
void RemoveLine(Challenge* challenge, const MatchField& field, int column, int row, int stepColumn, int stepRow) {
    const PlantKind kind = field.At(column, row);
    do {
        if (Plant* plant = TopPlant(challenge->board, column, row)) Plant_Remove(plant);
        column += stepColumn; row += stepRow;
    } while (field.At(column, row) == kind);
}
}  // namespace

void Beghouled_StopPlants(Challenge* challenge) {
    for (Plant& p : Each<Plant>(challenge->board)) if (p.flash >= kStillFlash) p.flash = kStillFlash;
}
REPLACE_VOID(0x426420, 0, Beghouled_StopPlants, edi)

void Beghouled_StartMoving(Challenge* challenge, int state) {
    challenge->stateTime = kLongestMove;
    challenge->state = state;
    Beghouled_StopPlants(challenge);
    EndAdvice(challenge->board, kAdviceNoMoves);
}
REPLACE_VOID(0x4241F0, 0, Beghouled_StartMoving, ecx, eax)

// The repair can be bought while there is a crater.
void Beghouled_UpdatePackets(Challenge* challenge) {
    Bank& bank = *challenge->board->bank;
    if (bank.count != 5) return;
    Packet& repair = bank.packets[4];
    repair.ready = Beghouled_AnyCrater(challenge);
    if (repair.ready) return;
    repair.waited = repair.wait = 0;
    repair.waiting = false;
}
REPLACE_VOID(0x424920, 0, Beghouled_UpdatePackets, eax)

// Fills one empty square from the nearest plant above it.
void Beghouled_DropPlantInto(Challenge* challenge, int column, int row, MatchField* field) {
    if (challenge->holes[column][row]) return;
    for (int from = row - 1; from >= 0; --from) {
        Plant* plant = TopPlant(challenge->board, column, from);
        if (!plant) continue;
        plant->row = row;
        plant->drawOrder = Plant_DrawOrder(plant);
        field->squares[column][row] = plant->type;
        field->squares[column][from] = PlantKind::None;
        Beghouled_StartMoving(challenge, kFalling);
        return;
    }
}
REPLACE_VOID(0x4247E0, 16, Beghouled_DropPlantInto, s0, s1, s2, s3)

void Beghouled_DropPlants(Challenge* challenge, MatchField* field) {
    for (int row = kMatchRows - 1; row >= 0; --row)
        for (int column = 0; column < kMatchColumns; ++column)
            if (field->At(column, row) == PlantKind::None) Beghouled_DropPlantInto(challenge, column, row, field);
}
REPLACE_VOID(0x4248D0, 8, Beghouled_DropPlants, s0, s1)

void Beghouled_RemoveRunAcross(Challenge* challenge, MatchField* field, int column, int row) { RemoveLine(challenge, *field, column, row, 1, 0); }
REPLACE_VOID(0x4245D0, 8, Beghouled_RemoveRunAcross, s0, eax, ecx, s1)
void Beghouled_RemoveRunDown(Challenge* challenge, MatchField* field, int column, int row) { RemoveLine(challenge, *field, column, row, 0, 1); }
REPLACE_VOID(0x4246E0, 8, Beghouled_RemoveRunDown, s0, s1, esi, eax)

void Beghouled_ClearMatches(Challenge* challenge, MatchField* field) {
    for (int row = 0; row < kMatchRows; ++row)
        for (int column = 0; column < kMatchColumns; ++column) {
            if (const int length = Beghouled_MatchAcross(field, column, row); length >= 3) {
                Beghouled_RemoveRunAcross(challenge, field, column, row);
                Beghouled_MatchFound(challenge, column, row, length, 1);
            }
            if (const int length = Beghouled_MatchDown(field, column, row); length >= 3) {
                Beghouled_RemoveRunDown(challenge, field, column, row);
                Beghouled_MatchFound(challenge, column, row, length, 0);
            }
        }
}
REPLACE_VOID(0x424FA0, 4, Beghouled_ClearMatches, s0, eax)

// A plant for an empty square: any kind (as far as bought, in its better form) that makes no run there, unless runs are allowed.
PlantKind Beghouled_PickPlant(Challenge* challenge, int column, int row, MatchField* field, bool runsAllowed) {
    static constexpr PlantKind kKinds[] = {PlantKind::PuffShroom, PlantKind::Starfruit, PlantKind::MagnetShroom, PlantKind::SnowPea, PlantKind::WallNut, PlantKind::Peashooter};
    PlantKind& square = field->squares[column][row];
    PlantKind possible[6];
    int count = 0;
    for (PlantKind kind : kKinds) {
        if (kind == PlantKind::Peashooter && challenge->upgrades[0]) kind = PlantKind::Repeater;
        else if (kind == PlantKind::PuffShroom && challenge->upgrades[1]) kind = PlantKind::FumeShroom;
        else if (kind == PlantKind::WallNut && challenge->upgrades[2]) kind = PlantKind::TallNut;
        square = kind;
        if (runsAllowed || !Beghouled_AnyRun(field)) possible[count++] = kind;
    }
    square = PlantKind::None;
    return possible[RandomBelow(count)];
}
REPLACE(0x425140, 16, Beghouled_PickPlant, s0, eax, s1, s2, s3)

void Beghouled_FillField(Challenge* challenge, MatchField* field, bool runsAllowed) {
    for (int column = 0; column < kMatchColumns; ++column)
        for (int row = 0; row < kMatchRows; ++row)
            if (field->squares[column][row] == PlantKind::None && !challenge->holes[column][row])
                field->squares[column][row] = Beghouled_PickPlant(challenge, column, row, field, runsAllowed);
}
REPLACE_VOID(0x425240, 12, Beghouled_FillField, s0, s1, s2)

// Puts plants on all squares that were empty in the field before, one above the other over the lawn, from where they fall.
void Beghouled_AddNewPlants(Challenge* challenge, MatchField* before, MatchField* field) {
    for (int column = 0; column < kMatchColumns; ++column) {
        int y = 80;
        for (int row = kMatchRows - 1; row >= 0; --row) {
            const PlantKind kind = field->squares[column][row];
            if (before->squares[column][row] != PlantKind::None || kind == PlantKind::None) continue;
            Plant* plant = PlantPool_Allocate(&challenge->board->plants);
            plant->onBoard = true;
            Plant_Initialise(plant, column, row, kind, PlantKind::None);
            y -= kSquareHeight;
            plant->place.y = y;
            Beghouled_StartMoving(challenge, kFalling);
        }
    }
}
REPLACE_VOID(0x4252A0, 4, Beghouled_AddNewPlants, s0, ecx, eax)

// Fills the gaps so that a move is possible. It tries twice; the second field is taken whatever it is.
void Beghouled_NewBoard(Challenge* challenge) {
    MatchField before, field;
    Beghouled_ReadField(&before, challenge);
    const bool runsAllowed = Beghouled_AnyRun(&before);
    for (int attempt = 0; attempt < 2; ++attempt) {
        Beghouled_ReadField(&field, challenge);
        Beghouled_FillField(challenge, &field, runsAllowed);
        if (Beghouled_AnyMove(challenge, &field)) break;
    }
    Beghouled_AddNewPlants(challenge, &before, &field);
}
REPLACE_VOID(0x425360, 0, Beghouled_NewBoard, edi)

void Beghouled_ReplaceAllPlants(Challenge* challenge) {
    EndMessage(challenge->board);
    for (Plant& p : Each<Plant>(challenge->board)) Plant_Remove(&p);
    Beghouled_StartMoving(challenge, kFalling);
}
REPLACE_VOID(0x42B730, 0, Beghouled_ReplaceAllPlants, edi)

// Closes the first crater.
void Beghouled_RepairCrater(Challenge* challenge) {
    EndAdvice(challenge->board, kAdviceCrater);
    EndAdvice(challenge->board, kAdviceCraterBought);
    for (auto& column : challenge->holes) for (int row = 0; row < kMatchRows; ++row) if (column[row]) {
        column[row] = false;
        Beghouled_UpdatePackets(challenge);
        return;
    }
}
REPLACE_VOID(0x424980, 4, Beghouled_RepairCrater, s0)

// Makes the plant flash that comes to this square if the two squares change places (or that stands there, if it is neither).
void Beghouled_FlashHint(Challenge* challenge, int column, int row, int oneColumn, int oneRow, int otherColumn, int otherRow) {
    if (column == oneColumn && row == oneRow) { column = otherColumn; row = otherRow; }
    else if (column == otherColumn && row == otherRow) { column = oneColumn; row = oneRow; }
    PlantsOn on;
    Board_PlantsAt(&on, challenge->board, column, row);
    if (on.plant && on.plant->flash <= kHintFlash) on.plant->flash = kHintFlash;
}
REPLACE_VOID(0x425FC0, 16, Beghouled_FlashHint, s0, s1, s2, eax, s3, ecx, edx)

// Mode 20: a plant dragged far enough changes places with its neighbour on the longer way, if that makes a run; otherwise it only jumps.
void Beghouled_DragPlant(int x, int y, Challenge* challenge) {
    constexpr int kFarEnough = 10, kJump = 30;
    const int wayX = x - challenge->dragX, wayY = y - challenge->dragY;
    const int farX = wayX < 0 ? -wayX : wayX, farY = wayY < 0 ? -wayY : wayY;
    if (farX < kFarEnough && farY < kFarEnough) return;
    Board* board = challenge->board;
    EndAdvice(board, kAdviceDrag);
    challenge->dragging = false;
    const int column = Board_PixelToColumn(board, challenge->dragX, challenge->dragY), row = Board_PixelToRow(board, challenge->dragX, challenge->dragY);
    int stepColumn = 0, stepRow = 0;
    if (farX > farY) stepColumn = wayX > 0 ? 1 : -1;
    else stepRow = wayY > 0 ? 1 : -1;
    MatchField field;
    Beghouled_ReadField(&field, challenge);
    Plant* plant = TopPlant(board, column, row);
    if (!Beghouled_SwapMakesRun(&field, challenge, column, row, column + stepColumn, row + stepRow)) {
        challenge->dragging = false;
        if (!plant) return;
        plant->place.x += kJump * stepColumn;
        plant->place.y += kJump * stepRow;
        PlaySound(challenge->app, kSoundNoMove);
        return;
    }
    Plant* neighbour = TopPlant(board, column + stepColumn, row + stepRow);
    if (plant) PutOnSquare(*plant, column + stepColumn, row + stepRow);
    if (neighbour) PutOnSquare(*neighbour, column, row);
    Beghouled_StartMoving(challenge, kMoving);
}
REPLACE_VOID(0x4242E0, 4, Beghouled_DragPlant, eax, edx, s0)
}  // namespace pvzre
