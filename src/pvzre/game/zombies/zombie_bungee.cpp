// The zombie on the rope: picks a square, comes down, takes the plant or leaves another zombie there (re/zombie_life.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using P = PlantKind;
namespace {
constexpr int kPlantHeld = 1, kPlantInTheAir = 2;
bool GivesSun(P type) { return IsOneOf(type, P::Sunflower, P::TwinSunflower, P::SunShroom); }
}

// How many of these zombies are after a plant that gives sun.
int Zombie_BungeeSquareTaken(Zombie* zombie) {
    int count = 0;
    for (Zombie& z : Each<Zombie>(zombie->board)) {
        if (z.gone || IsDying(z) || z.type != ZombieKind::Bungee || z.targetColumn == -1) continue;
        const Plant* plant = TopOf(PlantsOf(zombie->board, z.targetColumn, z.row));
        if (plant && GivesSun(plant->type)) ++count;
    }
    return count;
}
REPLACE(0x538DE0, 4, Zombie_BungeeSquareTaken, s0)

// By chance, squares with a plant ten thousand times as likely as empty ones; one plant that gives sun is left.
void Zombie_BungeePickTarget(Zombie* zombie, int onlyColumn) {
    constexpr int kEmpty = 1, kPlanted = 10000, kGrave = 1;
    Board* board = zombie->board;
    const int taken = Zombie_BungeeSquareTaken(zombie);
    const bool sunToo = taken != Board_CountSunPlants(board) - 1;
    WeightedSpot spots[54];
    int count = 0;
    for (int column = 0; column < 9; ++column) {
        if (onlyColumn != -1 && onlyColumn != column) continue;
        for (int row = 0; row < 6; ++row) {
            if (Board_GridItemAt(board, kGrave, column, row) || static_cast<int>(board->squares[column][row]) == 2) continue;
            int weight = kEmpty;
            if (const Plant* plant = TopOf(PlantsOf(board, column, row))) {
                if ((!sunToo && GivesSun(plant->type)) || IsOneOf(plant->type, P::GraveBuster, P::CobCannon)) continue;
                weight = kPlanted;
            }
            if (!Board_BungeeAt(board, column, row)) spots[count++] = {column, row, weight};
        }
    }
    if (count == 0) { Zombie_Remove(zombie); return; }
    const WeightedSpot* spot = WeightedPick_Grid(spots, count);
    zombie->targetColumn = spot->column;
    zombie->row = spot->row;
    zombie->drawOrder = RowOrder(zombie->row, kLayerZombies);
    zombie->x = static_cast<float>(Board_ColumnToPixelX(board, zombie->targetColumn, zombie->row));
    zombie->y = Zombie_PosYForRow(zombie, zombie->row);
}
REPLACE_VOID(0x538EF0, 8, Zombie_BungeePickTarget, s0, s1)

void Zombie_BungeeCarry(Zombie* zombie, int column, int row, Zombie* carried) {
    zombie->drawOrder = RowOrder(row, kLayerZombies);
    zombie->targetColumn = column;
    zombie->row = row;
    zombie->x = static_cast<float>(Board_ColumnToPixelX(zombie->board, column, row));
    zombie->y = Zombie_PosYForRow(zombie, row);
    Zombie_PlayTrack(zombie, "anim_raise", 3, 0, 36);
    zombie->leader = carried->id;
    carried->x = static_cast<float>(zombie->x - 15.0);
    carried->row = row;
    carried->drawOrder = zombie->drawOrder;
    carried->y = Zombie_PosYForRow(zombie, row);
    carried->heightKind = HeightKind::Hangs;
    Zombie_PlayTrack(carried, "anim_idle", 0, 0, 0);
    carried->drawOrder = zombie->drawOrder + 1;
}
REPLACE_VOID(0x539180, 4, Zombie_BungeeCarry, ebx, ecx, eax, s0)

void Zombie_BungeeGrab(Zombie* zombie) {
    Zombie_PlayTrack(zombie, "anim_grab", 3, 20, 24);
    Plant* plant = TopOf(PlantsOf(zombie->board, zombie->targetColumn, zombie->row));
    if (!plant || !StandsThere(*plant) || plant->type == P::CobCannon) return;
    zombie->targetPlant = plant->id;
    plant->carried = kPlantHeld;
    zombie->drawOrder = RowOrder(zombie->row, kLayerInFront);
}
REPLACE_VOID(0x539470, 0, Zombie_BungeeGrab, eax)

