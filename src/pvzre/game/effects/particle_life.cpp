// A particle from its start to its end (re/effects.md, "A new particle", re/particles.md, "Order of an update").
#include "game/originals.h"
#include "game/effects/particle_shared.h"

namespace pvzre {
namespace effects {
namespace {
constexpr float kAnyAngle = 6.2831854820251465f;
float Chance() { return RandomFloatBelow(1.0f); }
float SineOf(float angle, float length) { return static_cast<float>(static_cast<double>(Math_Sin(angle)) * length); }
float CosineOf(float angle, float length) { return static_cast<float>(static_cast<double>(Math_Cos(angle)) * length); }

// Which way it goes: 0 down, a quarter of the circle: to the right.
float LaunchAngle(const Emitter& e, float chance, int number, int count) {
    const EmitterKind& kind = KindOf(e);
    const auto given = [&] { return ValueOf(kind.launchAngle, e.time, chance) * kPerDegree; };
    if (kind.shape == kCirclePath) {
        const float onCircle = static_cast<float>(ValueOf(kind.path, e.time, e.pathChance) * kCircleOnce), own = static_cast<float>(given());
        return static_cast<float>(static_cast<double>(own) + onCircle);
    }
    if (kind.shape == kCircleEven) {
        const float own = static_cast<float>(given()), onCircle = static_cast<float>(number * kCircleOnce / count);
        return static_cast<float>(static_cast<double>(own) + onCircle);
    }
    const FloatTrack& angle = kind.launchAngle;
    if (angle.count == 0 || (angle.count == 1 && angle.nodes[0].low == 0 && angle.nodes[0].high == 0)) return RandomFloatBelow(kAnyAngle);
    return static_cast<float>(given());
}
// Once round the edge of the box from the top left: down, along the bottom, up on the right side, back along the top.
Point OnBox(const Emitter& e) {
    const EmitterKind& kind = KindOf(e);
    const float left = ValueOf(kind.boxX, e.time, 0), right = ValueOf(kind.boxX, e.time, 1), top = ValueOf(kind.boxY, e.time, 0), bottom = ValueOf(kind.boxY, e.time, 1);
    const double exactWidth = static_cast<double>(right) - left, exactHeight = static_cast<double>(bottom) - top;
    const float width = static_cast<float>(exactWidth), height = static_cast<float>(exactHeight);
    const double toCorner2 = static_cast<double>(height) + width, toCorner3 = toCorner2 + height;
    const float path = ValueOf(kind.path, e.time, e.pathChance), whole = static_cast<float>(toCorner3 + width);
    const float way = static_cast<float>(static_cast<double>(path) * whole);
    if (height > way) return {left, static_cast<float>(static_cast<double>(way) / height * exactHeight + top)};
    const double beyond = static_cast<double>(way) - height;
    if (way < toCorner2) return {static_cast<float>(beyond / width * exactWidth + left), bottom};
    if (way < toCorner3) return {right, static_cast<float>((static_cast<double>(top) - bottom) * ((beyond - width) / height) + bottom)};
    return {static_cast<float>((static_cast<double>(left) - right) * ((beyond - width - height) / width) + right), top};
}
// Where it starts, seen from its emitter.
Point StartPlace(const Emitter& e, float angle) {
    const EmitterKind& kind = KindOf(e);
    if (kind.shape == kBox) {
        const float chanceX = Chance(), chanceY = Chance(), x = ValueOf(kind.boxX, e.time, chanceX);
        return {x, ValueOf(kind.boxY, e.time, chanceY)};
    }
    if (kind.shape == kBoxPath) return OnBox(e);
    const float radius = ValueOf(kind.radius, e.time, Chance()), x = SineOf(angle, radius);
    return {x, CosineOf(angle, radius)};
}
}  // namespace

// The number of those that start together only matters where they share the circle. None when all are in use.
Particle* Emitter_SpawnParticle(Emitter* emitter, int number, int count) {
    Emitter& e = *emitter;
    Pool<Particle>& pool = PoolsOf(e).particles;
    if (pool.live == pool.capacity) return nullptr;
    Particle& p = *Pool_AddParticle(&pool);
    const EmitterKind& kind = KindOf(e);
    for (int i = 0; i < kind.fieldCount; ++i) {
        p.fieldChance[i][0] = Chance();
        p.fieldChance[i][1] = Chance();
    }
    for (float& chance : p.chances) chance = Chance();
    const float ofDuration = Chance(), ofSpeed = Chance(), ofOffsetX = Chance(), ofOffsetY = Chance();
    p.duration = AtLeast(WholeValueOf(kind.particleDuration, e.time, ofDuration), 1);
    p.time = p.timeBefore = -1;
    p.emitter = emitter;
    p.age = kind.flags & kAnyAge ? RandomBelow(p.duration) : 0;
    const float speed = static_cast<float>(ValueOf(kind.launchSpeed, e.time, ofSpeed) * kPerUpdate);
    const float angle = LaunchAngle(e, Chance(), number, count);
    const Point start = StartPlace(e, angle);

    // boxes and circles can lean
    const float ofSkewX = Chance(), ofSkewY = Chance();
    const float skewY = ValueOf(kind.skewY, e.time, ofSkewY), skewX = ValueOf(kind.skewX, e.time, ofSkewX);
    p.x = static_cast<float>(static_cast<double>(e.x) + start.x + static_cast<double>(skewX) * start.y);
    p.y = static_cast<float>(static_cast<double>(start.y) + e.y + static_cast<double>(start.x) * skewY);
    p.speedX = SineOf(angle, speed);
    p.speedY = CosineOf(angle, speed);
    const float offsetY = ValueOf(kind.offsetY, e.time, ofOffsetY);
    p.x = static_cast<float>(static_cast<double>(ValueOf(kind.offsetX, e.time, ofOffsetX)) + p.x);
    p.y = static_cast<float>(static_cast<double>(p.y) + offsetY);

    p.frameShare = 0;
    p.frame = kind.animated == 0 && !IsGiven(kind.frameRate) ? RandomBelow(kind.frames) : 0;
    p.angle = kind.flags & kTurnedAnyhow ? RandomFloatBelow(kAnyAngle) : kind.flags & kTurnedAsLaunched ? angle : 0;
    p.spin = 0;
    p.fadeTime = 0;
    p.fadesFrom = 0;
    List_AddFirst(&e.particles, &p.id);
    ++e.launched;
    Particle_Update(&p, emitter);
    return &p;
}
REPLACE(0x5248E0, 8, Emitter_SpawnParticle, ecx, s0, s1)

namespace {
// What happens when its time is over. False: it goes.
bool OutlivesItsEnd(Particle& p, Emitter& e) {
    const EmitterKind& kind = KindOf(e);
    if (kind.flags & kParticlesLoop) { p.age = 0; return true; }
    if (p.fadeTime > 0) { p.age = p.duration - 1; return true; }  // waits until the other one has taken its place
    return *kind.goesOverTo && Particle_FadeToNamed(&e, &p, kind.goesOverTo);
}
void NextPicture(Particle& p, const EmitterKind& kind) {
    if (!IsGiven(kind.frameRate)) return;
    const float step = static_cast<float>(ValueOf(kind.frameRate, p.time, p.frameRateChance) * kPerUpdate);
    p.frameShare = static_cast<float>(static_cast<double>(step) + p.frameShare);
    while (p.frameShare >= 1) p.frameShare = static_cast<float>(p.frameShare - 1.0);
    while (p.frameShare < 0) p.frameShare = p.frameShare + 0.0f;  // the original adds 0 here: it never ends, and no file has a rate below 0
}
}  // namespace

// One update. False when it is over.
bool Particle_Update(Particle* particle, Emitter* emitter) {
    Particle& p = *particle;
    const EmitterKind& kind = KindOf(*emitter);
    if (p.age >= p.duration && !OutlivesItsEnd(p, *emitter)) return false;
    if (p.fadesFrom != 0 && !PoolsOf(*emitter).particles.Find(p.fadesFrom)) return false;
    p.time = static_cast<float>(static_cast<double>(p.age) / (p.duration - 1));
    for (int i = 0; i < kind.fieldCount; ++i) Particle_ApplyField(&kind.fields[i], i, emitter, p.time, particle);
    p.x = static_cast<float>(static_cast<double>(p.x) + p.speedX);
    p.y = static_cast<float>(static_cast<double>(p.speedY) + p.y);

    // the angle: a speed, the change of a curve, and what the last bounce gave it
    const float speed = static_cast<float>(ValueOf(kind.spinSpeed, p.time, p.spinSpeedChance) * kPerUpdate), now = ValueOf(kind.spinAngle, p.time, p.spinAngleChance);
    const float before = Particle_TrackValue(&kind.spinAngle, p.timeBefore, p.spinAngleChance);
    const float turn = static_cast<float>(static_cast<float>(static_cast<double>(now) + speed - before) * kPerDegree);
    p.angle = static_cast<float>(static_cast<double>(static_cast<float>(static_cast<double>(turn) + p.angle)) + p.spin);
    NextPicture(p, kind);
    ++p.age;
    p.timeBefore = p.time;
    return true;
}
REPLACE(0x525680, 0, Particle_Update, eax, ecx)

// Takes a particle out, and first the one whose place it was taking.
void Particle_Remove(Particle* particle, Emitter* emitter) {
    Pool<Particle>& pool = PoolsOf(*emitter).particles;
    if (Particle* old = pool.Find(particle->fadesFrom)) {
        Particle_Remove(old, old->emitter);
        particle->fadesFrom = 0;
    }
    EffectList& list = emitter->particles;
    EffectLink* link = list.first;
    while (link->id != particle->id) link = link->next;  // it is always in its emitter's list
    (link->before ? link->before->next : list.first) = link->next;
    (link->next ? link->next->before : list.last) = link->before;
    --list.count;
    GiveBackLink(list.store, link);
    GiveBack(&pool, particle);
}
REPLACE_VOID(0x525C10, 4, Particle_Remove, s0, ecx)
}  // namespace effects
}  // namespace pvzre
