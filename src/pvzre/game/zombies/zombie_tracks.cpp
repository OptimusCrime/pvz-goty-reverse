// Zombies: their animation, which parts of it are seen, how fast it plays (re/zombie_life.md, re/animation.md).
#include "game_data.h"
#include "game/zombies/zombie_originals.h"

#include <initializer_list>

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr int kShown = 0, kHidden = -1;
constexpr int kLoop = 0;
inline const int (&g_turnedColour)[4] = GameVariable<const int[4]>(0x7AABD8);
inline void*& g_garlicHeadPicture = GameVariable<void*>(0x72F624);
}

void Zombie_HideTrack(Zombie* zombie, const char* track, int group) {
    if (Animation* a = BodyOf(zombie)) Reanim_SetGroupByPrefix(a, track, group);
}
REPLACE_VOID(0x547CD0, 8, Zombie_HideTrack, eax, s0, s1)

// Its name says otherwise, but it hides the one track.
void Zombie_SetTrackPicture(Zombie* zombie, const char* track) {
    if (Animation* a = BodyOf(zombie)) Reanim_SetTrackGroup(a, track, kHidden);
}
REPLACE_VOID(0x547D20, 4, Zombie_SetTrackPicture, ecx, s0)

void Zombie_SetTrackFlags(Zombie* zombie, const char* track) {
    AnimationTrack& t = TrackOf(SurelyBodyOf(zombie), track);
    t.plain = t.ownColour = t.drawnAsWater = true;
}
REPLACE_VOID(0x54BA00, 4, Zombie_SetTrackFlags, eax, s0)

// Either the ordinary arms or the ones that hold a door.
void Zombie_ShowArms(Animation* animation, bool behindDoor) {
    const int plain = behindDoor ? kHidden : kShown, door = behindDoor ? kShown : kHidden;
    for (const char* name : {"Zombie_outerarm_hand", "Zombie_outerarm_lower", "Zombie_outerarm_upper", "anim_innerarm"}) Reanim_SetGroupByPrefix(animation, name, plain);
    for (const char* name : {"Zombie_outerarm_screendoor", "Zombie_innerarm_screendoor", "Zombie_innerarm_screendoor_hand"}) Reanim_SetGroupByPrefix(animation, name, door);
}
REPLACE_VOID(0x538840, 0, Zombie_ShowArms, ebx, s0)

void Zombie_RestoreArm(Zombie* zombie, bool behindDoor) {
    Animation* a = BodyOf(zombie);
    if (!a) return;
    Zombie_ShowArms(a, behindDoor);
    if (zombie->hasArm) return;
    Zombie_HideTrack(zombie, "Zombie_outerarm_lower", kHidden);
    Zombie_HideTrack(zombie, "Zombie_outerarm_hand", kHidden);
}
REPLACE_VOID(0x538A50, 4, Zombie_RestoreArm, esi, s0)

void Zombie_ShowWater(Zombie* zombie, const char* track, bool on) {
    Animation* a = BodyOf(zombie);
    if (!a) return;
    for (int i = 0; i < a->data->trackCount; ++i) if (SameName(static_cast<const TrackData*>(a->data->tracks)[i].name, track)) a->tracks[i].drawnAsWater = on;
}
REPLACE_VOID(0x538AC0, 8, Zombie_ShowWater, ecx, s0, s1)

void Zombie_SetSpeedOfAnimation(Zombie* zombie, float rate) {
    if (Animation* a = BodyOf(zombie)) a->rate = Zombie_IsSlowed(zombie) ? static_cast<float>(rate * 0.5) : rate;
}
REPLACE_VOID(0x543A60, 4, Zombie_SetSpeedOfAnimation, eax, s0)

void Zombie_SetReanimSpeed(Zombie* zombie, float rate) {
    zombie->rate = rate;
    Zombie_SetSpeedOfAnimation(zombie, rate);
}
REPLACE_VOID(0x543A40, 4, Zombie_SetReanimSpeed, eax, s0)

