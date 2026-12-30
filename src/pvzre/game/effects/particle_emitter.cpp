// An emitter: its start, its updates, what it launches, and how it moves (re/effects.md, "Emitter, each update").
#include <cmath>

#include "game/originals.h"
#include "game/effects/particle_shared.h"

namespace pvzre {
namespace effects {
void Emitter_Start(Emitter* emitter, float x, float y, Particles* system, const EmitterKind* kind) {
    Emitter& e = *emitter;
    e.spawnRest = 0;
    e.launched = 0;
    e.time = e.timeBefore = -1;
    e.age = -1;
    e.gone = false;
    for (int i = 0; i < 4; ++i) e.colour[i] = (&g_white.red)[i];
    e.x = x;
    e.y = y;
    e.fixedFrame = -1;
    e.system = system;
    e.scale = 1;
    e.extraLight = false;
    e.picture = nullptr;
    e.kind = kind;
    e.particles.store = &system->pools->particleLinks;
    // without a time of its own it works as long as a particle can live
    const bool timed = IsGiven(kind->duration);
    const float chance = timed ? RandomFloatBelow(1.0f) : 1.0f;
    e.duration = AtLeast(WholeValueOf(timed ? kind->duration : kind->particleDuration, 0, chance), 1);
    for (int i = 0; i < kind->systemFieldCount; ++i) {
        e.fieldChance[i][0] = RandomFloatBelow(1.0f);
        e.fieldChance[i][1] = RandomFloatBelow(1.0f);
    }
    for (float& c : e.chances) c = RandomFloatBelow(1.0f);
    Emitter_Update(emitter);
}
REPLACE_VOID(0x5246F0, 16, Emitter_Start, ecx, s0, s1, s2, s3)

// Launches what is due. While it goes over to another emitter, that one says how many, and each new particle goes over at once.
void Emitter_SpawnDue(Emitter* emitter) {
    Emitter& e = *emitter;
    Emitter* to = PoolsOf(e).emitters.Find(e.fadesTo);
    const Emitter& by = to ? *to : e;
    const EmitterKind& kind = KindOf(by);
    const float due = static_cast<float>(ValueOf(kind.rate, by.time, by.rateChance) * kPerUpdate + e.spawnRest);
    int count = Whole(due);
    e.spawnRest = static_cast<float>(static_cast<double>(due) - count);
    const int alive = e.particles.count, least = WholeValueOf(kind.leastAlive, by.time, by.leastAliveChance);
    if (least >= 0 && count < least - alive) count = least - alive;
    const int most = WholeValueOf(kind.mostAlive, by.time, by.mostAliveChance);
    if (most >= 0 && count > most - alive) count = most - alive;
    if (IsGiven(kind.mostLaunched)) {
        const int left = WholeValueOf(kind.mostLaunched, by.time, by.mostLaunchedChance) - e.launched;
        if (count > left) count = left;
    }
    for (int i = 0; i < count; ++i) {
        Particle* p = Emitter_SpawnParticle(emitter, i, count);
        if (to) Particle_CrossFade(p, emitter, to);
    }
}
REPLACE_VOID(0x5258E0, 0, Emitter_SpawnDue, eax)

void Emitter_Update(Emitter* emitter) {
    Emitter& e = *emitter;
    if (e.gone) return;
    const EmitterKind& kind = KindOf(e);
    const int duration = e.duration;
    bool over = false;
    if (++e.age >= duration) {
        if (kind.flags & kEmitterLoops) e.age = 0;
        else { e.age = duration - 1; over = true; }
    }
    if (e.fadeLeft > 0 && --e.fadeLeft == 0) over = true;
    if (e.fadesTo != 0) {
        const Emitter* to = PoolsOf(e).emitters.Find(e.fadesTo);
        if (!to || to->gone) over = true;
    }
    e.time = static_cast<float>(static_cast<double>(e.age) / (duration - 1));
    for (int i = 0; i < kind.systemFieldCount; ++i) Emitter_ApplyField(&kind.systemFields[i], emitter, i, e.time);
    EachParticle(emitter, [&](Particle& p) { if (!Particle_Update(&p, emitter)) Particle_Remove(&p, emitter); });
    Emitter_SpawnDue(emitter);
    if (over) {
        Emitter_DropParticles(emitter);
        if (e.particles.count == 0) { e.gone = true; return; }
    }
    e.timeBefore = e.time;
}
REPLACE_VOID(0x525CD0, 0, Emitter_Update, eax)

// At its end all go but those whose place another one is taking.
void Emitter_DropParticles(Emitter* emitter) {
    EachParticle(emitter, [&](Particle& p) { if (p.fadeTime <= 0) Particle_Remove(&p, emitter); });
}
REPLACE_VOID(0x525A40, 0, Emitter_DropParticles, edi)

void Emitter_FreeParticles(Emitter* emitter) {
    EffectList& list = emitter->particles;
    Pool<Particle>& pool = PoolsOf(*emitter).particles;
    while (list.count != 0) {
        EffectLink* link = list.first;
        list.first = link->next;
        if (list.first) list.first->before = nullptr;
        else list.last = nullptr;
        --list.count;
        Particle& p = pool.block[link->id & 0xFFFF];
        GiveBackLink(list.store, link);
        GiveBack(&pool, &p);
    }
}
REPLACE_VOID(0x525A80, 0, Emitter_FreeParticles, edx)

// Moves it, with its particles unless they shall stay behind.
void Emitter_SetPosition(Emitter* emitter, float x, float y) {
    constexpr float kNothing = 1e-6f;
    const float moveX = static_cast<float>(static_cast<double>(x) - emitter->x), moveY = static_cast<float>(static_cast<double>(y) - emitter->y);
    if (std::fabs(moveX) < kNothing && std::fabs(moveY) < kNothing) return;
    emitter->x = x;
    emitter->y = y;
    if (KindOf(*emitter).flags & kParticlesStay) return;
    EachParticle(emitter, [&](Particle& p) {
        p.x = static_cast<float>(static_cast<double>(p.x) + moveX);
        p.y = static_cast<float>(static_cast<double>(p.y) + moveY);
    });
}
REPLACE_VOID(0x526C00, 8, Emitter_SetPosition, edx, s0, s1)
}  // namespace effects
}  // namespace pvzre
