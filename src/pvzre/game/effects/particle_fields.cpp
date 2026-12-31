// What acts on particles in every update: wind, brakes, ground, trembling (re/effects.md, "Fields").
#include "framework/library.h"
#include "game/effects/particle_shared.h"

namespace pvzre {
namespace effects {
namespace {
// Not further from 0 than the limit, on either side.
float Limited(float value, float limit) {
    const float low = -limit;
    if (low >= value) return low;
    return value >= limit ? limit : value;
}
// A random part of an amount, up or down, from the C library's own numbers.
double Trembling(float amount) {
    constexpr double kOfLargest = 1.0f / 32767;
    const double part = Library_Random() * kOfLargest;
    return (part + part - 1.0) * amount;
}
// The numbers come from the particle's age and its place in memory, so that the same offset can be taken back in the next update.
void StartTrembling(const Particle& p, int age) { Library_SeedRandom(static_cast<std::uint32_t>(age) * static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&p))); }

void HitGround(Particle& p, const Emitter& e, double ground, float time) {
    if (!(p.y > ground)) return;
    p.y = static_cast<float>(ground);
    const float back = ValueOf(KindOf(e).bounce, time, p.bounceChance);
    const float turn = static_cast<float>(ValueOf(KindOf(e).bounceSpin, time, p.bounceSpinChance) / 1000.0);
    p.spin = static_cast<float>(static_cast<double>(turn) * p.speedY);
    p.speedX = static_cast<float>(static_cast<double>(back) * p.speedX);
    p.speedY = static_cast<float>(-static_cast<double>(p.speedY) * back);
}
// Pushes along a direction: x per update, y for every pixel of distance.
void Push(Particle& p, const Point& direction, float distance, float x, float y) {
    const float perPixel = static_cast<float>(y * kPerUpdate), fixed = static_cast<float>(x * kPerUpdate);
    const float way = static_cast<float>(static_cast<double>(distance) * perPixel + fixed);
    const float moveX = static_cast<float>(static_cast<double>(direction.x) * way), moveY = static_cast<float>(static_cast<double>(direction.y) * way);
    p.x = static_cast<float>(static_cast<double>(moveX) + p.x);
    p.y = static_cast<float>(static_cast<double>(moveY) + p.y);
}
}  // namespace

void Particle_ApplyField(const FieldRow* field, int number, Emitter* emitter, float time, Particle* particle) {
    Particle& p = *particle;
    const float chanceX = p.fieldChance[number][0], chanceY = p.fieldChance[number][1];
    const float x = ValueOf(field->x, time, chanceX), y = ValueOf(field->y, time, chanceY);
    switch (field->kind) {
        case kFriction:
            p.speedX = static_cast<float>((1.0 - x) * p.speedX);
            p.speedY = static_cast<float>((1.0 - y) * p.speedY);
            break;
        case kAcceleration:
            p.speedX = static_cast<float>(x * kPerUpdate + p.speedX);
            p.speedY = static_cast<float>(y * kPerUpdate + p.speedY);
            break;
        case kAttractor: {
            const float missingY = static_cast<float>(y - (static_cast<double>(p.y) - emitter->y)), missingX = static_cast<float>(x - (static_cast<double>(p.x) - emitter->x));
            p.speedX = static_cast<float>(missingX * kPerUpdate + p.speedX);
            p.speedY = static_cast<float>(missingY * kPerUpdate + p.speedY);
            break;
        }
        case kSpeedLimit:
            p.speedX = Limited(p.speedX, x);
            p.speedY = Limited(p.speedY, y);
            break;
        case kVelocity:
            p.x = static_cast<float>(x * kPerUpdate + p.x);
            p.y = static_cast<float>(y * kPerUpdate + p.y);
            break;
        case kPosition: {  // as far as the curve has gone on
            const float beforeY = Particle_TrackValue(&field->y, p.timeBefore, chanceY), beforeX = Particle_TrackValue(&field->x, p.timeBefore, chanceX);
            p.x = static_cast<float>(static_cast<double>(x) - beforeX + p.x);
            p.y = static_cast<float>(static_cast<double>(y) - beforeY + p.y);
            break;
        }
        case kGround: HitGround(p, *emitter, static_cast<double>(emitter->y) + y, time); break;
        case kShake: {
            const float beforeX = Particle_TrackValue(&field->x, p.timeBefore, chanceX), beforeY = Particle_TrackValue(&field->y, p.timeBefore, chanceY);
            StartTrembling(p, p.age == 0 ? p.duration - 1 : p.age - 1);
            p.x = static_cast<float>(p.x - Trembling(beforeX));
            p.y = static_cast<float>(p.y - Trembling(beforeY));
            StartTrembling(p, p.age);
            p.x = static_cast<float>(Trembling(x) + p.x);
            p.y = static_cast<float>(Trembling(y) + p.y);
            break;
        }
        case kRound: case kAway: {
            const Point from{static_cast<float>(static_cast<double>(p.x) - emitter->x), static_cast<float>(static_cast<double>(p.y) - emitter->y)};
            const Point across{-from.y, from.x};
            Point direction;
            Vector_Normalise(&direction, field->kind == kRound ? &across : &from);
            Push(p, direction, Vector_Length(&from), x, y);
            break;
        }
        default: break;  // the one for emitters has nothing to do here
    }
}
REPLACE_VOID(0x524FA0, 8, Particle_ApplyField, ecx, eax, s0, s1, esi)

// An emitter is only moved along a curve; everything else in its list is for particles.
void Emitter_ApplyField(const FieldRow* field, Emitter* emitter, int number, float time) {
    const float chanceX = emitter->fieldChance[number][0], chanceY = emitter->fieldChance[number][1];
    const float x = ValueOf(field->x, time, chanceX), y = ValueOf(field->y, time, chanceY);
    if (field->kind != kSystemPosition) return;
    const float beforeX = Particle_TrackValue(&field->x, emitter->timeBefore, chanceX), beforeY = Particle_TrackValue(&field->y, emitter->timeBefore, chanceY);
    emitter->x = static_cast<float>(static_cast<double>(x) - beforeX + emitter->x);
    emitter->y = static_cast<float>(static_cast<double>(y) - beforeY + emitter->y);
}
REPLACE_VOID(0x5254F0, 4, Emitter_ApplyField, esi, edi, eax, s0)
}  // namespace effects
}  // namespace pvzre