// Still while it is held; a speed of its own while it eats; walking so that the feet do not slip, from the way its ground track goes; else the kept rate.
void Zombie_SetAnimationSpeed(Zombie* zombie) {
    constexpr int kGarlicOver = 170; constexpr float kNoWay = 1e-6f; constexpr double kStep = 47;
    if (!Zombie_IsOnBoard(zombie)) return;
    Animation* a = BodyOf(zombie);
    if (!a) return;
    if (Zombie_IsHeld(zombie) || (zombie->garlic && zombie->garlicTime < kGarlicOver)) return Zombie_SetSpeedOfAnimation(zombie, 0);
    const ZombieState state = zombie->state;
    if (IsOneOf(state, ZombieState::SnorkelComesUp, ZombieState::SnorkelGoesDown) || Zombie_IsDying(zombie)) return Zombie_SetSpeedOfAnimation(zombie, zombie->rate);
    if (zombie->eating) {
        const bool slow = IsOneOf(zombie->type, Z::PoleVaulter, Z::Balloon, Z::Imp, Z::Digger, Z::JackInTheBox, Z::Snorkel, Z::Yeti);
        return Zombie_SetSpeedOfAnimation(zombie, slow ? 20.0f : 36.0f);
    }
    if (Zombie_SpeedNow(zombie) || Zombie_BobsledPosition(zombie) != -1 || zombie->type == Z::Catapult || IsOneOf(state, ZombieState::DolphinRides, ZombieState::SnorkelSwims)) return Zombie_SetSpeedOfAnimation(zombie, zombie->rate);
    if (!Reanim_HasTrack(a, "_ground")) return;
    const TrackFrame* frames = static_cast<const TrackData*>(a->data->tracks)[Reanim_TrackNumber(a, "_ground")].frames + a->firstFrame;
    const float way = static_cast<float>(static_cast<double>(frames[a->frameCount - 1].x) - frames[0].x);
    if (way < kNoWay) return;
    const float perPixel = static_cast<float>(a->frameCount / static_cast<double>(way));
    Zombie_SetSpeedOfAnimation(zombie, static_cast<float>(static_cast<double>(perPixel) * zombie->speed * kStep / zombie->size));
}
REPLACE_VOID(0x543AC0, 0, Zombie_SetAnimationSpeed, esi)

void Zombie_PlayTrack(Zombie* zombie, const char* track, int loop, int mixing, float rate) {
    Animation* a = BodyOf(zombie);
    if (!a) return;
    Reanim_PlayAndStart(a, track, loop, mixing, rate);
    if (rate != 0) zombie->rate = rate;
    Zombie_SetAnimationSpeed(zombie);
}
REPLACE_VOID(0x53D2F0, 16, Zombie_PlayTrack, edi, s0, s1, s2, s3)

// Speed by state, then by type; many draw it anew each time they set out.
void Zombie_StartWalkAnimation(Zombie* zombie) {
    const ZombieState state = zombie->state; const Z type = zombie->type;
    float& speed = zombie->speed;
    if (state == ZombieState::SnorkelSwims) speed = 0.3f;
    else if (state == ZombieState::DiggerWalksBack) speed = IsZombiePuzzle(*zombie->app) ? 0.23f : 0.12f;
    else if (type == Z::Imp && IsZombiePuzzle(*zombie->app)) speed = 0.9f;
    else if (state == ZombieState::YetiLeaves) speed = 0.8f;
    else if (type == Z::Yeti) speed = 0.4f;
    else if (IsOneOf(type, Z::Dancer, Z::BackupDancer, Z::Pogo, Z::Flag, Z::OwnFace)) speed = 0.45f;
    else if (IsOneOf(state, ZombieState::DiggerTunnels, ZombieState::PoleRuns) || IsOneOf(type, Z::Football, Z::Snorkel, Z::JackInTheBox)) speed = Random_Between(0.66f, 0.68f);
    else if (state == ZombieState::LadderCarries || type == Z::SquashHead) speed = Random_Between(0.79f, 0.81f);
    else if (IsOneOf(state, ZombieState::PaperAngry, ZombieState::DolphinWalks, ZombieState::DolphinLeft)) speed = Random_Between(0.89f, 0.91f);
    else {
        speed = Random_Between(0.23f, 0.37f);
        zombie->frameLength = speed < 0.3 ? 12 : 15;
    }
    Zombie_SetAnimationSpeed(zombie);
}
REPLACE_VOID(0x539270, 0, Zombie_StartWalkAnimation, eax)

