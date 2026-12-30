// Plants: playing their animations, particles, blinking (re/plant_life.md).
#include <initializer_list>

#include "game/plants/plant_parts.h"

namespace pvzre {
Animation* Plant_UpdateBlink(Plant* plant, Animation* body);
void Plant_StopBlink(Plant* plant);
bool Plant_IsAbsent(Plant* plant);
void Plant_BlinkTimer(Plant* plant);

// Plays a part of the body's animation; a rate of 0 leaves the one it has.
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing) {
    Animation& body = BodyOf(plant);
    if (mixing > 0) Reanim_PlayTrack(&body, mixing);
    if (rate > 0) body.rate = rate;
    body.loop = loop;
    body.loops = 0;
    body.at = body.rate < 0 ? 0.99999988f : 0;  // backwards from the end
    body.lastTime = -1;
    Reanim_SetTrackRange(&body, part, &body.firstFrame, &body.frameCount);
}
REPLACE_VOID(0x466140, 12, Plant_PlayTrack, eax, s0, s1, s2, ecx)

// The plants of the zombie puzzles are cut-outs: they stand still.
void Plant_PlayIdle(Plant* plant, float rate) {
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    if (!body) return;
    Plant_PlayTrack(plant, "anim_idle", kLoop, rate, 20);
    if (App_IsZombiePuzzle(plant->app)) body->rate = 0;
}
REPLACE_VOID(0x46E7F0, 4, Plant_PlayIdle, edi, s0)

// A plant has one particle system of its own; a new one ends the one before.
void Plant_AddParticle(Plant* plant, int x, int y, int order, int kind) {
    ParticlePools* particles = plant->app->effects->particles;
    if (Particles* before = particles->systems.Find(plant->particles)) ParticleSystem_End(before);
    if (const Particles* added = Effects_AddParticles(particles, Whole(x), Whole(y), order, kind)) plant->particles = added->id;
}
REPLACE_VOID(0x4651B0, 16, Plant_AddParticle, edi, s0, s1, s2, s3)

// Where its stem is drawn at the moment: the shooting head sits on it.
void Plant_ShootFrame(Plant* plant, int* x, int* y) {
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    int track = 0;
    if (Reanim_HasTrack(body, "anim_stem")) track = Reanim_TrackNumber(body, "anim_stem");
    else if (Reanim_HasTrack(body, "anim_idle")) track = Reanim_TrackNumber(body, "anim_idle");
    constexpr float kUnset = -10000;
    AnimationFrame state{kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, nullptr, nullptr, ""};
    Reanim_TrackState(body, track, &state);
    *x = static_cast<int>(state.x);
    *y = static_cast<int>(state.y);
}
REPLACE_VOID(0x46B7B0, 8, Plant_ShootFrame, eax, s0, s1)

void Plant_StopBlink(Plant* plant) {
    if (!plant->blinkAnimation) return;
    if (Animation* lids = FindAnimation(plant->app, plant->blinkAnimation)) Reanim_Free(lids);
    plant->blinkAnimation = 0;
    if (Animation* body = FindAnimation(plant->app, plant->animations[0])) Reanim_SetGroupByPrefix(body, "anim_eye", 0);
}
REPLACE_VOID(0x46A7B0, 0, Plant_StopBlink, eax)

void Plant_UpdateBlinking(Plant* plant) {
    if (plant->blinkAnimation) {
        const Animation* lids = FindAnimation(plant->app, plant->blinkAnimation);
        if (!lids || lids->loops > 0) Plant_StopBlink(plant);
    }
    if (!plant->asleep && plant->blinkTime > 0 && --plant->blinkTime == 0) Plant_BlinkTimer(plant);
}
REPLACE_VOID(0x46A840, 0, Plant_UpdateBlinking, eax)

// Sets the time to the next blink and blinks now, unless it is away, acts, or its picture (worn, armed) has no lids.
void Plant_BlinkTimer(Plant* plant) {
    plant->blinkTime = RandomBelow(400) + 400;
    if (Plant_IsAbsent(plant) || plant->shotTime) return;
    if (plant->type == PlantKind::PotatoMine && plant->state != PlantState::MineReady) return;
    if (IsOneOf(plant->state, PlantState::CactusRises, PlantState::CactusHigh, PlantState::CactusComesDown, PlantState::MagnetPulls, PlantState::MagnetRests)) return;
    Plant_StopBlink(plant);
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    if (!body) return;
    if (plant->type == PlantKind::TallNut && TrackOf(*body, "anim_idle").picture == g_pictureTallNutWorn2) return;
    if (plant->type == PlantKind::Garlic && TrackOf(*body, "anim_face").picture == g_pictureGarlicWorn2) return;
    if (IsOneOf(plant->type, PlantKind::WallNut, PlantKind::TallNut, PlantKind::ExplodingNut, PlantKind::GiantNut)) plant->blinkTime = RandomBelow(1000) + 1000;
    if (const Animation* lids = Plant_UpdateBlink(plant, body)) plant->blinkAnimation = lids->id;
    Reanim_SetGroupByPrefix(body, "anim_eye", -1);
}
REPLACE_VOID(0x46A650, 0, Plant_BlinkTimer, esi)

// Everything that belongs to it ends with it.
void Plant_RemoveEffects(Plant* plant) {
    if (Particles* own = plant->app->effects->particles->systems.Find(plant->particles)) ParticleSystem_End(own);
    for (std::uint32_t id : {plant->animations[0], plant->animations[1], plant->animations[2], plant->animations[3], plant->lightAnimation, plant->blinkAnimation, plant->sleepAnimation})
        if (Animation* a = FindAnimation(plant->app, id)) Reanim_Free(a);
}
REPLACE_VOID(0x468DB0, 0, Plant_RemoveEffects, eax)
}  // namespace pvzre
