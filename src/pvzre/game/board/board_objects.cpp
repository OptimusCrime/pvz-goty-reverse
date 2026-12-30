// New things on the board, and taking them away (re/board.md, re/board_life.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
void GridItem_GraveEffects(GridItem* item);
void GridItem_Remove(GridItem* item);
void GridItem_Update(GridItem* item);
bool Board_CanAddGrave(Board* board, int column, int row);
GridItem* GridItemPool_Allocate(Pool<GridItem>* pool);

namespace {
constexpr int kRowOrder = 10000;
GridItem* AddItem(Board* board, ItemKind type, int column, int row, int order) {
    GridItem* item = GridItemPool_Allocate(&board->gridItems);
    item->type = type;
    item->drawOrder = order + kRowOrder * row;
    item->column = column;
    item->row = row;
    return item;
}
// It rises from a little below the ground, each one from another depth.
GridItem* AddGrave(Board* board, int column, int row) {
    GridItem* grave = AddItem(board, ItemKind::Grave, column, row, 301003);
    grave->count = -RandomBelow(50);
    return grave;
}
}  // namespace

GridItem* Board_AddLadder(Board* board, int column, int row) { return AddItem(board, ItemKind::Ladder, column, row, 302800); }
REPLACE(0x40C420, 4, Board_AddLadder, eax, s0, edi)
GridItem* Board_AddCrater(Board* board, int column, int row) { return AddItem(board, ItemKind::Crater, column, row, 200001); }
REPLACE(0x40C460, 4, Board_AddCrater, eax, s0, edi)

int Board_CountGraves(Board* board) {
    int count = 0;
    for (const GridItem& item : Each<GridItem>(board)) if (item.type == ItemKind::Grave) ++count;
    return count;
}
REPLACE(0x415D90, 0, Board_CountGraves, edx)

// Lawn or raised ground without a grave, crater or ladder.
bool Board_CanAddGrave(Board* board, int column, int row) {
    if (!IsOneOf(board->squares[column][row], SquareKind::Grass, SquareKind::High)) return false;
    for (const GridItem& item : Each<GridItem>(board)) if (item.column == column && item.row == row && IsOneOf(item.type, ItemKind::Grave, ItemKind::Crater, ItemKind::Ladder)) return false;
    return true;
}
REPLACE(0x40C3B0, 0, Board_CanAddGrave, edx, edi, ebx)

// So many graves in one column, in rows drawn from the level's own generator until all have found room.
void Board_AddGraves(Board* board, int column, int amount, Random* random) {
    for (int made = 0; made < amount;) {
        const int row = Random_Below(random, 6);
        if (!Board_CanAddGrave(board, column, row)) continue;
        AddGrave(board, column, row);
        ++made;
    }
}
REPLACE_VOID(0x40C4A0, 12, Board_AddGraves, s0, eax, s1, s2)

// A grave comes up; what is planted there goes.
void Board_PlaceGrave(Challenge* challenge, int column, int row) {
    for (Plant& p : Each<Plant>(challenge->board)) if (p.column == column && p.row == row) Plant_Remove(&p);
    challenge->board->gravesRise = true;
    GridItem_GraveEffects(AddGrave(challenge->board, column, row));
}
REPLACE_VOID(0x42A170, 4, Board_PlaceGrave, s0, ebx, edi)

// One grave at random gets its mark.
void Board_PickGrave(Board* board) {
    GridItem* graves[128];
    int count = 0;
    for (GridItem& item : Each<GridItem>(board)) if (item.type == ItemKind::Grave) graves[count++] = &item;
    if (count) graves[RandomBelow(count)]->look = 1;
}
REPLACE_VOID(0x415DD0, 0, Board_PickGrave, edx)

// Graves come up, craters fill while the level plays, and each item does its own.
void Board_UpdateGridItems(Board* board) {
    for (GridItem& item : Each<GridItem>(board)) {
        if (board->gravesRise && item.type == ItemKind::Grave && item.count < 100) ++item.count;
        if (item.type == ItemKind::Crater && board->app->state == AppState::Playing) {
            if (item.count > 0) --item.count;
            if (item.count == 0) GridItem_Remove(&item);
        }
        GridItem_Update(&item);
    }
}
REPLACE_VOID(0x421300, 0, Board_UpdateGridItems, edi)