void Zombie_ChooseWalkAnimation(Zombie* zombie, int mixing) {
    Animation* a = BodyOf(zombie);
    if (!a) return;
    const auto play = [&](const char* track) { Zombie_PlayTrack(zombie, track, kLoop, mixing, 0); };
    Zombie_StartWalkAnimation(zombie);
    if (zombie->state == ZombieState::LadderCarries) return play("anim_ladderwalk");
    if (zombie->state == ZombieState::PaperAngry) return play("anim_walk_nopaper");
    if (zombie->inWater && !IsOneOf(zombie->heightKind, HeightKind::Sinks, HeightKind::LeavesWater) && Reanim_HasTrack(a, "anim_swim")) return play("anim_swim");
    if (IsOneOf(zombie->type, Z::Ordinary, Z::Cone, Z::Bucket) && zombie->board->dance) return play("anim_dance");
    const int drawn = RandomBelow(2);  // two ways of walking
    const bool second = drawn == 0 || IsOneOf(zombie->type, Z::PeaHead, Z::Flag, Z::OwnFace);
    if (second && Reanim_HasTrack(a, "anim_walk2")) return play("anim_walk2");
    if (Reanim_HasTrack(a, "anim_walk")) play("anim_walk");
}
REPLACE_VOID(0x543D50, 0, Zombie_ChooseWalkAnimation, eax, esi)

// The wry face after garlic, or the own one again.
void Zombie_ShowGarlicFace(Zombie* zombie, bool on) {
    Animation* a = BodyOf(zombie);
    if (!a || !Zombie_HasGarlicFace(zombie)) return;
    if (!on && !zombie->hasHead) return;
    TrackOf(a, "anim_head1").picture = on ? g_garlicHeadPicture : nullptr;
    const int group = on ? kHidden : kShown;
    Reanim_SetTrackGroup(a, "anim_head2", group);
    Reanim_SetTrackGroup(a, "anim_head_jaw", group);
    if (on || zombie->otherFace) Reanim_SetTrackGroup(a, "anim_tongue", group);
}
REPLACE_VOID(0x53FF90, 4, Zombie_ShowGarlicFace, eax, s0)

// The propeller of a flying one.
void Zombie_StopHatAnimation(Zombie* zombie, bool goOn) {
    if (Animation* hat = Attachment_FirstReanim(&TrackOf(SurelyBodyOf(zombie), "hat").attached)) hat->rate = goOn ? FramesPerSecond(hat) : 0.0f;
}
REPLACE_VOID(0x546FE0, 4, Zombie_StopHatAnimation, eax, s0)

void Zombie_ScaleParticles(Zombie* zombie, Particles* maybe) {
    if (maybe) Particles_ScaleAll(maybe, zombie->size);
}
REPLACE_VOID(0x53E0A0, 0, Zombie_ScaleParticles, eax, edx)

// What falls off a turned or cold zombie has its colour.
void Zombie_CopyScale53e0c0(Zombie* zombie, Particles* maybe) {
    static constexpr int kCold[] = {75, 75, 255, 255};
    if (!maybe) return;
    if (zombie->turned) ParticleSystem_SetColour(maybe, g_turnedColour, nullptr);
    else if (zombie->slowed > 0 || zombie->frozen > 0) ParticleSystem_SetColour(maybe, kCold, nullptr);
    else return;
    Particles_SetExtraDraw(maybe, 1);
}
REPLACE_VOID(0x53E0C0, 0, Zombie_CopyScale53e0c0, eax, ecx)

