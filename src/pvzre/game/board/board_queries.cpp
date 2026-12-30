// What is on the board: walking through its records, counting and finding (re/board.md, re/board_life.md).
#include "game/records.h"
#include "replace.h"

namespace pvzre {
namespace {
// The next live record after `at` (from the first one if it is null). At the end `at` becomes the end mark and the answer is false.
template <class T> bool Next(Pool<T>& pool, T*& at) {
    for (T* record = at ? at + 1 : pool.block; record < pool.block + pool.used; ++record)
        if (record->id >> 16 && !record->gone) { at = record; return true; }
    at = reinterpret_cast<T*>(-1);
    return false;
}
// All live records of a pool for a range-for.
template <class T> struct Live {
    Pool<T>& pool;
    struct Iterator {
        Pool<T>* pool; T* at;
        T& operator*() const { return *at; }
        Iterator& operator++() { if (!Next(*pool, at)) at = nullptr; return *this; }
        bool operator!=(const Iterator& other) const { return at != other.at; }
    };
    Iterator begin() { Iterator first{&pool, nullptr}; ++first; return first; }
    Iterator end() { return {&pool, nullptr}; }
};
template <class T> Live(Pool<T>&) -> Live<T>;
bool StillWaits(const Mower& mower) { return mower.state != 2 && mower.state != 3; }
}  // namespace

bool Board_NextZombie(Board* board, Zombie** at) { return Next(board->zombies, *at); }
REPLACE(0x4204A0, 0, Board_NextZombie, edx, esi)
bool Board_NextPlant(Board* board, Plant** at) { return Next(board->plants, *at); }
REPLACE(0x420500, 0, Board_NextPlant, edx, esi)
bool Board_NextProjectile(Board* board, Projectile** at) { return Next(board->projectiles, *at); }
REPLACE(0x420560, 0, Board_NextProjectile, edx, esi)
bool Board_NextCoin(Board* board, Coin** at) { return Next(board->coins, *at); }
REPLACE(0x4205C0, 0, Board_NextCoin, edx, esi)
bool Board_NextLawnMower(Board* board, Mower** at) { return Next(board->mowers, *at); }
REPLACE(0x420620, 0, Board_NextLawnMower, edx, esi)
bool Board_NextGridItem(Board* board, GridItem** at) { return Next(board->gridItems, *at); }
REPLACE(0x420680, 0, Board_NextGridItem, edx, esi)

// Enemies the player still has to beat: with a head, not dying, not turned, not only shown in the street.
int Board_CountZombies(Board* board) {
    int count = 0;
    for (Zombie& z : Live{board->app->board->zombies}) {
        const bool dying = z.state >= ZombieState::Dying && z.state <= ZombieState::Mown, onlyShown = z.wave == -2 || z.wave == -3;
        if (z.hasHead && !dying && !z.turned && !onlyShown) ++count;
    }
    return count;
}
REPLACE(0x40C050, 0, Board_CountZombies, ebx)

Zombie* Board_FindBoss(Board* board) {
    for (Zombie& z : Live{board->zombies}) if (z.type == ZombieKind::Boss) return &z;
    return nullptr;
}
REPLACE(0x420F40, 0, Board_FindBoss, edx)

int Board_CountMowers(Board* board) {
    int count = 0;
    for (Mower& m : Live{board->mowers}) if (StillWaits(m)) ++count;
    return count;
}
REPLACE(0x40C0D0, 0, Board_CountMowers, edx)

Mower* Board_BottomLawnMower(Board* board) {
    Mower* lowest = nullptr;
    for (Mower& m : Live{board->mowers}) if (StillWaits(m) && (!lowest || m.row > lowest->row)) lowest = &m;
    return lowest;
}
REPLACE(0x40F3A0, 0, Board_BottomLawnMower, edx)

GridItem* Board_GridItemAt(Board* board, ItemKind type, int column, int row) {
    for (GridItem& g : Live{board->gridItems}) if (g.type == type && g.column == column && g.row == row) return &g;
    return nullptr;
}
REPLACE(0x40C320, 4, Board_GridItemAt, edx, s0, ebx, edi)

GridItem* Board_FindRake(Board* board) {
    for (GridItem& g : Live{board->gridItems}) if (g.type == ItemKind::Rake) return &g;
    return nullptr;
}
REPLACE(0x40C370, 0, Board_FindRake, edx)

int Board_CountSunPlants(Board* board) {
    int count = 0;
    for (Plant& p : Live{board->plants}) if (IsOneOf(p.type, PlantKind::Sunflower, PlantKind::SunShroom, PlantKind::TwinSunflower)) ++count;
    return count;
}
REPLACE(0x410930, 0, Board_CountSunPlants, edx)

int Board_CountPlants(Board* board, PlantKind type) {
    int count = 0;
    for (Plant& p : Live{board->plants}) if (p.type == type) ++count;
    return count;
}
REPLACE(0x410970, 0, Board_CountPlants, edx, ebx)

int Board_CountCoins(Board* board, CoinKind type) {
    int count = 0;
    for (Coin& c : Live{board->coins}) if (c.type == type) ++count;
    return count;
}
REPLACE(0x420920, 0, Board_CountCoins, edx, ebx)
}  // namespace pvzre
