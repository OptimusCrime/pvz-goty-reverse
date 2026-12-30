// The effects of the program: particles, trails, animations and what hangs on something, each with its room (re/data_details.md).
#include "game/effects/animation_shared.h"

namespace pvzre {
void Attachments_FreeAll(Pool<Attachment>* pool);
void Attachments_FreePool(Pool<Attachment>* pool);
void Reanims_FreeAll(Pool<Animation>* pool);
void Reanims_FreePool(Pool<Animation>* pool);
void Pool_422410(Pool<GridItem>* pool);  // the same for every kind: only forgets what is there

namespace effects {
void ParticlePools_Construct(ParticlePools* pools);
void Particles_FreeAllSystems(ParticlePools* pools);
void Particles_FreePools(ParticlePools* pools);
ORIGINAL(0x68EAD7, void*, NewArray, (int size), STACK(0))
ORIGINAL(0x69FD92, void*, NewRecord, (int size), STACK(0))

namespace {
constexpr int kMostOfEach = 1024;

template <class T> Pool<T>* NewPool() {
    Pool<T>* const pool = static_cast<Pool<T>*>(NewRecord(sizeof(Pool<T>)));
    *pool = {};
    pool->nextId = 1;
    return pool;
}
template <class T> void GiveRoom(Pool<T>* pool, std::uint32_t firstId, std::uint32_t name) {
    pool->block = static_cast<T*>(NewArray(kMostOfEach * sizeof(T)));
    pool->capacity = kMostOfEach;
    pool->nextId = firstId;
    pool->name = reinterpret_cast<const char*>(name);
}
void ForgetTrails(Pool<Trail>* pool) { Pool_422410(reinterpret_cast<Pool<GridItem>*>(pool)); }
}  // namespace

void TrailPool_Delete(Pool<Trail>* pool) {
    DissolvePool(pool, ForgetTrails);
    Crt_Delete(pool);
}
REPLACE_VOID(0x449C60, 0, TrailPool_Delete, esi)

void Effects_Construct(Effects* effects) {
    g_effects = effects;
    ParticlePools* const particles = static_cast<ParticlePools*>(NewRecord(sizeof(ParticlePools)));
    particles->systems = {};
    particles->emitters = {};
    particles->particles = {};
    particles->systems.nextId = particles->emitters.nextId = particles->particles.nextId = 1;
    effects->particles = particles;
    Pool<Trail>* const trails = NewPool<Trail>();
    effects->trails = trails;
    effects->animations = NewPool<Animation>();
    effects->attachments = NewPool<Attachment>();
    ParticlePools_Construct(particles);
    GiveRoom(trails, 0xD261, 0x6FA0C4);
    GiveRoom(effects->animations, 0xD561, 0x6F2F8C);
    GiveRoom(effects->attachments, 0xD474, 0x6EB634);
}
REPLACE_VOID(0x4499F0, 0, Effects_Construct, eax)

// Each kind is dissolved and then deleted, if it was ever made.
void Effects_Destruct(Effects* effects) {
    if (effects->particles) {
        Particles_FreeAllSystems(effects->particles);
        Particles_FreePools(effects->particles);
        Crt_Delete(effects->particles);
        effects->particles = nullptr;
    }
    if (Pool<Trail>* const trails = static_cast<Pool<Trail>*>(effects->trails)) {
        TrailPool_Delete(trails);
        effects->trails = nullptr;
    }
    if (effects->animations) {
        Reanims_FreePool(effects->animations);
        Crt_Delete(effects->animations);
        effects->animations = nullptr;
    }
    if (effects->attachments) {
        Attachments_FreePool(effects->attachments);
        Crt_Delete(effects->attachments);
        effects->attachments = nullptr;
    }
    g_effects = nullptr;
}
REPLACE_VOID(0x449B50, 4, Effects_Destruct, s0)
}  // namespace effects
}  // namespace pvzre
