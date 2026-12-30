// Zombies: slowed, frozen, held, their loops of sound, the order in which damage is taken (re/zombies.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr int kSoundCold = 18, kSoundJack = 14, kSoundDigging = 33, kSoundDancer = 100;
void FlyingStops(Zombie* zombie, bool goOn) { if (zombie->type == Z::Balloon) Zombie_StopHatAnimation(zombie, goOn); }
}

bool Zombie_CanBeSlowed(Zombie* zombie) {
    if (zombie->type == Z::IceMachine || Zombie_BobsledPosition(zombie) != -1 || Zombie_IsDying(zombie)) return false;
    if (IsOneOf(zombie->state, ZombieState::DiggerTunnels, ZombieState::DiggerComesUp, ZombieState::DiggerPauses, ZombieState::DiggerComesUpLate, ZombieState::RisesFromGrave, ZombieState::DancerRises) || zombie->turned) return false;
    return zombie->type != Z::Boss || IsOneOf(zombie->state, ZombieState::BossHeadDown, ZombieState::BossHeadRests, ZombieState::BossShoots);
}
REPLACE(0x546460, 0, Zombie_CanBeSlowed, esi)

bool Zombie_CanBeFrozen(Zombie* zombie) {
    if (!Zombie_CanBeSlowed(zombie)) return false;
    if (IsOneOf(zombie->state, ZombieState::PoleLeaps, ZombieState::DolphinDives, ZombieState::DolphinLeaps, ZombieState::SnorkelDives, ZombieState::ImpFlies, ZombieState::ImpLands, ZombieState::SledBreaks, ZombieState::BoxOpens, ZombieState::SquashRises, ZombieState::SquashFalls, ZombieState::SquashLies) || Zombie_IsFlying(zombie) || Zombie_IsBouncing(zombie)) return false;
    return zombie->type != Z::Bungee || zombie->state == ZombieState::BungeeWaits;
}
REPLACE(0x5464E0, 0, Zombie_CanBeFrozen, eax)

void Zombie_SlowDown(Zombie* zombie, bool longer) {
    if (!Zombie_CanBeSlowed(zombie)) return;
    if (zombie->slowed == 0) PlayVaried(zombie->app, kSoundCold);
    const int time = longer ? 2000 : 1000;
    if (zombie->slowed < time) zombie->slowed = time;
    Zombie_SetAnimationSpeed(zombie);
}
REPLACE_VOID(0x545430, 4, Zombie_SlowDown, eax, s0)

void Zombie_EndSlowDown(Zombie* zombie) {
    if (zombie->frozen > 0) Zombie_EndFreeze(zombie);
    if (zombie->slowed > 0) { zombie->slowed = 0; Zombie_SetAnimationSpeed(zombie); }
}
REPLACE_VOID(0x547630, 0, Zombie_EndSlowDown, eax)

// Also slows it; what is cold already or stands in water is frozen for a shorter time.
void Zombie_Freeze(Zombie* zombie) {
    constexpr int kBossSmoke = 75;
    const bool wasCold = zombie->slowed > 0 || zombie->frozen != 0;
    Zombie_SlowDown(zombie, true);
    if (!Zombie_CanBeFrozen(zombie)) return;
    zombie->frozen = zombie->inWater ? 300 : wasCold ? 300 + RandomBelow(101) : 400 + RandomBelow(201);
    Zombie_Release(zombie);
    FlyingStops(zombie, false);
    if (zombie->state == ZombieState::BossShoots) Board_StopEffects(zombie->board, kBossSmoke);
    Zombie_TakeDamage(zombie, 1, 20);
    Zombie_SetAnimationSpeed(zombie);
}
REPLACE_VOID(0x546E90, 0, Zombie_Freeze, eax)

void Zombie_EndFreeze(Zombie* zombie) {
    zombie->frozen = 0;
    FlyingStops(zombie, true);
    Zombie_SetAnimationSpeed(zombie);
    Zombie_StartLoop(zombie);
}
REPLACE_VOID(0x546E20, 0, Zombie_EndFreeze, eax)