Plant* Board_AddPlant(Board* board, int column, int row, PlantKind type, PlantKind copied) {
    Plant* plant = PlantPool_Allocate(&board->plants);
    plant->asleepFlag = true;  // stands on the board
    Plant_Initialise(plant, column, row, type, copied);
    return plant;
}
REPLACE(0x4102A0, 16, Board_AddPlant, eax, s0, s1, s2, s3)

Projectile* Board_AddProjectile(Board* board, int x, int y, int order, int row, ShotKind type) {
    Projectile* shot = ProjectilePool_Allocate(&board->projectiles);
    Projectile_Initialise(shot, x, y, order, row, type);
    return shot;
}
REPLACE(0x410BA0, 20, Board_AddProjectile, eax, s0, s1, s2, s3, s4)

Zombie* Board_ZombieFromId(Board* board, std::uint32_t id) { return board->zombies.Find(id); }
REPLACE(0x4203A0, 0, Board_ZombieFromId, edx, ecx)

void Board_ReleaseZombies(Board* board) { for (Zombie& z : Each<Zombie>(board)) Zombie_Release(&z); }
REPLACE_VOID(0x416720, 0, Board_ReleaseZombies, edi)
// Those that stood in the street while plants were chosen.
void Board_RemovePreviewZombies(Board* board) { for (Zombie& z : Each<Zombie>(board)) if (z.wave == -2) Zombie_Remove(&z); }
REPLACE_VOID(0x411470, 0, Board_RemovePreviewZombies, ebx)
void Board_RemoveAllOtherZombies(Board* board) { for (Zombie& z : Each<Zombie>(board)) if (!z.gone && !IsDying(z)) Zombie_Remove(&z); }
REPLACE_VOID(0x4113A0, 0, Board_RemoveAllOtherZombies, edi)
// The turned ones that have left the lawn on the right.
void Board_RemoveWalkedOut(Board* board) {
    for (Zombie& z : Each<Zombie>(board)) if (!z.gone && !IsDying(z) && z.turned && z.x > 720.0f) Zombie_Remove(&z);
}
REPLACE_VOID(0x411400, 0, Board_RemoveWalkedOut, edi)

// Any enemy that still has its head.
bool Board_EnemyWithHeadLeft(Board* board) {
    for (const Zombie& z : Each<Zombie>(board)) if (z.hasHead && !z.gone && !IsDying(z) && !z.turned) return true;
    return false;
}
REPLACE(0x40BFF0, 0, Board_EnemyWithHeadLeft, edx)

int Board_CountGargantuars(Board* board) {
    int count = 0;
    for (const Zombie& z : Each<Zombie>(board->app->board))
        if (z.hasHead && !z.gone && !IsDying(z) && !IsOnlyShown(z) && IsOneOf(z.type, ZombieKind::Giant, ZombieKind::RedEyedGiant)) ++count;
    return count;
}
REPLACE(0x40BF60, 0, Board_CountGargantuars, ebx)

// Is another bungee already on its way to this square?
bool Board_BungeeAt(Board* board, int column, int row) {
    for (const Zombie& z : Each<Zombie>(board))
        if (!z.gone && !IsDying(z) && z.type == ZombieKind::Bungee && z.row == row && z.targetColumn == column) return true;
    return false;
}
REPLACE(0x420ED0, 0, Board_BungeeAt, edx, ebx, edi)

// Health of a wave that still counts: what each zombie has itself and on its head, a fifth of its shield, its balloon.
// Not the bungees, nor those who follow a leader.
int Board_WaveHealth(Board* board, int wave) {
    int sum = 0;
    for (const Zombie& z : Each<Zombie>(board)) {
        if (z.wave != wave || z.turned || z.gone || IsDying(z) || z.type == ZombieKind::Bungee || z.leader) continue;
        const int own = z.health + z.headItemHealth + sum;
        sum = Whole(own + z.shieldHealth * static_cast<double>(0.2f)) + z.balloonHealth;
    }
    return sum;
}
REPLACE(0x416350, 4, Board_WaveHealth, ebx, s0)
}  // namespace pvzre
