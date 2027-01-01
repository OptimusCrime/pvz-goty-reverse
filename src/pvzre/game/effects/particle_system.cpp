// A particle system: made of its kind, updated, moved, coloured and ended with all its emitters (re/particles.md).
#include "framework/library.h"
#include "game/definitions/known_definitions.h"
#include "game/effects/particle_shared.h"

namespace pvzre {
namespace effects {
namespace {
// Above this many of anything an emitter of small importance ends its whole system.
constexpr std::uint32_t kCrowded = 900;
bool IsCrowded(const ParticlePools& pools) { return pools.systems.live > kCrowded || pools.emitters.live > kCrowded || pools.particles.live > kCrowded; }
}  // namespace

void ParticleSystem_Construct(Particles* system, float x, float y, SystemKind* data, int drawOrder, int kind) {
    system->drawOrder = drawOrder;
    system->emitters.store = &system->pools->emitterLinks;
    system->data = data;
    system->kind = kind;
    for (int i = 0; i < data->count; ++i) {
        const EmitterKind& one = data->emitters[i];
        if (IsGiven(one.fadeTime)) continue;  // waits until something goes over to it
        if (one.flags & kEndsWhenCrowded && IsCrowded(*system->pools)) {
            effects::ParticleSystem_End(system);
            return;
        }
        Emitter* e = Pool_AddEmitter(&system->pools->emitters);
        Emitter_Start(e, x, y, system, &one);
        List_AddLast(&system->emitters, &e->id);
    }
}
REPLACE_VOID(0x524610, 16, ParticleSystem_Construct, s0, s1, s2, s3, ecx, edx)

// Nothing when the system or its emitters would not fit in.
Particles* Effects_AddParticles(ParticlePools* pools, float x, float y, int drawOrder, int kind) {
    SystemKind* data = g_particles.kinds + kind;
    if (pools->systems.live == pools->systems.capacity || data->count + pools->emitters.live > pools->emitters.capacity) return nullptr;
    Particles* system = Pool_AddSystem(pools);
    system->pools = pools;
    ParticleSystem_Construct(system, x, y, data, drawOrder, kind);
    return system;
}
REPLACE(0x5271E0, 16, Effects_AddParticles, esi, s0, s1, s2, s3)

void ParticleSystem_End(Particles* system) {
    EachEmitter(system, [&](Emitter& e) {
        Emitter_FreeParticles(&e);
        ClearList(e.particles);
        GiveBack(&system->pools->emitters, &e);
    });
    ClearList(system->emitters);
    system->gone = true;
}
REPLACE_VOID(0x524840, 4, ParticleSystem_End, s0)

// It is over when no emitter is at work any more; one that something goes over to counts as long as it has particles.
void Particles_UpdateSystem(Particles* system) {
    if (system->hidden) return;
    bool works = false;
    EachEmitter(system, [&](Emitter& e) {
        Emitter_Update(&e);
        works |= IsGiven(KindOf(e).fadeTime) ? e.particles.count > 0 : !e.gone;
    });
    if (!works) system->gone = true;
}
REPLACE_VOID(0x525AF0, 4, Particles_UpdateSystem, s0)

void ParticleSystem_SetPosition(Particles* system, float x, float y) { EachEmitter(system, [&](Emitter& e) { Emitter_SetPosition(&e, x, y); }); }
REPLACE_VOID(0x526BC0, 8, ParticleSystem_SetPosition, edi, s0, s1)

// All its emitters, or those of one name.
void ParticleSystem_SetColour(Particles* system, const int* colour, const char* maybe) {
    EachEmitter(system, [&](Emitter& e) {
        if (maybe && Library_CompareNoCase(KindOf(e).name, maybe) != 0) return;
        for (int i = 0; i < 4; ++i) e.colour[i] = colour[i];
    });
}
REPLACE_VOID(0x526CE0, 8, ParticleSystem_SetColour, s0, s1, ebx)

void Particles_SetExtraDraw(Particles* system, bool on) { EachEmitter(system, [&](Emitter& e) { e.extraLight = on; }); }
REPLACE_VOID(0x526D50, 0, Particles_SetExtraDraw, esi, edx)
void Particles_SetImage(Particles* system, void* picture) { EachEmitter(system, [&](Emitter& e) { e.picture = picture; }); }
REPLACE_VOID(0x526D80, 0, Particles_SetImage, edx, esi)
void Particles_ScaleAll(Particles* system, float scale) { EachEmitter(system, [&](Emitter& e) { e.scale = scale; }); }
REPLACE_VOID(0x526DB0, 4, Particles_ScaleAll, edx, s0)
}  // namespace effects
}  // namespace pvzre
