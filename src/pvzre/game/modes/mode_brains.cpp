// The puzzles where the player sends the zombies (modes 61 to 70): plants that stand still, brains at the left edge (re/puzzle_rules.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
bool Challenge_PresentIsDue(Challenge* challenge);
void Challenge_PuzzleDone(Challenge* challenge, int column, int row);
void Challenge_RoundPresent(Challenge* challenge, int column, int row);
int Curve_WholeNumber(int start, int end, int now, int from, int to, int curve);

namespace {
constexpr int kFlattened = 29, kBrains = 5;
constexpr int kAdviceGoal = 0x38, kSoundSquashed = 0x15;
constexpr int kExplosion = 0x30;  // the particles of a potato mine

int SunIn(const Coin& c) { return c.type == CoinKind::Sun ? 25 : c.type == CoinKind::SmallSun ? 15 : c.type == CoinKind::LargeSun ? 50 : 0; }
}  // namespace

// Which zombie a packet of these puzzles stands for; other kinds are given back as they are.
int IZombie_PacketToZombie(int packet) {
    constexpr int kFirst = 60;
    static constexpr int kZombies[] = {0, 2, 3, 4, 21, 17, 20, 7, 16, 6, 12, 18, 8, 23, 24};
    return packet >= kFirst && packet < kFirst + 15 ? kZombies[packet - kFirst] : packet;
}
REPLACE(0x42DC30, 0, IZombie_PacketToZombie, eax)

// A plant of the puzzle does not move; a mine is ready.
void IZombie_StopPlant(Challenge* challenge, Plant* plant) {
    for (std::uint32_t id : plant->animations) if (Animation* a = FindAnimation(*challenge->app, id)) a->rate = 0;
    if (plant->type == PlantKind::PotatoMine) {
        Plant_PlayTrack(plant, names::partArmed, 0, 0, 0);
        plant->state = PlantState::MineReady;
    }
    plant->blinkTime = 0;
    Plant_UpdateAnimation(plant);
}
REPLACE_VOID(0x42E120, 4, IZombie_StopPlant, eax, s0)

void IZombie_AddPlant(Challenge* challenge, PlantKind type, int column, int row) {
    if (Board_CanPlantAt(challenge->board, column, row, type) != 0) return;
    Plant* plant = PlantPool_Allocate(&challenge->board->plants);
    plant->onBoard = true;
    Plant_Initialise(plant, column, row, type, PlantKind::None);
    IZombie_StopPlant(challenge, plant);
}
REPLACE_VOID(0x42E2A0, 8, IZombie_AddPlant, edi, s0, s1, ebx)

// Plants of a kind on free squares of a row, or of any row if it is -1. Two kinds stand only in the last three columns before the line.
void Challenge_PlacePlantAtRandom(Challenge* challenge, PlantKind type, int count, int row) {
    const Mode mode = challenge->app->mode;
    int columns = 6;
    if (IsMode(mode, Mode{61}, Mode{65})) columns = 4;
    else if (IsOneOf(mode, Mode{66}, Mode{67}, Mode{68}, Mode{70})) columns = 5;
    WeightedSquare squares[54];
    int free = 0;
    for (int r = row == -1 ? 0 : row, last = row == -1 ? 4 : row; r <= last; ++r)
        for (int column = 0; column < columns; ++column) {
            if (Board_CanPlantAt(challenge->board, column, r, type) != 0) continue;
            if (IsOneOf(type, PlantKind::WallNut, PlantKind::Torchwood) && column < columns - 3) continue;
            squares[free++] = {column, r, 1};
        }
    if (count > free) count = free;
    for (; count > 0; --count) {
        WeightedSquare* square = WeightedPick_Grid(squares, free);
        Plant* plant = PlantPool_Allocate(&challenge->board->plants);
        plant->onBoard = true;
        Plant_Initialise(plant, square->column, square->row, type, PlantKind::None);
        square->weight = 0;
        IZombie_StopPlant(challenge, plant);
    }
}
REPLACE_VOID(0x42E300, 12, Challenge_PlacePlantAtRandom, s0, s1, s2, eax)

// The sun still in a sunflower that is squashed or carried off.
void IZombie_SunForPlant(Challenge* challenge, Plant* plant) {
    if (plant->type != PlantKind::Sunflower) return;
    const int suns = plant->health / 40 + 1;
    for (int i = 0; i < suns; ++i) Board_AddCoin(challenge->board, plant->place.x + 5 * i, plant->place.y, CoinKind::Sun, 2);
}
REPLACE_VOID(0x42F780, 4, IZombie_SunForPlant, s0, esi)