// The flag falls.
void Zombie_HideArms(Zombie* zombie) {
    if (!IsOneOf(zombie->type, Z::Flag, Z::OwnFace) || !zombie->facesRight) return;  // for these types the mark means: has its flag
    if (Animation* flag = FindAnimation(*zombie->app, zombie->extraAnimation)) Reanim_Free(flag);
    Zombie_HideTrack(zombie, "anim_innerarm", kShown);
    Zombie_SetTrackPicture(zombie, "Zombie_flaghand");
    Zombie_SetTrackPicture(zombie, "Zombie_innerarm_screendoor");
    zombie->facesRight = false;
    float x, y;
    Zombie_TrackPosition(zombie, "Zombie_flaghand", &x, &y);
    Particles* falling = Effects_AddParticles(zombie->app->effects->particles, static_cast<float>(x + 6.0), static_cast<float>(y - 45.0), zombie->drawOrder + 1, 11);
    Zombie_CopyScale53e0c0(zombie, falling);
    if (falling) Particles_ScaleAll(falling, zombie->size);
}
REPLACE_VOID(0x53E120, 0, Zombie_HideArms, edi)

void Zombie_HidePole(Zombie* zombie) {
    if (zombie->type != Z::PoleVaulter) return;
    for (const char* name : {"Zombie_polevaulter_innerarm", "Zombie_polevaulter_innerhand", "Zombie_polevaulter_pole"}) Zombie_HideTrack(zombie, name, kHidden);
}
REPLACE_VOID(0x53E260, 0, Zombie_HidePole, eax)

void Zombie_ClearShield(Zombie* zombie) {
    if (BodyOf(zombie)) {
        if (zombie->shield == ShieldKind::Door) Zombie_RestoreArm(zombie, false);
        else if (zombie->shield == ShieldKind::Newspaper) Zombie_HideTrack(zombie, "Zombie_paper_hands", kShown);
        else if (zombie->shield == ShieldKind::Ladder) {
            Zombie_HideTrack(zombie, "Zombie_outerarm", kShown);
            zombie->state = ZombieState::Walks;
            if (zombie->eating) Zombie_PlayTrack(zombie, "anim_eat", kLoop, 20, 0);
            else Zombie_ChooseWalkAnimation(zombie, 0);
        }
    }
    zombie->shieldHealth = 0;
    zombie->shield = ShieldKind::None;
}
REPLACE_VOID(0x547BE0, 0, Zombie_ClearShield, eax)

void Zombie_StartEating(Zombie* zombie) {
    if (zombie->eating) return;
    zombie->eating = true;
    const auto play = [&](const char* track) { Zombie_PlayTrack(zombie, track, kLoop, 20, 0); };
    if (zombie->state == ZombieState::DiggerTunnels) return;
    if (zombie->state == ZombieState::LadderCarries) return play("anim_laddereat");
    if (zombie->state == ZombieState::PaperAngry) return play("anim_eat_nopaper");
    if (zombie->type != Z::Snorkel) play("anim_eat");
    if (zombie->shield == ShieldKind::Door) Zombie_RestoreArm(zombie, false);
}
REPLACE_VOID(0x543CC0, 0, Zombie_StartEating, eax)

void Zombie_StopEating(Zombie* zombie) {
    if (!zombie->eating) return;
    zombie->eating = false;
    if (zombie->state == ZombieState::DiggerTunnels) return;
    if (BodyOf(zombie) && zombie->type != Z::Snorkel) Zombie_ChooseWalkAnimation(zombie, 20);
    if (zombie->shield == ShieldKind::Door) Zombie_RestoreArm(zombie, true);
    Zombie_SetAnimationSpeed(zombie);
}
REPLACE_VOID(0x543EC0, 0, Zombie_StopEating, edi)
}  // namespace pvzre
