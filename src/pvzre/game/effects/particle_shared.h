#pragma once
// Particle systems: a system has emitters, an emitter has particles (re/effects.md, re/particles.md). Kinds are read from the game's files (re/definitions.csv).
//
// The functions of this area stand in the namespace effects: older files still call the original's addresses under the same names.
// When those ORIGINAL lines go, "using effects::..." takes their place.
#include "layout.h"
#include "game/effects/animation_shared.h"

namespace pvzre {
struct FieldRow { int kind; FloatTrack x, y; };  // something that acts on particles or on their emitter
static_assert(In32Bits(sizeof(FieldRow) == 0x14));
struct EmitterKind {
    void* picture;                            // 0x0
    int column;                               // 0x4: of the first picture in the sheet
    int row;                                  // 0x8
    int frames;                               // 0xc
    int animated;                             // 0x10
    int flags;                                // 0x14
    int shape;                                // 0x18
    const char* name;                         // 0x1c
    const char* goesOverTo;                   // 0x20: emitter that takes its particles at their end
    FloatTrack duration;                      // 0x24
    FloatTrack fadeTime;                      // 0x2c
    FloatTrack rate;                          // 0x34
    FloatTrack leastAlive;                    // 0x3c
    FloatTrack mostAlive;                     // 0x44
    FloatTrack mostLaunched;                  // 0x4c
    FloatTrack radius;                        // 0x54
    FloatTrack offsetX;                       // 0x5c
    FloatTrack offsetY;                       // 0x64
    FloatTrack boxX;                          // 0x6c
    FloatTrack boxY;                          // 0x74
    FloatTrack skewX;                         // 0x7c
    FloatTrack skewY;                         // 0x84
    FloatTrack path;                          // 0x8c
    FloatTrack particleDuration;              // 0x94
    FloatTrack launchSpeed;                   // 0x9c
    FloatTrack launchAngle;                   // 0xa4
    FloatTrack systemColour[4];               // 0xac: red, green, blue, alpha
    FloatTrack systemBrightness;              // 0xcc
    FieldRow* fields;                         // 0xd4
    int fieldCount;                           // 0xd8
    FieldRow* systemFields;                   // 0xdc
    int systemFieldCount;                     // 0xe0
    FloatTrack particleColour[4];             // 0xe4
    FloatTrack particleBrightness;            // 0x104
    FloatTrack spinAngle;                     // 0x10c
    FloatTrack spinSpeed;                     // 0x114
    FloatTrack scale;                         // 0x11c
    FloatTrack stretch;                       // 0x124
    FloatTrack bounce;                        // 0x12c
    FloatTrack bounceSpin;                    // 0x134
    FloatTrack cutTop;                        // 0x13c
    FloatTrack cutBottom;                     // 0x144
    FloatTrack cutLeft;                       // 0x14c
    FloatTrack cutRight;                      // 0x154
    FloatTrack frameRate;                     // 0x15c
};
static_assert(In32Bits(sizeof(EmitterKind) == 0x164));
struct SystemKind { EmitterKind* emitters; int count; };
enum EmitterFlag { kTurnedAnyhow = 0x1, kTurnedAsLaunched = 0x2, kWholePixels = 0x4, kEmitterLoops = 0x8, kParticlesLoop = 0x10, kParticlesStay = 0x20, kAnyAge = 0x40,
                   kEndsWhenCrowded = 0x80, kAddsLight = 0x100, kFillsScreen = 0x200, kOnlyWithout3D = 0x400, kOnlyWith3D = 0x800 };
enum EmitterShape { kCircle = 0, kBox = 1, kBoxPath = 2, kCirclePath = 3, kCircleEven = 4 };
enum FieldKind { kFriction = 1, kAcceleration = 2, kAttractor = 3, kSpeedLimit = 4, kVelocity = 5, kPosition = 6, kSystemPosition = 7, kGround = 8, kShake = 9, kRound = 10, kAway = 11 };

struct Particle {
    Emitter* emitter;                         // 0x0
    int duration;                             // 0x4
    int age;                                  // 0x8
    float time;                               // 0xc
    float timeBefore;                         // 0x10: time: part of its life, 0 to 1
    float frameShare;                         // 0x14: place in the round of pictures
    float speedX;                             // 0x18
    float speedY;                             // 0x1c
    float x;                                  // 0x20
    float y;                                  // 0x24
    int frame;                                // 0x28
    float angle;                              // 0x2c
    float spin;                               // 0x30: from the last bounce
    std::uint32_t fadesFrom;                  // 0x34: the particle whose place it takes
    int fadeTime;                             // 0x38: above 0: another one is taking its place
    union {
        // where between lowest and highest each value lies, drawn once
        float chances[16];                    // 0x3c
        struct {
            float colourChance[4];            // 0x3c
            float brightnessChance;           // 0x4c
            float spinSpeedChance;            // 0x50
            float spinAngleChance;            // 0x54
            float scaleChance;                // 0x58
            float stretchChance;              // 0x5c
            float bounceChance;               // 0x60
            float bounceSpinChance;           // 0x64
            float cutTopChance;               // 0x68
            float cutBottomChance;            // 0x6c
            float cutLeftChance;              // 0x70
            float cutRightChance;             // 0x74
            float frameRateChance;            // 0x78
        };
    };
    float fieldChance[4][2];                  // 0x7c
    std::uint32_t id;                         // 0x9c
};
static_assert(In32Bits(sizeof(Particle) == 0xA0 && sizeof(Emitter) == 0xB0 && sizeof(ParticlePools) == 0x7C));
// How one particle looks at this moment, and which of it its kind says itself.
struct ParticleLook { bool hasColour[4], hasScale, hasStretch, hasAngle, hasPlace; float colour[4], scale, stretch, angle, x, y; };
static_assert(sizeof(ParticleLook) == 0x2C);

float Vector_Length(const Point* vector);
Point* Vector_Normalise(Point* result, const Point* vector);

float Math_Cos(float angle);
float Math_Sin(float angle);
namespace effects {

void List_AddFirst(EffectList* list, const std::uint32_t* id);
void List_AddLast(EffectList* list, const std::uint32_t* id);
Particles* Pool_AddSystem(ParticlePools* pools);
Emitter* Pool_AddEmitter(Pool<Emitter>* pool);
Particle* Pool_AddParticle(Pool<Particle>* pool);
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