// Puts a zombie on a square; the one that hangs on a rope comes down on it.
void IZombie_PlaceZombie(Challenge* challenge, ZombieKind type, int column, int row) {
    Zombie* zombie = Board_AddZombie(challenge->board, type, row, 0);
    const int x = Board_ColumnToPixelX(challenge->board, column, row);
    if (type != ZombieKind::Bungee) { zombie->x = static_cast<float>(x - 30.0); return; }
    zombie->targetColumn = column;
    zombie->row = row;
    zombie->x = static_cast<float>(x);
    zombie->y = Zombie_PosYForRow(zombie, row);
    zombie->drawOrder = OrderInRow(row, 301007);
}
REPLACE_VOID(0x42DCE0, 8, IZombie_PlaceZombie, ecx, s0, s1, eax)

// The brain this zombie's bite reaches, if it is still whole.
GridItem* IZombie_ZombieAtBrain(Challenge* challenge, Zombie* zombie) {
    if (zombie->type == ZombieKind::Bungee || Zombie_WalksRight(zombie)) return nullptr;
    Rect bite;
    Zombie_BiteBox(&bite, zombie);
    int reach = zombie->state == ZombieState::PoleRuns ? zombie->place.x + 50 : bite.x;
    if (zombie->type == ZombieKind::Balloon) reach += 15;
    if (reach > 20) return nullptr;
    GridItem* brain = Board_GridItemAt(challenge->board, ItemKind::Brain, 0, zombie->row);
    return brain && brain->look != kFlattened ? brain : nullptr;
}
REPLACE(0x42F5C0, 4, IZombie_ZombieAtBrain, s0, eax)

// One brain less. The first four bring money, the last one the end; in the puzzle without end it brings money too, unless a present is due.
void IZombie_BrainEaten(Challenge* challenge, GridItem* brain) {
    Challenge* counted = challenge->board->challenge;
    ++counted->points;
    challenge->board->meter = Curve_WholeNumber(0, kBrains, challenge->board->challenge->points, 0, 150, 1);
    if (challenge->board->challenge->points == kBrains) {
        if (challenge->app->mode == Mode::ZombiePuzzleLast) Challenge_RoundPresent(challenge, 0, brain->row);
        else Challenge_PuzzleDone(challenge->board->challenge, 0, brain->row);
    }
    Board* board = challenge->board;
    if (board->challenge->points == kBrains && Challenge_PresentIsDue(challenge)) return;
    Board_DropReward(board, static_cast<int>(brain->x + 40.0_r), static_cast<int>(brain->y - 50.0_r), 12);
}
REPLACE_VOID(0x42F660, 0, IZombie_BrainEaten, esi, ebx)

// One bite. Is there a brain?
bool IZombie_EatBrain(Challenge* challenge, Zombie* zombie) {
    GridItem* brain = IZombie_ZombieAtBrain(challenge, zombie);
    if (!brain) return false;
    Zombie_StartEating(zombie);
    if (--brain->count <= 0) {
        PlaySample(challenge->app, g_soundGulp);
        GridItem_Remove(brain);
        IZombie_BrainEaten(challenge, brain);
    }
    return true;
}
REPLACE(0x42F720, 4, IZombie_EatBrain, s0, edi)

void IZombie_FlattenBrain(Challenge* challenge, GridItem* brain) {
    brain->drawOrder = OrderInRow(brain->row, 301000);
    brain->look = kFlattened;
    brain->count = 500;
    PlaySound(brain->app, kSoundSquashed);
    IZombie_BrainEaten(challenge, brain);
}
REPLACE_VOID(0x42F7E0, 4, IZombie_FlattenBrain, s0, eax)

void IZombie_ShowGoal(Challenge* challenge) { ShowAdviceOnce(challenge->board, kAdviceGoal, names::brainsGoal); }
REPLACE_VOID(0x42EFD0, 4, IZombie_ShowGoal, s0)

// Lost without zombies, without sun for another one, and with nothing under way that could still change it.
void IZombie_Update(Challenge* challenge) {
    int sun = challenge->board->sun;
    for (Coin& c : Each<Coin>(challenge->board)) sun += SunIn(c);
    for (Zombie& z : Each<Zombie>(challenge->board))
        if (!z.gone && !IsDying(z) && z.state != ZombieState::PoleLeaps && !z.eating && z.flash < -500) Zombie_StartWalkAnimation(&z);
    bool underWay = false;
    for (Plant& p : Each<Plant>(challenge->board)) if (IsOneOf(p.state, PlantState::SquashLands, PlantState::SquashLies, PlantState::ChomperBites, PlantState::ChomperCaught)) { underWay = true; break; }  // a squash jumps, a chomper bites
    Board* board = challenge->board;
    Particles* particles = nullptr;
    while (Board_NextParticleSystem(board, &particles)) if (particles->kind == kExplosion) { underWay = true; break; }
    if (challenge->app->board->zombies.live != 0 || sun >= 50 || !IsPlaying(*board) || underWay) return;
    for (Coin& c : Each<Coin>(board)) if (IsOneOf(c.type, CoinKind::Silver, CoinKind::Gold, CoinKind::Diamond)) Coin_Remove(&c);
    Board_ZombieGotThrough(challenge->board, nullptr);
}
REPLACE_VOID(0x42F080, 4, IZombie_Update, s0)
}  // namespace pvzre
