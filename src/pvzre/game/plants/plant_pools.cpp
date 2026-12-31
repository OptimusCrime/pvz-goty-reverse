// The pools of plants and shots: taking a slot, freeing all (re/board.md).
#include <cstddef>
#include <cstring>

#include "framework/library.h"
#include "game/plants/plant_originals.h"

namespace pvzre {
Plant* Plant_ConstructEmpty(Plant* plant);

namespace {
// As for the other pools (board_pools.cpp): the first free slot or a new one; the id is the slot and a running number that is never 0.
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
void BeforeFree(Plant&) {}
void BeforeFree(Projectile& shot) {
    if (!shot.attached) return;
    Attachment* attachment = g_effects->attachments->Find(shot.attached);
    shot.attached = 0;
    if (attachment) Attachment_Free(attachment);
}
template <class T> void ClearPool(Pool<T>& pool) {
    for (T* record = pool.block; record < pool.block + pool.used; ++record) {
        if (!(record->id >> 16)) continue;
        BeforeFree(*record);
        const std::uint32_t slot = record->id & 0xFFFF;
        record->id = pool.firstFree;
        pool.firstFree = slot;
        --pool.live;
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

Plant* PlantPool_Allocate(Pool<Plant>* pool) { return Plant_ConstructEmpty(TakeSlot(*pool)); }
REPLACE(0x421A80, 0, PlantPool_Allocate, esi)
void PlantPool_Clear(Pool<Plant>* pool) { ClearPool(*pool); }
REPLACE_VOID(0x4221D0, 0, PlantPool_Clear, eax)
void PlantPool_Free(Pool<Plant>* pool) { FreePool(*pool); }
REPLACE_VOID(0x421A50, 0, PlantPool_Free, esi)

Projectile* ProjectilePool_Allocate(Pool<Projectile>* pool) {
    Projectile* shot = TakeSlot(*pool);
    shot->visible = true;
    shot->row = -1;
    shot->drawOrder = 400000;
    shot->app = g_newRecordsApp;
    shot->board = shot->app->board;
    return shot;
}
REPLACE(0x421B60, 0, ProjectilePool_Allocate, edi)
void ProjectilePool_Clear(Pool<Projectile>* pool) { ClearPool(*pool); }
REPLACE_VOID(0x422240, 0, ProjectilePool_Clear, edi)
void ProjectilePool_Free(Pool<Projectile>* pool) { FreePool(*pool); }
REPLACE_VOID(0x421B30, 0, ProjectilePool_Free, eax)
}  // namespace pvzre
