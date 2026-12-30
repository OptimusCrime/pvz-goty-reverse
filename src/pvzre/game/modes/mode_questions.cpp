// What the special modes ask and allow: pictures to plant, the red line, the slot machine, lesson with the hammer (re/minigames.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Board_SunOnTheWay(Board* board);
void Beghouled_DragPlant(int x, int y, Challenge* challenge);
void Challenge_PuzzleDone(Challenge* challenge, int column, int row);

namespace {
constexpr PlantKind kAny = PlantKind::None;
enum Refusal { kMayPlant = 0, kNotHere = 1, kNotInPicture = 6, kBeyondLine = 7 };  // as Board_CanPlantAt
constexpr int kSlotMachineHandle = 18, kPull = 25;
bool IsPictureMode(Mode mode) { return IsOneOf(mode, Mode::Picture, Mode::Picture2, Mode::Picture3); }

// Who stands on a square, or nobody where the lesson does not let anyone stand.
PlantsOn PlantsOnSquare(Board* board, int column, int row) {
    PlantsOn on{};
    if (static_cast<unsigned>(column) <= 8 && static_cast<unsigned>(row) <= 5 && !(IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro)))
        Board_PlantsAt(&on, board, column, row);
    return on;
}
}  // namespace

void Challenge_FillWithWallnuts(Challenge* challenge) {
    for (int column = 0; column < 9; ++column) for (int row = 0; row < 5; ++row) Board_AddPlantWithEffects(challenge->board, column, row, PlantKind::WallNut, PlantKind::None);
}
REPLACE_VOID(0x42BFC0, 0, Challenge_FillWithWallnuts, ebx)

void Challenge_SlotHandle(Rect* handle, Challenge* challenge) {
    const Bank& bank = *challenge->board->bank;
    *handle = {bank.place.x + 473, bank.place.y, 55, 80};
}
REPLACE_VOID(0x425CF0, 0, Challenge_SlotHandle, eax, ecx)

// The plant the picture wants on a square.
PlantKind Challenge_ArtPlant(Challenge* challenge, int row, int column) {
    if (row >= 6) return kAny;
    switch (challenge->app->mode) {
        case Mode::Picture2: return (&g_lawnPicture2[0][0])[row * 9 + column];
        case Mode::Picture3: return (&g_lawnPicture3[0][0])[row * 9 + column];
        case Mode::Picture: return (&g_lawnPicture1[0][0])[row * 9 + column];
        default: return kAny;
    }
}
REPLACE(0x428560, 0, Challenge_ArtPlant, ecx, eax, edx)

// The picture is done when every square of it has its plant.
void Challenge_CheckPicture(Challenge* challenge, int lastColumn, int lastRow) {
    if (!IsPlaying(*challenge->board)) return;
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 9; ++column) {
            const PlantKind wanted = Challenge_ArtPlant(challenge, row, column);
            if (wanted == kAny) continue;
            const Plant* plant = PlantsOnSquare(challenge->board, column, row).plant;
            if (!plant || plant->type != wanted) return;
        }
    Challenge_PuzzleDone(challenge, lastColumn, lastRow);
}
REPLACE_VOID(0x428800, 12, Challenge_CheckPicture, s0, s1, s2)

void Challenge_PicturePlantPlaced(Challenge* challenge, Plant* plant) {
    App* app = challenge->app;
    if (!app->board || !IsPictureMode(app->mode)) return;
    const PlantKind wanted = Challenge_ArtPlant(challenge, plant->row, plant->column);
    if (wanted == kAny || wanted != plant->type) return;
    constexpr int kSoundMatch = 15, kParticlesRight = 0x46;
    PlaySound(app, kSoundMatch);
    AddParticles(challenge->app, static_cast<float>(plant->place.x + 40), static_cast<float>(plant->place.y + 40), 400000, kParticlesRight);
    Challenge_CheckPicture(challenge, plant->column, plant->row);
}
REPLACE_VOID(0x428FE0, 0, Challenge_PicturePlantPlaced, ebx, edi)

// May this be planted here, as far as the mode is concerned?
int Challenge_MayPlant(Challenge* challenge, int column, int row, PlantKind type) {
    const App& app = *challenge->app;
    if (IsNutLevel(app)) return column > 2 ? kBeyondLine : kMayPlant;
    if (IsZombiePuzzle(app)) {  // plants before the line, zombies beyond it, the one on the rope anywhere on the plants' side
        constexpr PlantKind kRopePacket{66};
        const int line = IsMode(app.mode, Mode{61}, Mode{65}) ? 4 : IsOneOf(app.mode, Mode{66}, Mode{67}, Mode{68}, Mode{70}) ? 5 : 6;
        if (type == kRopePacket) return column >= line ? kNotHere : kMayPlant;
        return Seed_IsZombiePacket(type) && column < line ? kNotHere : kMayPlant;
    }
    if (app.board && IsPictureMode(app.mode)) {
        const PlantKind wanted = Challenge_ArtPlant(challenge, row, column);
        if (wanted != kAny && !IsOneOf(type, wanted, PlantKind::LilyPad, PlantKind::Pumpkin)) return kNotInPicture;
        return app.mode == Mode::Picture2 && (column == 4 || column == 6) && row == 1 ? kNotHere : kMayPlant;  // the eyes stay free
    }
    return IsBossLevel(app) && column >= 8 ? kNotHere : kMayPlant;
}
REPLACE(0x4290D0, 4, Challenge_MayPlant, ecx, ebx, edi, s0)

