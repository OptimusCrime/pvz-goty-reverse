// What a value of a particle or emitter is at a moment, and how a particle looks (re/particles.md).
#include "game/effects/particle_shared.h"

namespace pvzre {
float FloatTrack_Value(const FloatTrack* track, float at, float chance);

namespace effects {
float ValueOf(const FloatTrack& track, float time, float chance) { return FloatTrack_Value(&track, time, chance); }

// Before the first update there is no value yet: 0.
float Particle_TrackValue(const FloatTrack* track, float time, float chance) { return time < 0 ? 0.0f : ValueOf(*track, time, chance); }
REPLACE_VOID(0x524F70, 0, Particle_TrackValue, s0, s1, s2)

namespace {
// On the way from one look to another. A value that only one of them has is taken from that one.
float Between(float before, bool hasBefore, float now, bool hasNow, float part) {
    if (!hasBefore) return now;
    if (!hasNow) return before;
    return static_cast<float>((static_cast<double>(now) - before) * part + before);
}
}  // namespace

bool Particle_ValuesNow(Particle* particle, ParticleLook* look) {
    const Emitter& e = *particle->emitter;
    const EmitterKind& kind = KindOf(e);
    const float time = particle->time;
    for (int i = 0; i < 4; ++i) look->hasColour[i] = IsGiven(kind.systemColour[i]) || IsGiven(kind.particleColour[i]) || e.colour[i] != 1;
    look->hasScale = IsGiven(kind.scale) || e.scale != 1;
    look->hasStretch = IsGiven(kind.stretch);
    look->hasAngle = IsGiven(kind.spinSpeed) || IsGiven(kind.spinAngle) || (kind.flags & (kTurnedAnyhow | kTurnedAsLaunched)) != 0;
    look->hasPlace = kind.fieldCount > 0 || IsGiven(kind.radius) || IsGiven(kind.offsetX) || IsGiven(kind.offsetY) || IsGiven(kind.boxX) || IsGiven(kind.boxY);

    const float systemBrightness = ValueOf(kind.systemBrightness, e.time, e.brightnessChance);
    const float brightness = static_cast<float>(static_cast<double>(ValueOf(kind.particleBrightness, time, particle->brightnessChance)) * systemBrightness);
    for (int i = 0; i < 4; ++i) {
        const float ofSystem = ValueOf(kind.systemColour[i], e.time, e.colourChance[i]), own = ValueOf(kind.particleColour[i], time, particle->colourChance[i]);
        const double value = static_cast<double>(ofSystem) * own * static_cast<float>(e.colour[i]);
        look->colour[i] = static_cast<float>(i < 3 ? value * brightness : value);  // brightness is not for alpha
    }
    look->x = particle->x;
    look->y = particle->y;
    look->scale = static_cast<float>(static_cast<double>(ValueOf(kind.scale, time, particle->scaleChance)) * e.scale);
    look->stretch = ValueOf(kind.stretch, time, particle->stretchChance);
    look->angle = particle->angle;

    Particle* old = PoolsOf(e).particles.Find(particle->fadesFrom);
    ParticleLook was;
    if (!old || !Particle_ValuesNow(old, &was)) return true;
    const float part = static_cast<float>(static_cast<double>(particle->age) / (old->fadeTime - 1));
    for (int i = 0; i < 4; ++i) look->colour[i] = Between(was.colour[i], was.hasColour[i], look->colour[i], look->hasColour[i], part);
    look->scale = Between(was.scale, was.hasScale, look->scale, look->hasScale, part);
    look->stretch = Between(was.stretch, was.hasStretch, look->stretch, look->hasStretch, part);
    look->angle = Between(was.angle, was.hasAngle, look->angle, look->hasAngle, part);
    look->x = Between(was.x, was.hasPlace, look->x, look->hasPlace, part);
    look->y = Between(was.y, was.hasPlace, look->y, look->hasPlace, part);
    for (int i = 0; i < 4; ++i) look->hasColour[i] |= was.hasColour[i];
    look->hasScale |= was.hasScale;
    look->hasStretch |= was.hasStretch;
    look->hasAngle |= was.hasAngle;
    look->hasPlace |= was.hasPlace;
    return true;
}
REPLACE(0x525E10, 0, Particle_ValuesNow, s0, s1)
}  // namespace effects
}  // namespace pvzre
