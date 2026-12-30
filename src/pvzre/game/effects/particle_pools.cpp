// The room for particle systems, their emitters and particles: made at the start, records taken and given back (re/particles.md, re/data_details.md).
#include <cstring>

#include "game/effects/particle_shared.h"

namespace pvzre {
Animation* Reanim_SetDefaults(Animation* animation);

namespace effects {
ORIGINAL(0x68EAD7, void*, NewArray, (int size), STACK(0))
Particle* Pool_GetParticle(std::uint32_t id, Pool<Particle>* pool);
BlockPool* BlockPool_OfSize(int size);

namespace {
constexpr std::uint32_t kMostOfEach = 1024, kIdNumbers = 0x10000;

// The place that was given back last, or one more at the end. Only what stands before the id is emptied.
template <class T> T* TakeRecord(Pool<T>* pool) {
    const std::uint32_t slot = pool->firstFree;
    if (slot == pool->used) pool->firstFree = ++pool->used;
    else pool->firstFree = pool->block[slot].id;
    T* const record = &pool->block[slot];
    std::memset(record, 0, offsetof(T, id));
    record->id = pool->nextId << 16 | slot;
    if (++pool->nextId == kIdNumbers) pool->nextId = 1;  // 0 is no id
    ++pool->live;
    return record;
}
template <class T> void MakePool(Pool<T>& pool, std::uint32_t firstId, const char* name) {
    pool.block = static_cast<T*>(NewArray(kMostOfEach * sizeof(T)));
    pool.capacity = kMostOfEach;
    pool.nextId = firstId;
    pool.name = name;
}
void MakeStore(BlockPool& store) {
    store = {nullptr, nullptr, static_cast<int>(kMostOfEach), 0, sizeof(EffectLink)};
    Pool_Grow(&store);
}
void DissolveStore(BlockPool& store) {
    for (void* block = store.blocks; block;) {
        void* const next = *static_cast<void**>(block);
        Crt_Free(block);
        block = next;
    }
    store.blocks = store.free = nullptr;
    store.used = 0;
}
// Ends everything that is alive; the next record is again the first.
template <class T, class F> void EmptyPool(Pool<T>* pool, const F& end) {
    for (T* record = nullptr; (record = NextLive(pool, record)) != nullptr;) {
        end(*record);
        GiveBack(pool, record);
    }
    pool->firstFree = pool->used = 0;
}
// A piece from the list's store, which is made when the first list needs it.
EffectLink* NewLink(EffectList& list, std::uint32_t id) {
    if (!list.store) list.store = BlockPool_OfSize(sizeof(EffectLink));
    BlockPool& store = *list.store;
    ++store.used;
    if (!store.free) Pool_Grow(&store);
    EffectLink* const link = static_cast<EffectLink*>(store.free);
    store.free = *static_cast<void**>(store.free);
    *link = {};
    link->id = id;
    ++list.count;
    return link;
}
const char* PoolName(std::uint32_t address) { return reinterpret_cast<const char*>(address); }
}  // namespace

void List_AddFirst(EffectList* list, const std::uint32_t* id) {
    EffectLink* const link = NewLink(*list, *id);
    link->next = list->first;
    (list->first ? list->first->before : list->last) = link;
    list->first = link;
}
REPLACE_VOID(0x527240, 4, List_AddFirst, ebx, s0)

void List_AddLast(EffectList* list, const std::uint32_t* id) {
    EffectLink* const link = NewLink(*list, *id);
    link->before = list->last;
    (list->last ? list->last->next : list->first) = link;
    list->last = link;
}
REPLACE_VOID(0x5272C0, 4, List_AddLast, ebx, s0)

Animation* Effects_AddReanim(Pool<Animation>* pool) {
    Animation* const animation = TakeRecord(pool);
    Reanim_SetDefaults(animation);
    return animation;
}
REPLACE(0x47C750, 0, Effects_AddReanim, edi)

Particles* Pool_AddSystem(ParticlePools* pools) { return TakeRecord(&pools->systems); }
REPLACE(0x527340, 0, Pool_AddSystem, edx)

Emitter* Pool_AddEmitter(Pool<Emitter>* pool) {
    Emitter* const emitter = TakeRecord(pool);
    emitter->colour[3] = 255;
    return emitter;
}
REPLACE(0x5273D0, 0, Pool_AddEmitter, edi)

Particle* Pool_AddParticle(Pool<Particle>* pool) { return TakeRecord(pool); }
REPLACE(0x527460, 0, Pool_AddParticle, esi)

Particle* Pool_GetParticle(std::uint32_t id, Pool<Particle>* pool) { return pool->Find(id); }
REPLACE(0x5274E0, 0, Pool_GetParticle, ecx, edx)

void ParticleSystems_Empty(Pool<Particles>* systems) {
    EmptyPool(systems, [](Particles& system) {
        effects::ParticleSystem_End(&system);
        ClearList(system.emitters);
    });
}
REPLACE_VOID(0x44AFB0, 0, ParticleSystems_Empty, edi)
void Emitters_Empty(Pool<Emitter>* emitters) { EmptyPool(emitters, [](Emitter& e) { ClearList(e.particles); }); }
REPLACE_VOID(0x44B040, 0, Emitters_Empty, edi)
void Particles_Empty(Pool<Particle>* particles) { EmptyPool(particles, [](Particle&) {}); }
REPLACE_VOID(0x44B0F0, 0, Particles_Empty, eax)

// The pools themselves are empty records before.
void ParticlePools_Construct(ParticlePools* pools) {
    MakePool(pools->systems, 0xD172, PoolName(0x6F9F8C));
    MakePool(pools->emitters, 0xDD69, PoolName(0x6F9FA0));
    MakePool(pools->particles, 0xD172, PoolName(0x6F9FAC));
    MakeStore(pools->particleLinks);
    MakeStore(pools->emitterLinks);
}
REPLACE_VOID(0x527070, 0, ParticlePools_Construct, edi)

void Particles_FreeAllSystems(ParticlePools* pools) {
    DissolvePool(&pools->systems, ParticleSystems_Empty);
    DissolvePool(&pools->emitters, Emitters_Empty);
    DissolvePool(&pools->particles, Particles_Empty);
    DissolveStore(pools->particleLinks);
    DissolveStore(pools->emitterLinks);
}
REPLACE_VOID(0x527110, 0, Particles_FreeAllSystems, esi)

void Particles_FreePools(ParticlePools* pools) {
    Particles_FreeAllSystems(pools);
    DissolvePool(&pools->particles, Particles_Empty);  // nothing is left to do for these three
    DissolvePool(&pools->emitters, Emitters_Empty);
    DissolvePool(&pools->systems, ParticleSystems_Empty);
}
REPLACE_VOID(0x526FE0, 0, Particles_FreePools, eax)

namespace {
constexpr int kPiecesPerBlock = 16;
inline int& g_storeCount = *reinterpret_cast<int*>(0x731C8C);
inline BlockPool* const g_stores = reinterpret_cast<BlockPool*>(0x72F900);
}  // namespace

// The program's own stores of small pieces, one for each size.
BlockPool* BlockPool_OfSize(int size) {
    for (int i = 0; i < g_storeCount; ++i) if (g_stores[i].size == size) return &g_stores[i];
    BlockPool* const store = &g_stores[g_storeCount++];
    *store = {nullptr, nullptr, kPiecesPerBlock, 0, size};
    Pool_Grow(store);
    return store;
}
REPLACE(0x521950, 0, BlockPool_OfSize, edi)

void Pools_FreeAll() {
    for (int i = 0; i < g_storeCount; ++i) DissolveStore(g_stores[i]);
    g_storeCount = 0;
}
REPLACE_VOID(0x5219E0, 0, Pools_FreeAll, eax)
}  // namespace effects
}  // namespace pvzre
