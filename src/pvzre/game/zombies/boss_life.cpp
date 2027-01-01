// The boss: how it is put together, its update, damage to see and its end (re/boss.md).
#include "game_data.h"
#include "game/zombies/zombie_originals.h"

namespace pvzre {
namespace {
inline int& g_soundBossExplosion = GameVariable<int>(0x72ECEC);
constexpr int kSmoke = 59, kSoundGroupHead = 90, kSoundStamp = 40;
}

void Boss_Construct(Zombie* boss) {
    constexpr struct { const char* parts; int group; } kLayers[] = {{"Boss_innerleg", 4}, {"Boss_outerleg", 5}, {"Boss_body2", 5}, {"Boss_innerarm", 6}, {"Boss_RV", 6}};
    constexpr int kDriver = 93, kAnimation = 2;  // kinds of animation and of attached thing
    Animation* body = SurelyBodyOf(boss);
    for (const auto& layer : kLayers) Reanim_SetGroupByPrefix(body, layer.parts, layer.group);
    Animation* driver = App_AddReanim(boss->app, 0, 0, 0, kDriver);
    StartPart(driver, "anim_idle", 18, 0);
    boss->extraAnimation = driver->id;
    AttachedPart* hanging = Attachment_Create(&TrackOf(body, "Boss_head2").attached, kAnimation, driver->id, 28, -84);
    driver->hanging = true;
    body->childOrder = 0;
    hanging->matrix[0] = hanging->matrix[4] = 1.2f;
    hanging->followsTrack = true;
}
REPLACE_VOID(0x54B350, 0, Boss_Construct, eax)

// Smoke from its head, a third cloud when little is left.
void Boss_ShowDamage(Zombie* boss, bool on) {
    constexpr const char* kHead = "Boss_head";
    Animation* body = BodyOf(boss);
    Attachment_EndParticlesOfKind(&TrackOf(body, kHead).attached, kSmoke);
    if (!on) return;
    const auto smoke = [&] { return Effects_AddParticles(boss->app->effects->particles, 0, 0, 0, kSmoke); };
    const auto hang = [&](Particles* p, float x, float y) {
        if (!p) return;
        AttachedPart* h = Reanim_AttachParticles(body, kHead, p, x, y);
        h->followsTrack = h->keepsColour = true;
    };
    Particles* first = smoke();
    Particles* second = smoke();
    hang(first, 120, 30);
    hang(second, 205, 58);
    if (boss->health < boss->fullHealth / 10) hang(smoke(), 193, 27);
}
REPLACE_VOID(0x54B660, 8, Boss_ShowDamage, s0, s1)

// The music fades, every other zombie falls.
void Boss_Defeated(Zombie* boss) {
    constexpr int kFade = 200;
    if (IsOnlyShown(*boss)) return;
    if (Animation* ball = FindAnimation(*boss->app, boss->ballAnimation)) { Reanim_Free(ball); boss->ballAnimation = 0; }
    Music* music = boss->app->music;
    if (music->tune != -1) music->fadeLeft = music->fadeLength = kFade;
    for (Zombie& z : Each<Zombie>(boss->board)) {
        if (&z == boss || z.gone || IsDying(z)) continue;
        Zombie_Remove(&z);
        Zombie_DropLoot(&z);
    }
    if (boss->frozen > 0) Zombie_EndFreeze(boss);
    if (boss->slowed > 0) { boss->slowed = 0; Zombie_SetAnimationSpeed(boss); }
}
REPLACE_VOID(0x54B230, 0, Boss_Defeated, ecx)

void Boss_StartDefeat(Zombie* boss) {
    constexpr int kExplosion = 80, kSoundDefeat = 91;
    boss->state = ZombieState::BossHeadLeaves;
    Zombie_PlayTrack(boss, "anim_head_leave", 3, 0, 24);
    Effects_AddParticles(boss->app->effects->particles, 700, 150, 400000, kExplosion);
    PlaySample(boss->app, g_soundBossExplosion);
    PlayVaried(boss->app, kSoundDefeat);
    Boss_Defeated(boss);
}
REPLACE_VOID(0x54AB40, 0, Boss_StartDefeat, eax)

void Zombie_UpdateType25(Zombie* zombie) {
    enum { kEnters = 78, kWaits, kSpawns, kStamps, kSendsBungees, kBungeesWork, kBungeesLeave, kThrowsVan, kHeadComes, kHeadDown, kHeadRests, kShoots, kHeadLeaves };
    Animation* a = BodyOf(zombie);
    if (zombie->app->state == AppState::Intro) {
        if (!Reanim_PassedTime(a, 0.24f) && !Reanim_PassedTime(a, 0.79f)) return;
        PlayVaried(zombie->app, kSoundStamp);
        ShakeBoard(zombie->board, 1, 4);
        return;
    }
    Animation* driver = SurelyAnimation(zombie->app, zombie->extraAnimation);
    Boss_RollBall(zombie);
    if (zombie->frozen != 0) driver->rate = 0;
    else {
        for (int* time : {&zombie->count, &zombie->bungeesIn, &zombie->stampIn, &zombie->headDownIn}) if (*time > 0) --*time;
        if (zombie->slowed > 0) driver->rate = 6;
        else if (driver->rate == 0) driver->rate = 12;
    }
    const auto waitWhenDone = [&] { if (a->loops > 0) Boss_StartWaiting(zombie); };
    switch (zombie->state) {
        case ZombieState::BossEnters: Boss_StartWaiting(zombie); break;
        case ZombieState::BossWaits: {
            if (zombie->health == 1) { Zombie_PlayDeath(zombie, 0); return; }
            if (zombie->stateTime > 0) return;
            const int stage = Zombie_BodyStage(zombie);
            if (stage != zombie->stage) {
                zombie->stage = stage;
                if (stage == 1) Boss_StartBungees(zombie); else Boss_StartVan(zombie);
            } else if (zombie->stampIn == 0) {
                Boss_Stomp(zombie);
            } else if (zombie->bungeesIn == 0) {
                if (RandomBelow(zombie->app->mode == Mode::Adventure ? 4 : 2) == 0) {
                    zombie->bungeesIn = RandomBelow(1001) + 4000;
                    Boss_StartVan(zombie);
                } else Boss_StartBungees(zombie);
            } else if (zombie->headDownIn == 0) Boss_HeadEnter(zombie);
            else if (zombie->count == 0) Boss_StartSpawn(zombie);
            else zombie->stateTime = RandomBelow(101) + 100;
            break;
        }
        case ZombieState::BossSpawns: if (Reanim_PassedTime(a, 0.6f)) Boss_AddZombieOnRow(zombie); waitWhenDone(); break;
        case ZombieState::BossStamps: if (Reanim_PassedTime(a, zombie->targetRow >= 2 ? 0.55f : 0.5f)) Boss_StompHits(zombie); waitWhenDone(); break;
        case ZombieState::BossSendsBungees: if (Reanim_PassedTime(a, 0.4f)) Boss_AddBungee(zombie); break;
        case ZombieState::BossBungeesWork: if (Boss_BungeesGone(zombie)) Boss_BungeesLeave(zombie); break;
        case ZombieState::BossBungeesLeave: waitWhenDone(); break;
        case ZombieState::BossThrowsVan: if (Reanim_PassedTime(a, 0.65f)) Boss_VanHits(zombie); waitWhenDone(); break;
        case ZombieState::BossHeadComes:
            if (Zombie_BodyStage(zombie) == 2 && Reanim_PassedTime(a, 0.37f)) Boss_ShowDamage(zombie, true);
            if (Reanim_PassedTime(a, 0.55f)) App_PlaySoundGroup(zombie->app, kSoundGroupHead);
            if (a->loops <= 0) return;
            zombie->state = ZombieState::BossHeadDown;
            Zombie_PlayTrack(zombie, "anim_head_idle", 0, 0, 12);
            zombie->stateTime = 500;
            break;
        case ZombieState::BossHeadDown:
            if (zombie->health == 1) Boss_StartDefeat(zombie);
            else if (zombie->stateTime == 0) Boss_ShootHead(zombie);
            break;
        case ZombieState::BossShoots:
            if (Reanim_PassedTime(a, 0.37f)) Boss_BreathEffect(zombie);
            if (Reanim_PassedTime(a, 0.42f)) Boss_MakeBall(zombie);
            if (a->loops <= 0) return;
            Reanim_PlayAndStart(FindAnimation(*zombie->app, zombie->extraAnimation), "anim_idle", 0, 20, 18);
            zombie->state = ZombieState::BossHeadRests;
            Zombie_PlayTrack(zombie, "anim_head_idle", 0, 0, 12);
            zombie->stateTime = 300;
            break;
        case ZombieState::BossHeadRests:
            if (zombie->health == 1) { Boss_StartDefeat(zombie); return; }
            if (zombie->stateTime != 0) return;
            zombie->state = ZombieState::BossHeadLeaves;
            Zombie_PlayTrack(zombie, "anim_head_leave", 3, 0, 12);
            break;
        case ZombieState::BossHeadLeaves:
            if (Reanim_PassedTime(a, 0.23f)) { zombie->slowed = 0; Zombie_SetAnimationSpeed(zombie); }
            if (Reanim_PassedTime(a, 0.48f) || Reanim_PassedTime(a, 0.8f)) App_PlaySoundGroup(zombie->app, kSoundStamp);
            if (a->loops <= 0) return;
            Boss_ShowDamage(zombie, false);
            Boss_StartWaiting(zombie);
            break;
        default: break;
    }
}
REPLACE_VOID(0x54AC10, 0, Zombie_UpdateType25, eax)
}  // namespace pvzre
