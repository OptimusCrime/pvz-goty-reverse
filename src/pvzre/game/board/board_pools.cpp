// The pools of coins, mowers and grid items: taking a slot, freeing all (re/board.md).
#include <cstddef>
#include <cstring>

#include "framework/library.h"
#include "game/board/board_originals.h"

namespace pvzre {
Attachment* Attachment_Construct(Attachment* attachment);
GridItem* GridItem_Construct(GridItem* item);
Zombie* Zombie_Construct(Zombie* zombie);

namespace {
// The first free slot, or a new one at the end; free ones hold the number of the next free one in place of their id.
// The record is cleared up to its id, which is made of the slot and a running number that is never 0.
template <class T> T* TakeSlot(Pool<T>& pool) {
    std::uint32_t slot = pool.firstFree;
    if (slot == pool.used) pool.firstFree = ++pool.used;
    else pool.firstFree = pool.block[slot].id;
    T* record = &pool.block[slot];
    std::memset(record, 0, offsetof(T, id));
    record->id = pool.nextId << 16 | slot;
    if (++pool.nextId == 0x10000) pool.nextId = 1;
    ++pool.live;
    return record;
}
void DropAttachment(std::uint32_t& id) {
    if (!id) return;
    Attachment* attachment = g_effects->attachments->Find(id);
    id = 0;
    if (attachment) Attachment_Free(attachment);
}
void BeforeFree(Mower&) {}
void BeforeFree(GridItem&) {}
void BeforeFree(Coin& coin) { DropAttachment(coin.attachment); }
void BeforeFree(Plant&) {}
void BeforeFree(Projectile& shot) { DropAttachment(shot.attached); }
void BeforeFree(Zombie& zombie) {
    DropAttachment(zombie.attached);
    Zombie_Release(&zombie);
}
template <class T> void FreeSlot(Pool<T>& pool, T& record) {
    BeforeFree(record);
    const std::uint32_t slot = record.id & 0xFFFF;
    record.id = pool.firstFree;
    pool.firstFree = slot;
    --pool.live;
}
// The slots of all records that have left.
template <class T> void FreeGone(Pool<T>& pool) {
    for (T* record = pool.block; record < pool.block + pool.used; ++record) if (record->id >> 16 && record->gone) FreeSlot(pool, *record);
}
// Every slot in use joins the list of free ones, then the pool counts as untouched.
template <class T> void ClearPool(Pool<T>& pool) {
    for (T* record = pool.block; record < pool.block + pool.used; ++record) {
        if (record->id >> 16) FreeSlot(pool, *record);
    }
    pool.firstFree = pool.used = 0;
}
template <class T> void FreePool(Pool<T>& pool) {
    if (!pool.block) return;
    ClearPool(pool);
    Library_DeleteArray(pool.block);
    pool.block = nullptr;
    pool.used = pool.capacity = pool.firstFree = pool.live = 0;
    pool.name = nullptr;
}
}  // namespace

Zombie* ZombiePool_Allocate(Pool<Zombie>* pool) { return Zombie_Construct(TakeSlot(*pool)); }
REPLACE(0x4219D0, 0, ZombiePool_Allocate, esi)
void ZombiePool_Clear(Pool<Zombie>* pool) { ClearPool(*pool); }
REPLACE_VOID(0x422110, 0, ZombiePool_Clear, edi)
void ZombiePool_Free(Pool<Zombie>* pool) { FreePool(*pool); }
REPLACE_VOID(0x4219A0, 0, ZombiePool_Free, eax)

// A look into two pools: a record by its id, and one after the other.
Plant* Pool_GetPlant(Pool<Plant>* pool, std::uint32_t id) { return pool->Find(id); }
REPLACE(0x421B00, 0, Pool_GetPlant, edx, ecx)
bool Pool_NextAnimation(Pool<Animation>* pool, Animation** at) {
    Animation* next = *at ? *at + 1 : pool->block;
    while (next < pool->block + pool->used && !(next->id >> 16)) ++next;
    const bool found = next < pool->block + pool->used;
    *at = found ? next : reinterpret_cast<Animation*>(~std::uintptr_t{});
    return found;
}
REPLACE(0x421E40, 0, Pool_NextAnimation, edx, esi)

Mower* LawnMowerPool_Allocate(Pool<Mower>* pool) { return TakeSlot(*pool); }
REPLACE(0x421D20, 0, LawnMowerPool_Allocate, esi)
void LawnMowerPool_Clear(Pool<Mower>* pool) { ClearPool(*pool); }
REPLACE_VOID(0x4223A0, 0, LawnMowerPool_Clear, eax)
void LawnMowerPool_Free(Pool<Mower>* pool) { FreePool(*pool); }
REPLACE_VOID(0x421CF0, 0, LawnMowerPool_Free, esi)

Attachment* Pool_AddAttachment(Pool<Attachment>* pool) { return Attachment_Construct(TakeSlot(*pool)); }
REPLACE(0x407170, 0, Pool_AddAttachment, esi)

GridItem* GridItemPool_Allocate(Pool<GridItem>* pool) { return GridItem_Construct(TakeSlot(*pool)); }
REPLACE(0x421DC0, 0, GridItemPool_Allocate, esi)
void Pool_422410(Pool<GridItem>* pool) { ClearPool(*pool); }
REPLACE_VOID(0x422410, 0, Pool_422410, eax)
void GridItemPool_Free(Pool<GridItem>* pool) { FreePool(*pool); }
REPLACE_VOID(0x421D90, 0, GridItemPool_Free, esi)

Coin* CoinPool_Allocate(Pool<Coin>* pool) {
    Coin* coin = TakeSlot(*pool);
    coin->visible = true;
    coin->row = -1;
    coin->drawOrder = 400000;
    coin->app = g_newRecordsApp;
    coin->board = coin->app->board;
    return coin;
}
REPLACE(0x421C40, 0, CoinPool_Allocate, edi)
void CoinPool_Clear(Pool<Coin>* pool) { ClearPool(*pool); }
REPLACE_VOID(0x4222F0, 0, CoinPool_Clear, edi)
void CoinPool_Free(Pool<Coin>* pool) { FreePool(*pool); }
REPLACE_VOID(0x421C10, 0, CoinPool_Free, eax)

void Board_FreeFinished(Board* board) {
    FreeGone(board->plants);
    FreeGone(board->zombies);
    FreeGone(board->projectiles);
    FreeGone(board->coins);
    FreeGone(board->mowers);
    FreeGone(board->gridItems);
}
REPLACE_VOID(0x41F690, 0, Board_FreeFinished, esi)

void Coin_Remove(Coin* coin) {
    coin->gone = true;
    DropAttachment(coin->attachment);
}
REPLACE_VOID(0x436B20, 0, Coin_Remove, esi)
}  // namespace pvzre
