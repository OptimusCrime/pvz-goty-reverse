#pragma once
// Particle systems: a system has emitters, an emitter has particles (re/effects.md, re/particles.md). Kinds are read from the game's files (re/definitions.csv).
//
// The functions of this area stand in the namespace effects: older files still call the original's addresses under the same names.
// When those ORIGINAL lines go, "using effects::..." takes their place.
#include "game/effects/animation_shared.h"

namespace pvzre {
struct FieldRow { int kind; FloatTrack x, y; };  // something that acts on particles or on their emitter
static_assert(sizeof(FieldRow) == 0x14);
struct EmitterKind { union { char all[0x164];
    void* picture;
    AT(0x4, int, column);          // of the first picture in the sheet
    AT(0x8, int, row);
    AT(0xC, int, frames);
    AT(0x10, int, animated);
    AT(0x14, int, flags);
    AT(0x18, int, shape);
    AT(0x1C, const char*, name);
    AT(0x20, const char*, goesOverTo);  // emitter that takes its particles at their end
    AT(0x24, FloatTrack, duration);
    AT(0x2C, FloatTrack, fadeTime);
    AT(0x34, FloatTrack, rate);
    AT(0x3C, FloatTrack, leastAlive);
    AT(0x44, FloatTrack, mostAlive);
    AT(0x4C, FloatTrack, mostLaunched);
    AT(0x54, FloatTrack, radius);
    AT(0x5C, FloatTrack, offsetX);
    AT(0x64, FloatTrack, offsetY);
    AT(0x6C, FloatTrack, boxX);
    AT(0x74, FloatTrack, boxY);
    AT(0x7C, FloatTrack, skewX);
    AT(0x84, FloatTrack, skewY);
    AT(0x8C, FloatTrack, path);
    AT(0x94, FloatTrack, particleDuration);
    AT(0x9C, FloatTrack, launchSpeed);
    AT(0xA4, FloatTrack, launchAngle);
    AT_LIST(0xAC, FloatTrack, systemColour, [4]);  // red, green, blue, alpha
    AT(0xCC, FloatTrack, systemBrightness);
    AT(0xD4, FieldRow*, fields);
    AT(0xD8, int, fieldCount);
    AT(0xDC, FieldRow*, systemFields);
    AT(0xE0, int, systemFieldCount);
    AT_LIST(0xE4, FloatTrack, particleColour, [4]);
    AT(0x104, FloatTrack, particleBrightness);
    AT(0x10C, FloatTrack, spinAngle);
    AT(0x114, FloatTrack, spinSpeed);
    AT(0x11C, FloatTrack, scale);
    AT(0x124, FloatTrack, stretch);
    AT(0x12C, FloatTrack, bounce);
    AT(0x134, FloatTrack, bounceSpin);
    AT(0x13C, FloatTrack, cutTop);
    AT(0x144, FloatTrack, cutBottom);
    AT(0x14C, FloatTrack, cutLeft);
    AT(0x154, FloatTrack, cutRight);
    AT(0x15C, FloatTrack, frameRate);
}; };
static_assert(sizeof(EmitterKind) == 0x164);
struct SystemKind { EmitterKind* emitters; int count; };
enum EmitterFlag { kTurnedAnyhow = 0x1, kTurnedAsLaunched = 0x2, kWholePixels = 0x4, kEmitterLoops = 0x8, kParticlesLoop = 0x10, kParticlesStay = 0x20, kAnyAge = 0x40,
                   kEndsWhenCrowded = 0x80, kAddsLight = 0x100, kFillsScreen = 0x200, kOnlyWithout3D = 0x400, kOnlyWith3D = 0x800 };
enum EmitterShape { kCircle = 0, kBox = 1, kBoxPath = 2, kCirclePath = 3, kCircleEven = 4 };
enum FieldKind { kFriction = 1, kAcceleration = 2, kAttractor = 3, kSpeedLimit = 4, kVelocity = 5, kPosition = 6, kSystemPosition = 7, kGround = 8, kShake = 9, kRound = 10, kAway = 11 };

struct Particle { union { char all[0xA0];
    struct { Emitter* emitter; int duration, age; float time, timeBefore; };  // time: part of its life, 0 to 1
    AT(0x14, float, frameShare);   // place in the round of pictures
    AT(0x18, float, speedX);
    AT(0x1C, float, speedY);
    AT(0x20, float, x);
    AT(0x24, float, y);
    AT(0x28, int, frame);
    AT(0x2C, float, angle);
    AT(0x30, float, spin);         // from the last bounce
    AT(0x34, std::uint32_t, fadesFrom);  // the particle whose place it takes
    AT(0x38, int, fadeTime);       // above 0: another one is taking its place
    // where between lowest and highest each value lies, drawn once
    AT_LIST(0x3C, float, chances, [16]);
    AT_LIST(0x3C, float, colourChance, [4]);
    AT(0x4C, float, brightnessChance);
    AT(0x50, float, spinSpeedChance);
    AT(0x54, float, spinAngleChance);
    AT(0x58, float, scaleChance);
    AT(0x5C, float, stretchChance);
    AT(0x60, float, bounceChance);
    AT(0x64, float, bounceSpinChance);
    AT(0x68, float, cutTopChance);
    AT(0x6C, float, cutBottomChance);
    AT(0x70, float, cutLeftChance);
    AT(0x74, float, cutRightChance);
    AT(0x78, float, frameRateChance);
    AT_LIST(0x7C, float, fieldChance, [4][2]);
    AT(0x9C, std::uint32_t, id);
}; };
static_assert(sizeof(Particle) == 0xA0 && sizeof(Emitter) == 0xB0 && sizeof(ParticlePools) == 0x7C);
// How one particle looks at this moment, and which of it its kind says itself.
struct ParticleLook { bool hasColour[4], hasScale, hasStretch, hasAngle, hasPlace; float colour[4], scale, stretch, angle, x, y; };
static_assert(sizeof(ParticleLook) == 0x2C);

namespace effects {
ORIGINAL(0x436E20, float, Math_Cos, (float angle), STACK(0))
ORIGINAL(0x422D30, float, Math_Sin, (float angle), STACK(0))
ORIGINAL(0x46E860, float, Vector_Length, (const Point* vector), REG(eax, 0))
ORIGINAL(0x476ED0, Point*, Vector_Normalise, (Point* result, const Point* vector), REG(edi, 0) REG(eax, 1))
ORIGINAL(0x6A20EB, void, Crt_srand, (std::uint32_t seed), STACK(0))
ORIGINAL(0x6A20FD, int, Crt_rand, (), REG(eax, 0))
ORIGINAL(0x6A0DB3, int, Crt_stricmp, (const char* a, const char* b), STACK(1) STACK(0))
ORIGINAL(0x527340, Particles*, Pool_AddSystem, (ParticlePools* pools), REG(edx, 0))
ORIGINAL(0x5273D0, Emitter*, Pool_AddEmitter, (Pool<Emitter>* pool), REG(edi, 0))
ORIGINAL(0x527460, Particle*, Pool_AddParticle, (Pool<Particle>* pool), REG(esi, 0))
ORIGINAL(0x527240, void, List_AddFirst, (EffectList* list, const std::uint32_t* id), STACK(1) REG(ebx, 0))
ORIGINAL(0x5272C0, void, List_AddLast, (EffectList* list, const std::uint32_t* id), STACK(1) REG(ebx, 0))

Particle* Emitter_SpawnParticle(Emitter* emitter, int number, int count);
void Emitter_ApplyField(const FieldRow* field, Emitter* emitter, int number, float time);
void Emitter_CrossFade(Emitter* from, Emitter* to);
void Emitter_Draw(Emitter* emitter, Graphics* g);
void Emitter_DropParticles(Emitter* emitter);
void Emitter_FreeParticles(Emitter* emitter);
void Emitter_SetPosition(Emitter* emitter, float x, float y);
void Emitter_SpawnDue(Emitter* emitter);
void Emitter_Start(Emitter* emitter, float x, float y, Particles* system, const EmitterKind* kind);
void Emitter_Update(Emitter* emitter);
void Particle_ApplyField(const FieldRow* field, int number, Emitter* emitter, float time, Particle* particle);
bool Particle_CrossFade(Particle* particle, Emitter* from, Emitter* to);
bool Particle_FadeToNamed(Emitter* emitter, Particle* particle, const char* name);
const EmitterKind* Particle_FindEmitter(Particles* system, const char* name);
void Particle_Remove(Particle* particle, Emitter* emitter);
float Particle_TrackValue(const FloatTrack* track, float time, float chance);
bool Particle_Update(Particle* particle, Emitter* emitter);
bool Particle_ValuesNow(Particle* particle, ParticleLook* look);
void ParticleSystem_Construct(Particles* system, float x, float y, SystemKind* data, int drawOrder, int kind);
void ParticleSystem_End(Particles* system);

constexpr double kPerUpdate = 0.01f, kCircleOnce = 6.2831854820251465, kPerDegree = 0.01745329238474369;
inline int AtLeast(int value, int least) { return value < least ? least : value; }
inline const EmitterKind& KindOf(const Emitter& e) { return *static_cast<const EmitterKind*>(e.kind); }
inline ParticlePools& PoolsOf(const Emitter& e) { return *e.system->pools; }
inline Particle& ParticleAt(const Emitter& e, const EffectLink* link) { return PoolsOf(e).particles.block[link->id & 0xFFFF]; }
inline Emitter& EmitterAt(const Particles& s, const EffectLink* link) { return s.pools->emitters.block[link->id & 0xFFFF]; }
// Is there a value in the file? What is left out has the curve 0 in its first key.
inline bool IsGiven(const FloatTrack& track) { return track.count != 0 && track.nodes[0].onward != CurveKind{0}; }
float ValueOf(const FloatTrack& track, float time, float chance);
inline int WholeValueOf(const FloatTrack& track, float time, float chance) { return Whole(ValueOf(track, time, chance)); }
// A piece of a list goes back to the store it is from.
inline void GiveBackLink(BlockPool* store, EffectLink* link) {
    --store->used;
    *reinterpret_cast<void**>(link) = store->free;
    store->free = link;
}
inline void ClearList(EffectList& list) {
    for (EffectLink* link = list.first; link;) {
        EffectLink* next = link->next;
        GiveBackLink(list.store, link);
        link = next;
    }
    list.first = list.last = nullptr;
    list.count = 0;
}
template <class F> void EachEmitter(Particles* system, const F& act) {
    for (const EffectLink* link = system->emitters.first; link;) {
        Emitter& e = EmitterAt(*system, link);
        link = link->next;
        act(e);
    }
}
template <class F> void EachParticle(const Emitter* emitter, const F& act) {
    for (const EffectLink* link = emitter->particles.first; link;) {
        Particle& p = ParticleAt(*emitter, link);
        link = link->next;
        act(p);
    }
}
}  // namespace effects
}  // namespace pvzre
