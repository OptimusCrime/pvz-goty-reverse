// The hammer's level: who rises from the graves, and when (re/minigames.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);

namespace {
constexpr PlantKind kEatsGraves = PlantKind::GraveBuster;
constexpr int kGrave = 1, kLasts = 2000;

// Of a hundred, for each sixth of the level.
constexpr int kThreeAtOnce[] = {0, 0, 0, 0, 10, 13}, kTwoAtOnce[] = {0, 30, 10, 10, 15, 18};
constexpr int kBuckets[] = {0, 0, 0, 10, 15, 15}, kCones[] = {0, 0, 30, 30, 30, 30};

bool IsBeingEaten(Board* board, const GridItem& grave) {
    if (static_cast<unsigned>(grave.column) > 8 || static_cast<unsigned>(grave.row) > 5) return false;
    if (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro)) return false;
    PlantsOn on;
    Board_PlantsAt(&on, board, grave.column, grave.row);
    return on.plant && on.plant->type == kEatsGraves;
}
// A pause that gets shorter as the level goes on.
int Pause(float part, double first, double last) {
    const float value = static_cast<float>(part <= 0 ? first : part >= 1 ? last : (last - first) * part + first);
    return static_cast<int>(value > 0 ? value + 0.5 : value - 0.5);
}
}  // namespace

void Challenge_UpdateHammerZombies(Challenge* challenge) {
    Board* board = challenge->board;
    if (board->wavesStarted == board->waves && board->nextWaveIn == 0) return;
    --board->nextWaveIn;
    if (board->nextWaveIn == 100 && board->wavesStarted > 0) {
        const int missing = 5 - Board_CountGraves(board);
        Board_ScatterGraves(challenge, missing < 1 ? 1 : missing);
    }
    if (board->nextWaveIn == 5) Board_WaveSounds(board);
    if (board->nextWaveIn == 0) {
        board->nextWaveIn = board->waveWait = kLasts;
        ++board->wavesStarted;
        challenge->stateTime = board->wavesStarted == board->waves ? 300 : 1;
    } else if (board->nextWaveIn < 300) return;
    if (--challenge->stateTime != 0) return;

    const int sixth = (board->wavesStarted * 6 - 6) / 12, part = sixth <= 0 ? 0 : sixth >= 5 ? 5 : sixth;
    const int drawnCount = RandomBelow(100), drawnType = RandomBelow(100);
    const bool last = board->wavesStarted == board->waves;
    int count = last ? 20 : drawnCount < kThreeAtOnce[part] ? 3 : drawnCount < kTwoAtOnce[part] + kThreeAtOnce[part] ? 2 : 1;
    ZombieKind type = drawnType < kBuckets[part] && count < 3 ? ZombieKind::Bucket : drawnType < kCones[part] + kBuckets[part] ? ZombieKind::Cone : ZombieKind::Ordinary;

    GridItem* graves[60];
    Weighted choice[60];
    int found = 0;
    for (GridItem& g : Each<GridItem>(board)) {
        if (g.type != kGrave || IsBeingEaten(board, g)) continue;
        graves[found] = &g;
        choice[found] = {static_cast<std::uintptr_t>(found), 1};
        ++found;
    }
    constexpr int kFasterAndFaster = 2;
    float fastest = static_cast<float>(Curve_WholeNumber(1, 12, board->wavesStarted, 1, 3, kFasterAndFaster));
    if (count > found) count = found;
    for (int i = 0; i < count; ++i) {
        const std::uintptr_t picked = WeightedPick(choice, found)->value;
        const GridItem* grave = graves[picked];
        choice[picked].weight = 0;
        if (last) {
            constexpr ZombieKind kStrong[] = {ZombieKind::Cone, ZombieKind::Bucket};
            type = kStrong[RandomBelow(2)];
            fastest = 2;
        }
        const int wave = board->wavesStarted;
        Zombie* zombie = Board_AddZombie(board, type, Board_PickRow(board, type), wave);
        if (!zombie) break;
        Zombie_RiseFromGrave(zombie, grave->column, grave->row);
        zombie->stateTime = 50;
        zombie->speed = static_cast<float>(RandomFloatBelow(static_cast<float>(fastest - 0.5)) + 0.5);
        Zombie_SetAnimationSpeed(zombie);
    }
    const float done = static_cast<float>((board->wavesStarted - 1) / 11.0);
    const int shortest = Pause(done, 100, 30), longest = Pause(done, 200, 60);
    challenge->stateTime = RandomBelow(longest - shortest + 1) + shortest;
    if (last) board->nextWaveIn = challenge->stateTime = 0;
}
REPLACE_VOID(0x429B50, 4, Challenge_UpdateHammerZombies, s0)
}  // namespace pvzre