// Butter on its head.
void Zombie_Hold(Zombie* zombie) {
    if (!zombie->hasHead || !Zombie_CanBeFrozen(zombie) || IsOneOf(zombie->type, Z::IceMachine, Z::Boss)) return;
    if (Zombie_IsPulledUnder(zombie) || Zombie_BobsledPosition(zombie) != -1 || Zombie_IsFlying(zombie)) return;
    zombie->held = 400;
    if (Zombie* other = zombie->board->zombies.Find(zombie->leader)) { other->leader = 0; zombie->leader = 0; }
    if (zombie->type == Z::Pogo) zombie->height = zombie->raised ? 30.0f : 0.0f;
    FlyingStops(zombie, false);
    if (HasPlantHead(zombie)) if (Animation* head = FindAnimation(*zombie->app, zombie->extraAnimation)) head->rate = 0;
    Zombie_SetAnimationSpeed(zombie);
    Zombie_Release(zombie);
}
REPLACE_VOID(0x5471B0, 0, Zombie_Hold, eax)

void Zombie_EndHold(Zombie* zombie) {
    FlyingStops(zombie, true);
    Animation* head = HasPlantHead(zombie) ? FindAnimation(*zombie->app, zombie->extraAnimation) : nullptr;
    if (head) {
        head->rate = 15;
        if (IsOneOf(zombie->type, Z::PeaHead, Z::GatlingHead)) {  // it may have been about to shoot
            int first, count;
            Reanim_SetTrackRange(head, "anim_shooting", &first, &count);
            if (head->firstFrame == first && head->frameCount == count) head->rate = zombie->type == Z::PeaHead ? 35.0f : 38.0f;
        }
    }
    Zombie_SetAnimationSpeed(zombie);
    Zombie_StartLoop(zombie);
}
REPLACE_VOID(0x547040, 0, Zombie_EndHold, eax)

void Zombie_StartLoop(Zombie* zombie) {
    if (zombie->loopSound) return;
    if (zombie->state == ZombieState::BoxWinds && zombie->hasHead) PlayVaried(zombie->app, kSoundJack);
    else if (zombie->state == ZombieState::DiggerTunnels) PlayVaried(zombie->app, kSoundDigging);
    else return;
    zombie->loopSound = true;
}
REPLACE_VOID(0x545250, 0, Zombie_StartLoop, esi)

// Ends its sounds; the dancers' only with the last of them.
void Zombie_Release(Zombie* zombie) {
    const auto dances = [](Zombie& z) { return z.hasHead && !Zombie_IsDying(&z) && Zombie_IsOnBoard(&z) && IsOneOf(z.type, Z::Dancer, Z::BackupDancer); };
    const auto anyDancer = [&] { for (Zombie& z : Each<Zombie>(zombie->app->board)) if (dances(z)) return true; return false; };
    if (IsOneOf(zombie->type, Z::Dancer, Z::BackupDancer) && !(zombie->app->board && anyDancer())) Sound_Release(zombie->app->sounds, kSoundDancer);
    if (!zombie->loopSound) return;
    zombie->loopSound = false;
    if (zombie->type == Z::JackInTheBox) Sound_Release(zombie->app->sounds, kSoundJack);
    else if (zombie->type == Z::Digger) Sound_Release(zombie->app->sounds, kSoundDigging);
}
REPLACE_VOID(0x545330, 4, Zombie_Release, s0)

// The balloon first, then shield, head item and body; what one of them can not take goes on to the next.
void Zombie_TakeDamage(Zombie* zombie, int flags, int damage) {
    enum { kPastShield = 1, kThroughShield = 2, kNoFlash = 8 };
    if (zombie->state == ZombieState::BoxOpens || Zombie_IsDying(zombie)) return;
    int left = damage;
    if (Zombie_IsFlying(zombie)) {
        if (!(flags & kNoFlash)) zombie->flash = 25;
        const int taken = zombie->balloonHealth < damage ? zombie->balloonHealth : damage;
        zombie->balloonHealth -= taken;
        left = damage - taken;
        if (zombie->balloonHealth == 0) Zombie_FlyingEnds(zombie, flags);
    }
    if (left > 0 && zombie->shield != ShieldKind::None && !(flags & kPastShield)) {
        left = Zombie_DamageShield(zombie, damage, flags);
        if (flags & kThroughShield) left = damage;
    }
    if (left > 0 && zombie->headItem != HeadItem::None) left = Zombie_DamageHeadItem(zombie, damage, flags);  // all of it, whatever the shield took
    if (left > 0) Zombie_DamageBody(zombie, left, flags);
}
REPLACE_VOID(0x5462A0, 4, Zombie_TakeDamage, ecx, eax, s0)
}  // namespace pvzre