void Zombie_BungeeLiftPlant(Zombie* zombie) {
    constexpr int kSoundTaken = 68;
    Zombie_PlayTrack(zombie, "anim_raise", 3, 0, 36);
    Plant* plant = zombie->board->plants.Find(zombie->targetPlant);
    if (!plant) return;
    plant->carried = kPlantInTheAir;
    PlayVaried(zombie->app, kSoundTaken);
    if (Animation* a = FindAnimation(*zombie->app, plant->animations[0])) a->rate = 0.1f;
    if (plant->type == P::Cattail && PlantsOf(zombie->board, zombie->targetColumn, zombie->row).around) Board_AddPlant(zombie->board, zombie->targetColumn, zombie->row, P::LilyPad, P::None);
    if (IsZombiePuzzle(*zombie->app)) IZombie_SunForPlant(zombie->board->challenge, plant);
}
REPLACE_VOID(0x539570, 0, Zombie_BungeeLiftPlant, eax)

void Zombie_BungeeLand(Zombie* zombie) {
    constexpr int kSoundComes = 44, kSoundUmbrella = 73, kInFrontOfAll = 400001;
    App* app = zombie->app;
    if (zombie->state == ZombieState::BungeeTarget && zombie->height < 1500 && !IsBossLevel(*app)) {
        PlayVaried(app, kSoundComes);
        zombie->state = ZombieState::BungeeComes;
    }
    if (zombie->height > 40) return;
    if (Plant* umbrella = Board_UmbrellaAt(zombie->board, zombie->targetColumn, zombie->row)) {
        PlaySample(app, g_soundBoing);
        PlayVaried(app, kSoundUmbrella);
        Plant_DoSpecial(umbrella);
        zombie->state = ZombieState::BungeeRises;
        zombie->drawOrder = kInFrontOfAll;
        zombie->bouncedOff = true;
        return;
    }
    if (zombie->height > 0) return;
    zombie->height = 0;
    if (Zombie* carried = zombie->board->zombies.Find(zombie->leader)) {
        carried->heightKind = HeightKind::Ground;
        Zombie_ChooseWalkAnimation(carried, 0);
        zombie->leader = 0;
        zombie->state = ZombieState::BungeeRises;
        Zombie_PlayTrack(zombie, "anim_raise", 3, 0, 36);
        return;
    }
    zombie->state = ZombieState::BungeeWaits;
    zombie->stateTime = 300;
    Zombie_PlayTrack(zombie, "anim_idle", 0, 5, 24);
    SurelyBodyOf(zombie)->at = 0.5f;
}
REPLACE_VOID(0x5396F0, 4, Zombie_BungeeLand, s0)

void Zombie_UpdateType20(Zombie* zombie) {
    constexpr int kSoundGroupScreams = 74;
    constexpr float kHeardFrom = 2596;
    if (zombie->gone || IsDying(*zombie) || zombie->frozen > 0 || zombie->held > 0) return;
    switch (zombie->state) {
        case ZombieState::BungeeTarget: case ZombieState::BungeeComes: {
            const float before = zombie->height;
            zombie->height = static_cast<float>(before - 8.0);
            if (zombie->height <= kHeardFrom && before > kHeardFrom && zombie->leader == 0) App_PlaySoundGroup(zombie->app, kSoundGroupScreams);
            Zombie_BungeeLand(zombie);
            break;
        }
        case ZombieState::BungeeWaits: if (zombie->stateTime <= 0) { Zombie_BungeeGrab(zombie); zombie->state = ZombieState::BungeeGrabs; } break;
        case ZombieState::BungeeGrabs: if (SurelyBodyOf(zombie)->loops > 0) { Zombie_BungeeLiftPlant(zombie); zombie->state = ZombieState::BungeeRises; } break;
        case ZombieState::BungeeRises:
            zombie->height = static_cast<float>(zombie->height + 8.0);
            if (zombie->height >= 600) Zombie_Remove(zombie);
            break;
        case ZombieState::BungeeHit: if (zombie->stateTime <= 0) Zombie_DieWithLoot(zombie); break;
        case ZombieState::BungeeHangs:
            zombie->height = static_cast<float>(Curve_WholeNumber(200, 0, zombie->stateTime, 40, 0, 12));
            if (zombie->stateTime <= 0) zombie->stateTime = 200;
            break;
        default: break;
    }
    zombie->place.x = Whole(zombie->x);
    zombie->place.y = Whole(zombie->y);
}
REPLACE_VOID(0x539990, 0, Zombie_UpdateType20, edi)
}  // namespace pvzre