void Challenge_PlaceBoss(Challenge* challenge) { NewZombie(challenge->board, 0, ZombieKind::Boss); }
REPLACE_VOID(0x42AA60, 0, Challenge_PlaceBoss, eax)

// What the pointer holds is dropped; in the hammer level it holds the hammer again.
void Challenge_PointerCleared(Challenge* challenge) {
    constexpr int kHoldsHammer = 7;
    if (challenge->app->mode == Mode::Beghouled) challenge->dragging = false;
    if (IsHammerLevel(*challenge->app) && IsPlaying(*challenge->board)) challenge->board->hand->holds = kHoldsHammer;
}
REPLACE_VOID(0x425DD0, 0, Challenge_PointerCleared, edx)

// Level 15: once there is sun, the player is told what it is for.
void Challenge_HammerLesson(Challenge* challenge) {
    enum Step { kNone = 0, kPlantGraveBuster = 28, kMore = 29, kDone = 30 };
    if (challenge->board->sun > 0 && challenge->board->lesson == kNone) {
        Tutorial_SetState(challenge->board, kPlantGraveBuster);
        challenge->board->lessonTime = 1500;
    }
    if (challenge->board->lesson == kPlantGraveBuster && challenge->board->lessonTime == 0) {
        Tutorial_SetState(challenge->board, kMore);
        challenge->board->lessonTime = 400;
    }
    if (challenge->board->lesson == kMore && challenge->board->lessonTime == 0) Tutorial_SetState(challenge->board, kDone);
}
REPLACE_VOID(0x430720, 0, Challenge_HammerLesson, eax)

bool Challenge_MouseMove(Challenge* challenge, int x, int y) {
    constexpr int kOnPlant = 1, kNeighbourAsleep = 8;
    if (challenge->app->mode == Mode::Beghouled && IsPlaying(*challenge->board)) {
        if (challenge->dragging) { Beghouled_DragPlant(x, y, challenge); return true; }
        Hit hit;
        Board_HitTest(challenge->board, x, y, &hit);
        if (hit.kind == kOnPlant) return true;
    }
    if (challenge->app->mode == Mode::Garden && challenge->app->focus) {
        if (challenge->state == kNeighbourAsleep) challenge->state = 0;
        challenge->stateTime = 3000;
    }
    return false;
}
REPLACE(0x425460, 0, Challenge_MouseMove, esi, eax, edx)

// A grave rises on the right side, seldom where a plant is not in its way.
void Challenge_PlaceGraveInWave(Challenge* challenge) {
    WeightedSquare squares[5 * 6];
    int count = 0;
    for (int column = 4; column < 9; ++column)
        for (int row = 0; row < 6; ++row) {
            if (!Board_CanAddGrave(challenge->board, column, row)) continue;
            const PlantsOn on = PlantsOnSquare(challenge->board, column, row);
            squares[count++] = {column, row, on.over || on.plant || on.around || on.under ? 1 : 100000};
        }
    if (count == 0) return;
    const WeightedSquare* square = WeightedPick_Grid(squares, count);
    Board_PlaceGrave(challenge, square->column, square->row);
}
REPLACE_VOID(0x42A210, 4, Challenge_PlaceGraveInWave, s0)

// The small window at the handle of the slot machine.
bool Challenge_ToolTip(Challenge* challenge, int x, int y) {
    const App& app = *challenge->app;
    if (!app.board || app.mode != Mode::SlotMachine) return false;
    Hit hit;
    Board_HitTest(challenge->board, x, y, &hit);
    if (hit.kind != kSlotMachineHandle || challenge->board->hand->holds != 0 || challenge->state != 0) return false;
    if (Board_SunOnTheWay(challenge->board) + challenge->board->sun < kPull) {
        NamedText text(names::notEnoughSun);
        ToolTip_SetWarning(challenge->board->toolTip, &text);
    }
    Rect handle;
    Challenge_SlotHandle(&handle, challenge);
    {
        NamedText text(names::slotMachineTip);
        ToolTip_SetBody(challenge->board->toolTip, &text);
    }
    ToolTip& tip = *challenge->board->toolTip;
    tip.x = handle.x + 15;
    tip.y = handle.y + 65;
    tip.visible = true;
    tip.centred = true;
    return true;
}
REPLACE(0x4254F0, 0, Challenge_ToolTip, edi, edx, ecx)
}  // namespace pvzre
