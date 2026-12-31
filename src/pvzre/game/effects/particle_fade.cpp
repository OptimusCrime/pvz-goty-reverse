// Particles and emitters that go over into others: the new one takes the old one's place little by little (re/particles.md, "Going over to another emitter").
#include "framework/library.h"
#include "game/originals.h"
#include "game/effects/particle_shared.h"

namespace pvzre {
namespace effects {
namespace {
bool HasFreeEmitter(const ParticlePools& pools) { return pools.emitters.live != pools.emitters.capacity; }
Emitter* AddEmitter(Particles* system, float x, float y, const EmitterKind* kind) {
    Emitter* e = Pool_AddEmitter(&system->pools->emitters);
    Emitter_Start(e, x, y, system, kind);
    List_AddLast(&system->emitters, &e->id);
    return e;
}
int FadeTimeOf(const Emitter& to, float time) { return AtLeast(WholeValueOf(KindOf(to).fadeTime, time, RandomFloatBelow(1.0f)), 1); }
}  // namespace

// By name, in any case of letters.
const EmitterKind* Particle_FindEmitter(Particles* system, const char* name) {
    const SystemKind& data = *static_cast<const SystemKind*>(system->data);
    for (int i = 0; i < data.count; ++i) if (Library_CompareNoCase(data.emitters[i].name, name) == 0) return &data.emitters[i];
    return nullptr;
}
REPLACE(0x526DF0, 8, Particle_FindEmitter, s0, s1)

// Makes a partner in the other emitter; the old one waits until it is done.
bool Particle_CrossFade(Particle* particle, Emitter* from, Emitter* to) {
    if (particle->fadeTime > 0 || !IsGiven(KindOf(*to).fadeTime)) return false;
    Particle* partner = Emitter_SpawnParticle(to, 0, 1);
    if (!partner) return false;
    particle->fadeTime = from->fadeLeft > 0 ? from->fadeLeft : FadeTimeOf(*to, from->time);
    if (!IsGiven(KindOf(*to).particleDuration)) partner->duration = particle->fadeTime;
    partner->fadesFrom = particle->id;
    return true;
}
REPLACE(0x525B60, 0, Particle_CrossFade, edi, ebx, esi)

// At its end a particle can go over to an emitter that is started for it alone.
bool Particle_FadeToNamed(Emitter* emitter, Particle* particle, const char* name) {
    const EmitterKind* kind = Particle_FindEmitter(emitter->system, name);
    if (!kind || !HasFreeEmitter(*emitter->system->pools)) return false;
    Emitter* to = AddEmitter(emitter->system, emitter->x, emitter->y, kind);
    return Particle_CrossFade(particle, emitter, to);
}
REPLACE(0x5255F0, 8, Particle_FadeToNamed, s0, s1, eax)

void Emitter_CrossFade(Emitter* from, Emitter* to) {
    if (from->fadeLeft > 0 || !IsGiven(KindOf(*to).fadeTime)) return;
    from->fadeLeft = FadeTimeOf(*to, from->time);
    from->fadesTo = to->id;
    if (!IsGiven(KindOf(*to).duration)) to->duration = from->fadeLeft;
    EachParticle(from, [&](Particle& p) { Particle_CrossFade(&p, from, to); });
}
REPLACE_VOID(0x526E40, 0, Emitter_CrossFade, ecx, eax)

// All emitters of a system go over to the one of that name, each to its own copy. Without room for them the system ends at once.
void Particles_CrossFadeSystem(Particles* system, const char* name) {
    const EmitterKind* kind = Particle_FindEmitter(system, name);
    if (!kind || !IsGiven(kind->fadeTime)) return;
    const Pool<Emitter>& pool = system->pools->emitters;
    if (pool.live + system->emitters.count > pool.capacity) {
        effects::ParticleSystem_End(system);
        return;
    }
    EachEmitter(system, [&](Emitter& e) {
        if (e.kind == kind) return;
        Emitter_CrossFade(&e, AddEmitter(system, e.x, e.y, kind));
    });
}
REPLACE_VOID(0x526F00, 4, Particles_CrossFadeSystem, s0, eax)
}  // namespace effects
}  // namespace pvzre
