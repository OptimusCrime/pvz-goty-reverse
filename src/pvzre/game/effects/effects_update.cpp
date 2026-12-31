// All effects of the level: particle systems, trails, animations and what hangs on something (re/board.md, re/data_details.md).
#include "framework/library.h"
#include "game/effects/animation_shared.h"

namespace pvzre {
struct TrailKind { char head[0xC]; int flags; };
struct TrailLife { union { char all[0xEC];  // what Trail does not say about its time
    AT(0xAC, int, age);
    AT(0xB0, int, duration);
    AT(0xB4, const TrailKind*, kind);
}; };
void Attachment_Free(Attachment* attachment);
void Attachments_FreeAll(Pool<Attachment>* pool);
void Reanims_FreeAll(Pool<Animation>* pool);
void Pool_422410(Pool<GridItem>* pool);  // the same for every kind: only forgets what is there
ORIGINAL(0x44AFB0, void, ParticleSystems_Empty, (Pool<Particles>* systems), REG(edi, 0))
ORIGINAL(0x44B040, void, Emitters_Empty, (Pool<Emitter>* emitters), REG(edi, 0))
ORIGINAL(0x44B0F0, void, Particles_Empty, (Pool<Particle>* particles), REG(eax, 0))

namespace {
constexpr int kStartsAgain = 1;
void FreeBlocks(BlockPool& pool) {
    for (void* block = pool.blocks; block;) {
        void* const next = *static_cast<void**>(block);
        Library_DeleteArray(block);
        block = next;
    }
    pool.blocks = pool.free = nullptr;
    pool.used = 0;
}
void ReturnPiece(BlockPool* pool, void* piece) {
    *static_cast<void**>(piece) = pool->free;
    pool->free = piece;
    --pool->used;
}
template <class T, class F> void FreeGone(Pool<T>* pool, const F& end) {
    for (T* record = nullptr; (record = NextLive(pool, record)) != nullptr;) {
        if (!record->gone) continue;
        end(*record);
        GiveBack(pool, record);
    }
}
}  // namespace

void Effects_FreeAll(Effects* effects) {
    ParticleSystems_Empty(&effects->particles->systems);
    Emitters_Empty(&effects->particles->emitters);
    Particles_Empty(&effects->particles->particles);
    FreeBlocks(effects->particles->particleLinks);
    FreeBlocks(effects->particles->emitterLinks);
    Pool_422410(static_cast<Pool<GridItem>*>(effects->trails));
    Reanims_FreeAll(effects->animations);
    Attachments_FreeAll(effects->attachments);
}
REPLACE_VOID(0x449CA0, 4, Effects_FreeAll, s0)

void Effects_FreeFinished(Effects* effects) {
    FreeGone(&effects->particles->systems, [](Particles& system) {
        ParticleSystem_End(&system);
        for (EffectLink* link = system.emitters.first; link;) {
            EffectLink* const next = link->next;
            ReturnPiece(system.emitters.store, link);
            link = next;
        }
        system.emitters.count = 0;
        system.emitters.first = system.emitters.last = nullptr;
    });
    FreeGone(effects->animations, [](Animation& animation) {
        Reanim_Free(&animation);
        if (!animation.tracks) return;
        ReturnPiece(Pool_521950(animation.data->trackCount * static_cast<int>(sizeof(AnimationTrack))), animation.tracks);
        animation.tracks = nullptr;
    });
    FreeGone(static_cast<Pool<Trail>*>(effects->trails), [](Trail&) {});
    FreeGone(effects->attachments, [](Attachment& attachment) { Attachment_Free(&attachment); });
}
REPLACE_VOID(0x449D40, 4, Effects_FreeFinished, s0)

// One update. What hangs on something is left to its owner.
void Effects_Update(Effects* effects) {
    for (Particles* p = nullptr; (p = NextLive(&effects->particles->systems, p)) != nullptr;) if (!p->hanging) Particles_UpdateSystem(p);
    for (Animation* a = nullptr; (a = NextLive(effects->animations, a)) != nullptr;) if (!a->hanging) Reanim_Update(a);
    for (Trail* t = nullptr; (t = NextLive(static_cast<Pool<Trail>*>(effects->trails), t)) != nullptr;) {
        if (t->hanging) continue;
        TrailLife& life = *reinterpret_cast<TrailLife*>(t);
        if (++life.age < life.duration) continue;
        if (life.kind->flags & kStartsAgain) life.age = 0;
        else t->gone = true;
    }
}
REPLACE_VOID(0x449F40, 0, Effects_Update, edi)
}  // namespace pvzre
