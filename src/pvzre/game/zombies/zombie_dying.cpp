// Zombies: how they end - falling, burnt, run over -, what they leave behind and what is taken away with them (re/zombie_life.md, re/level_end.md).
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
enum { kSoundExplosion = 23, kSoundThud = 28, kSoundGiantThud = 40, kSoundBossBlast = 45, kSoundGroupCoin = 4, kSoundGroupGiantDies = 91 };
enum { kFire = 58, kSmoke = 59 };  // particles that hang on it
bool ActsDead(const Zombie* z) { return IsOneOf(z->state, ZombieState::Dying, ZombieState::Burnt, ZombieState::Mown); }
void Forget(const App* app, std::uint32_t id) { if (Animation* a = FindAnimation(*app, id)) Reanim_Free(a); }
void Thaw(Zombie* z) {
    if (z->frozen > 0) Zombie_EndFreeze(z);
    if (z->held > 0) z->held = 0;
}
// The squash on the shoulders goes when it has jumped already.
void ForgetUsedSquash(Zombie* z) {
    if (z->type != Z::SquashHead || z->hasHead) return;
    App_FreeReanim(z->app, z->extraAnimation);
    z->extraAnimation = 0;
}
}

// Hangs particles on it, at a spot seen from its place; no more than 16 things hang on one.
Particles* Zombie_AttachParticles(Zombie* zombie, int x, int y, int kind) {
    if (zombie->gone) return nullptr;
    const Attachment* have = g_effects->attachments->Find(zombie->attached);
    if (have && have->count >= 16) return nullptr;
    Particles* p = App_AddParticles(zombie->app, static_cast<float>(zombie->place.x + x), static_cast<float>(zombie->place.y + y), 0, kind);
    if (p) Attachment_AddParticles(&zombie->attached, p, static_cast<float>(x), static_cast<float>(y));
    return p;
}
REPLACE(0x546CC0, 12, Zombie_AttachParticles, eax, s0, s1, s2)

Animation* Zombie_AttachReanim(Zombie* zombie, int kind, int x, int y) {
    constexpr int kIsAnimation = 2;
    if (zombie->gone) return nullptr;
    Animation* a = App_AddReanim(zombie->app, static_cast<float>(zombie->place.x + x), static_cast<float>(zombie->place.y + y), 0, kind);
    if (a) {
        Attachment_Create(&zombie->attached, kIsAnimation, a->id, static_cast<float>(x), static_cast<float>(y));
        a->hanging = true;
    }
    return a;
}
REPLACE(0x546D90, 8, Zombie_AttachReanim, esi, edx, s0, s1)

// Where a part of its animation is on the screen now.
void Zombie_TrackPosition(Zombie* zombie, const char* track, float* x, float* y) {
    Animation* a = BodyOf(zombie);
    if (!a) { *x = zombie->x; *y = zombie->y; return; }
    float matrix[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Reanim_TrackPictureMatrix(a, Reanim_TrackNumber(a, track), matrix);
    *x = zombie->x + matrix[2];
    *y = zombie->y + matrix[5];
}
REPLACE_VOID(0x549170, 12, Zombie_TrackPosition, esi, s0, s1, s2)

namespace {
// How fast the fall is played.
float DeathRate(Zombie* z) {
    switch (z->type) {
        case Z::Football: return 24;
        case Z::Giant: case Z::RedEyedGiant: App_PlaySoundGroup(z->app, kSoundGroupGiantDies); return 14;
        case Z::Snorkel: case Z::Yeti: return 14;
        case Z::Digger: return 18;
        case Z::Boss:
            Boss_Defeated(z);
            Reanim_PlayAndStart(SurelyAnimation(z->app, z->extraAnimation), "anim_death", 3, 20, 18);
            return 18;
        default: return Random_Between(24, 30);
    }
}
}

void Zombie_PlayDeath(Zombie* zombie, int flags) {
    if (ActsDead(zombie)) return;
    Animation* a = BodyOf(zombie);
    if (!a || !Reanim_HasTrack(a, "anim_death") || (zombie->type == Z::DolphinRider && zombie->state != ZombieState::DolphinSwims) || IsOneOf(zombie->state, ZombieState::SnorkelDives, ZombieState::SnorkelWalks)) {
        Zombie_Remove(zombie);
        return;
    }
    if (zombie->frozen > 0) { Zombie_AttachParticles(zombie, 75, 106, kFire); zombie->frozen = 0; }
    if (zombie->held > 0) zombie->held = 0;
    if (zombie->garlic) { Zombie_ShowGarlicFace(zombie, false); zombie->garlic = false; zombie->garlicTime = 0; }
    if (flags & kNothingFlies && zombie->type != Z::Boss && !IsGiant(zombie->type)) { Zombie_Remove(zombie); return; }
    if (zombie->type == Z::Pogo) zombie->height = 0;
    Attachment_FreeKind115(&zombie->attached);
    Zombie_StopEating(zombie);
    if (zombie->shield != ShieldKind::None) Zombie_DropShield(zombie, kPastShield);
    ForgetUsedSquash(zombie);
    zombie->speed = 0;
    zombie->state = ZombieState::Dying;
    if (zombie->heightKind == HeightKind::Swims) { Zombie_PlayTrack(zombie, "anim_aquarium_death", 3, 20, 14); return; }
    if (zombie->heightKind == HeightKind::OnLadder) zombie->heightKind = HeightKind::Falls;

    float rate = DeathRate(zombie);
    const char* track = "anim_death";
    const int chance = RandomBelow(100);
    const bool longAllowed = (zombie->app->player && zombie->app->player->finished > 0) || zombie->board->level > 5;
    if (zombie->inWater && Reanim_HasTrack(a, "anim_waterdeath")) {
        track = "anim_waterdeath";
        Zombie_ShowWater(zombie, "Zombie_duckytube", false);
    } else if (chance == 99 && Reanim_HasTrack(a, "anim_superlongdeath") && longAllowed && zombie->slowed == 0 && Board_CountZombies(zombie->board) <= 5) {
        track = "anim_superlongdeath";
        rate = 14;
    } else if (chance > 50 && Reanim_HasTrack(a, "anim_death2")) {
        track = "anim_death2";
    }
    Zombie_PlayTrack(zombie, track, 3, 20, rate);
    Zombie_HideTrack(zombie, "anim_tongue", -1);
}
REPLACE_VOID(0x547D70, 4, Zombie_PlayDeath, eax, s0)

// A lawn mower: most are pressed flat, large and special ones burst.
void Zombie_MowDown(Zombie* zombie) {
    if (zombie->gone || zombie->state == ZombieState::Mown || zombie->type == Z::Boss) return;
    if (zombie->type == Z::Catapult) {
        ParticlesNear(zombie, 80, 60, 65);
        PlayVaried(zombie->app, kSoundExplosion);
        Zombie_DieWithLoot(zombie);
        return;
    }
    if (zombie->type == Z::IceMachine) {
        ParticlesNear(zombie, 80, 60, 63);
        App_PlaySoundGroup(zombie->app, kSoundExplosion);
        Zombie_DieWithLoot(zombie);
        return;
    }
    if (IsOneOf(zombie->state, ZombieState::Dying, ZombieState::PoleLeaps, ZombieState::RisesFromGrave, ZombieState::DancerRises, ZombieState::SnorkelDives, ZombieState::Burnt) || IsOneOf(zombie->type, Z::Giant, Z::RedEyedGiant, Z::Bungee, Z::Digger, Z::Imp, Z::Yeti, Z::DolphinRider)
        || Zombie_BobsledPosition(zombie) != -1 || Zombie_IsFlying(zombie) || zombie->inWater) {
        constexpr int kCloud = 67, kPuff = 66;
        Reanim_SetPart(App_AddReanim(zombie->app, static_cast<float>(zombie->x - 73.0), static_cast<float>(zombie->y - 56.0), zombie->drawOrder + 2, kCloud), "anim_puff");
        ParticlesNear(zombie, 110, 0, kPuff);
        if (zombie->board->rowKinds[zombie->row] != RowKind::Water) {
            Zombie_DropHead(zombie, 0);
            Zombie_DropArm(zombie, 0);
            Zombie_DropHeadItem(zombie, 0);
            Zombie_DropShield(zombie, 0);
        }
        Zombie_DieWithLoot(zombie);
        return;
    }
    Thaw(zombie);
    Zombie_DropShield(zombie, 0);
    Zombie_DropHeadItem(zombie, 0);
    switch (zombie->type) {
        case Z::Flag: case Z::OwnFace: Zombie_HideArms(zombie); break;
        case Z::PoleVaulter: Zombie_HidePole(zombie); break;
        case Z::Newspaper: case Z::Balloon: Zombie_DropHead(zombie, 0); break;
        case Z::Pogo: Zombie_DropHead(zombie, 0); zombie->height = 0; break;
        default: break;
    }
    constexpr int kFlat = 94;
    Animation* a = App_AddReanim(zombie->app, 0, 0, zombie->drawOrder, kFlat);
    a->rate = 8;
    a->hanging = false;
    a->loop = 3;
    zombie->mownAnimation = a->id;
    zombie->state = ZombieState::Mown;
    Zombie_DropLoot(zombie);
}
REPLACE_VOID(0x5472C0, 0, Zombie_MowDown, eax)

namespace {
// Its ashes, in its own size and direction.
void LeaveAshes(Zombie* z) {
    enum { kOrdinary = 36, kImp, kDigger, kIceMachine, kCatapult, kGiant };  // animations
    float x = static_cast<float>(z->x + 22.0), y = static_cast<float>(z->y - 10.0);
    int kind = kOrdinary;
    const auto move = [&](Real dx, Real dy) { x = static_cast<float>(x + dx); y = static_cast<float>(y + dy); };
    switch (z->type) {
        case Z::Balloon: move(0, 31); break;
        case Z::Imp: move(-6, 0); kind = kImp; break;
        case Z::Digger: if (Zombie_WalksRight(z)) move(14, 0); kind = kDigger; break;
        case Z::IceMachine: move(61, -16); kind = kIceMachine; break;
        case Z::Catapult: move(-36, -20); kind = kCatapult; break;
        case Z::Giant: case Z::RedEyedGiant: move(-15, -10); kind = kGiant; break;
        default: break;
    }
    Animation* a = App_AddReanim(z->app, x, y, z->drawOrder, kind);
    a->rate = static_cast<float>(Real(Random_Between(0.9f, 1.1f)) * a->rate);
    if (z->state == ZombieState::DiggerWithoutAxe) Reanim_SetPart(a, "anim_crumble_noaxe");
    else if (z->type == Z::Digger) Reanim_SetPart(a, "anim_crumble");
    else if (IsGiant(z->type) && !z->facesRight) {  // it has thrown the small one
        TrackOf(a, "impblink").picture = PictureOf(PictureName::Blank);
        TrackOf(a, "imphead").picture = PictureOf(PictureName::Blank);
    }
    if (z->type == Z::Dancer || z->type == Z::BackupDancer) z->size = 1;
    if (z->size != 1) {
        a->scaleX = a->scaleY = z->size;
        a->moveX = static_cast<float>(20.0_r - z->size * 20.0_r + a->moveX);
        a->moveY = static_cast<float>(120.0_r - z->size * 120.0_r + a->moveY);
    }
    if (Zombie_WalksRight(z)) {
        a->scaleX = -z->size;
        a->scaleY = z->size;
        a->moveX = static_cast<float>(z->size * 60.0_r + a->moveX);
    }
}
// Black and still for a while.
void StandCharred(Zombie* z) {
    z->rate = 0;
    Zombie_SetSpeedOfAnimation(z, 0);
    if (Animation* extra = FindAnimation(*z->app, z->extraAnimation)) extra->rate = 0;
    z->state = ZombieState::Burnt;
    z->stateTime = 300;
    z->flash = 0;
    Zombie_DropLoot(z);
    if (z->type == Z::Balloon) if (Animation* propeller = Attachment_FirstReanim(&TrackOf(SurelyBodyOf(z), "hat").attached)) propeller->rate = 0;
}
}

// 1800 of damage, and an end of its own for those that do not survive it.
void Zombie_Burn(Zombie* zombie) {
    constexpr int kDamage = 1800;
    if (zombie->gone || zombie->state == ZombieState::Burnt) return;
    if (zombie->health >= kDamage || zombie->type == Z::Boss) { Zombie_TakeDamage(zombie, kThroughShield | kNothingFlies, kDamage); return; }
    ForgetUsedSquash(zombie);
    Thaw(zombie);
    Attachment_EndParticlesOfKind(&zombie->attached, kSmoke);
    Zombie_DropCarriedPlant(zombie);
    if (IsOneOf(zombie->state, ZombieState::Dying, ZombieState::Mown, ZombieState::PoleLeaps, ZombieState::ImpFlies, ZombieState::RisesFromGrave, ZombieState::DancerRises, ZombieState::DolphinDives, ZombieState::DolphinLeaps, ZombieState::DolphinRides, ZombieState::SnorkelDives, ZombieState::DiggerTunnels, ZombieState::DiggerComesUp, ZombieState::DiggerPauses, ZombieState::DiggerComesUpLate) || zombie->inWater) {
        Zombie_DieWithLoot(zombie);
    } else if (zombie->type == Z::Bungee || zombie->type == Z::Yeti || HasPlantHead(zombie) || Zombie_BobsledPosition(zombie) != -1 || Zombie_IsFlying(zombie) || !zombie->hasHead) {
        StandCharred(zombie);
    } else {
        LeaveAshes(zombie);
        Zombie_DieWithLoot(zombie);
    }
    if (zombie->type == Z::BobsledTeam) Zombie_BurnBobsledTeam(zombie);
}
REPLACE_VOID(0x547660, 0, Zombie_Burn, ecx)

// Pressed flat: over when that animation is.
void Zombie_UpdateState3(Zombie* zombie) {
    const Animation* a = FindAnimation(*zombie->app, zombie->mownAnimation);
    if (a && a->loops <= 0) return;
    Zombie_DropHead(zombie, 0);
    Zombie_DropArm(zombie, 0);
    Zombie_Remove(zombie);
    Zombie_DropLoot(zombie);
}
REPLACE_VOID(0x548A50, 0, Zombie_UpdateState3, eax)

namespace {
// The moment of the fall when the body meets the ground; 0 for those that do not fall.
float ThudOf(Zombie* z, Animation* a) {
    if (z->inWater) return 0;
    switch (z->type) {
        case Z::PoleVaulter: case Z::Balloon: case Z::Yeti: return 0.68f;
        case Z::Football: return 0.52f;
        case Z::Newspaper: return 0.63f;
        case Z::Dancer: case Z::BackupDancer: return 0.76f;
        case Z::BobsledTeam: return 0.81f;
        case Z::JackInTheBox: return 0.64f;
        case Z::Digger: return 0.85f;
        case Z::Pogo: return 0.84f;
        case Z::Ladder: return 0.62f;
        case Z::Giant: case Z::RedEyedGiant: return 0.86f;
        case Z::Ordinary: case Z::Flag: case Z::OwnFace: case Z::Cone: case Z::Bucket: case Z::ScreenDoor: case Z::DuckyTube:
        case Z::PeaHead: case Z::NutHead: case Z::TallNutHead: case Z::JalapenoHead: case Z::GatlingHead: case Z::SquashHead:
            return Reanim_ShowsTrack(a, "anim_superlongdeath") ? 0.788f : Reanim_ShowsTrack(a, "anim_death2") ? 0.71f : 0.77f;
        default: return 0;  // vehicles, those in the water or the air, the small one
    }
}

void UpdateBossDeath(Zombie* z, Animation* a) {
    constexpr float kBlasts[] = {0.1f, 0.12f, 0.15f, 0.19f, 0.2f, 0.26f, 0.3f, 0.4f, 0.42f, 0.5f, 0.58f, 0.61f, 0.71f};
    for (const float at : kBlasts) {
        if (!Reanim_PassedTime(a, at)) continue;
        const float x = static_cast<float>(RandomFloatBelow(150) + 600.0), y = static_cast<float>(RandomFloatBelow(250) + 50.0);
        App_AddParticles(z->app, x, y, 400000, 80);
        PlayVaried(z->app, kSoundBossBlast);
        break;
    }
    Animation* flag = FindAnimation(*z->app, z->extraAnimation);
    if (Reanim_PassedTime(a, 0.93f)) {
        ShakeBoard(z->board, 1, 2);
        PlayVaried(z->app, kSoundBossBlast);
        PlayVaried(z->app, kSoundGiantThud);
    }
    if (Reanim_PassedTime(a, 0.99f)) Reanim_PlayAndStart(flag, "anim_flag", 3, 20, 30);
    if (Reanim_ShowsTrack(flag, "anim_flag") && flag->loops > 0) Reanim_PlayAndStart(flag, "anim_flag_loop", 0, 20, 17);
    if (a->loops > 0) Zombie_DropLoot(z);
}
}

void Zombie_UpdateDying(Zombie* zombie) {
    Animation* a = BodyOf(zombie);
    if (!a) { Zombie_Remove(zombie); return; }
    if (zombie->heightKind == HeightKind::Falls) Zombie_UpdateFallingBodies(zombie);
    if (IsGiant(zombie->type)) {
        if (Reanim_PassedTime(a, 0.89f)) ShakeBoard(zombie->board, 0, 3);
        else if (Reanim_PassedTime(a, 0.98f)) ShakeBoard(zombie->board, 0, 1);
    }
    const float thud = ThudOf(zombie, a);
    if (thud != 0 && Reanim_PassedTime(a, thud)) {
        PlayVaried(zombie->app, kSoundThud);
        if (IsGiant(zombie->type)) PlayVaried(zombie->app, kSoundGiantThud);
        if (zombie->board->flowers) Zombie_DropFlowers(zombie);
    }
    if (zombie->type == Z::Boss) UpdateBossDeath(zombie, a);
    if (zombie->type == Z::IceMachine && zombie->stateTime > 0) {
        if (--zombie->stateTime != 0) return;
        ParticlesNear(zombie, 80, 60, Reanim_Wheelie2Shown(BodyOf(zombie)) ? 64 : 63);
        Zombie_DieWithLoot(zombie);
        PlayVaried(zombie->app, kSoundExplosion);
        return;
    }
    if (zombie->type == Z::Catapult) {
        if (--zombie->stateTime != 0) return;
        ParticlesNear(zombie, 80, 60, 65);
        Zombie_Remove(zombie);
        Zombie_DropLoot(zombie);
        PlayVaried(zombie->app, kSoundExplosion);
        return;
    }
    if (zombie->fade == -1 && a->loops > 0 && zombie->type != Z::Boss) zombie->fade = zombie->inWater ? 10 : 100;
}
REPLACE_VOID(0x5481E0, 0, Zombie_UpdateDying, eax)

namespace {
// The kind of thing that the last zombie of a level leaves; 0 for nothing, because the level goes on.
CoinKind PrizeOf(Zombie* z, int x, int y) {
    App& app = *z->app;
    Board* board = z->board;
    if (IsVaseLevel(app) && !VaseBreaker_LastRound(board)) {
        const int atY = Whole(z->y), atX = Whole(z->x + 75.0_r);
        Challenge_RoundPresent(board->challenge, Board_PixelToColumnMin0(board, atX, atY), z->row);
        return CoinKind::None;
    }
    const int level = board->level;
    if (app.mode == Mode::Adventure && level <= 50) {
        const bool again = app.player && app.player->finished > 0;
        switch (level) {
            case 9: case 19: case 29: case 39: case 49: return CoinKind::PrizeNote;
            case 50: return again ? CoinKind::PrizeMoneyBag : CoinKind::PrizeSilverFlower;
            case 4: return again ? CoinKind::PrizeMoneyBag : CoinKind::PrizeShovel;
            case 14: return again ? CoinKind::PrizeMoneyBag : CoinKind::PrizeAlmanac;
            case 24: return again ? CoinKind::PrizeMoneyBag : CoinKind::PrizeKeys;
            case 34: return again ? CoinKind::PrizeMoneyBag : CoinKind::PrizeTaco;
            case 44: return again ? CoinKind::PrizeMoneyBag : CoinKind::PrizeCan;
            default: return again ? CoinKind::PrizeMoneyBag : CoinKind::PrizePacket;
        }
    }
    if (Board_SurvivalGoesOn(board)) { Board_LevelWon(board); return CoinKind::None; }
    if (Board_LastStandGoesOn(board)) {
        Board_LevelWon(board);
        App_PlaySoundGroup(&app, kSoundGroupCoin);
        for (int i = 0; i < 10; ++i) Board_AddCoin(board, x + 5 * i, y, CoinKind::Sun, 3);
        return CoinKind::None;
    }
    if (app.mode == Mode::Adventure || App_ModeWon(&app, app.mode)) return CoinKind::PrizeMoneyBag;
    return App_TrophiesMissing(&app) == 1 ? CoinKind::PrizeGoldFlower : CoinKind::PrizeTrophy;
}
}

// Whether this was the last one that the level was waiting for.
bool Zombie_DropFinalReward(Zombie* zombie) {
    Board* board = zombie->board;
    App& app = *zombie->app;
    if (IsOnlyShown(*zombie) || Board_IsEnding(board) || board->finished || zombie->lootDropped) return false;
    if (IsBossLevel(app)) {
        if (zombie->type != Z::Boss) return false;
    } else if (IsVaseLevel(app)) {
        if (!VaseBreaker_AllDone(board->challenge)) return false;
    } else if (WavesGoOn(app) || board->wavesStarted < board->waves || Board_EnemyWithHeadLeft(board)) {
        return false;
    }
    if (IsHammerLevel(app) && board->nextWaveIn > 0) return false;
    board->won = true;
    app.levelEnded = 1;
    Rect box;
    Zombie_HitBox(&box, zombie);
    const int x = box.x + box.width / 2, y = box.y + box.height / 2;
    if (!Board_SurvivalGoesOn(board)) Board_RemoveAllOtherZombies(board);
    if (const CoinKind prize = PrizeOf(zombie, x, y); prize != CoinKind::None) {
        App_PlaySoundGroup(&app, kSoundGroupCoin);
        Board_AddCoin(board, x, y, prize, zombie->type == Z::Boss ? 6 : 3);
    }
    zombie->lootDropped = true;
    return true;
}
REPLACE(0x544900, 4, Zombie_DropFinalReward, s0)

void Zombie_DropLoot(Zombie* zombie) {
    if (IsOnlyShown(*zombie)) return;
    g_zombiesMet[static_cast<int>(zombie->type)] = true;
    if (zombie->type == Z::Yeti) zombie->board->yetiSeen = true;
    Zombie_DropFinalReward(zombie);
    if (zombie->lootDropped || Board_IsEnding(zombie->board) || !Board_MowersPay(zombie->board)) return;
    zombie->lootDropped = true;
    const int chance = g_zombieRows[static_cast<int>(zombie->type)].points;
    if (IsSmallZombieLevel(*zombie->app) && RandomBelow(4) != 0) return;
    if (zombie->app->mode == Mode::Aquarium || IsZombiePuzzle(*zombie->app)) return;
    Rect box;
    Zombie_HitBox(&box, zombie);
    const int x = box.x + box.width / 2, y = box.y + box.height / 4;
    if (zombie->type != Z::Yeti) { Board_DropReward(zombie->board, x, y, chance); return; }
    App_PlaySoundGroup(zombie->app, kSoundGroupCoin);
    for (int i = 0; i < 4; ++i) Board_AddCoin(zombie->board, x - 20 - 10 * i, y, CoinKind::Diamond, 3);
}
REPLACE_VOID(0x544C20, 0, Zombie_DropLoot, eax)

// Away at once, with all that hangs on it.
void Zombie_Remove(Zombie* zombie) {
    Zombie_Release(zombie);
    if (zombie->attached) {
        Attachment* attached = g_effects->attachments->Find(zombie->attached);
        zombie->attached = 0;
        if (attached) Attachment_Free(attached);
    }
    Forget(zombie->app, zombie->animation);
    Forget(zombie->app, zombie->mownAnimation);
    Forget(zombie->app, zombie->extraAnimation);
    Forget(zombie->app, zombie->secondAnimation);
    zombie->gone = true;
    Zombie_DropFinalReward(zombie);
    if (zombie->type == Z::BobsledTeam) Zombie_RemoveBobsledTeam(zombie);
    if (zombie->type == Z::Bungee) Zombie_RemoveCarried(zombie);
    if (zombie->type == Z::Boss) Boss_Defeated(zombie);
}
REPLACE_VOID(0x544FB0, 0, Zombie_Remove, ecx)

// With a typed word: flowers where it falls.
void Zombie_DropFlowers(Zombie* zombie) {
    if (Zombie_WalksRight(zombie) || zombie->board->rowKinds[zombie->row] == RowKind::Water) return;
    if (IsOneOf(zombie->type, Z::BobsledTeam, Z::IceMachine, Z::Catapult) || Board_HasRoof(zombie->board)) return;
    Real x = 20, y = 100;
    if (IsOneOf(zombie->type, Z::Football, Z::Dancer, Z::BackupDancer)) x = 180;
    if (zombie->type == Z::Pogo) y = 120;
    if (zombie->type == Z::Balloon) { x += 110; y += 30; }
    if (Board_IsPlainNight(zombie->board)) y += 15;
    App_AddParticles(zombie->app, static_cast<float>(zombie->place.x + x), static_cast<float>(zombie->place.y + y), RowOrder(zombie->row, 301005), 99);
}
REPLACE_VOID(0x5480D0, 0, Zombie_DropFlowers, esi)

// Door, paper or ladder are drawn on their own, with the arm that holds them.
void Zombie_ShowShield(Zombie* zombie) {
    Animation* a = SurelyBodyOf(zombie);
    switch (zombie->shield) {
        case ShieldKind::Door:
            Zombie_RestoreArm(zombie, true);
            if (Animation* same = BodyOf(zombie)) Reanim_SetGroupByPrefix(same, "Zombie_outerarm_screendoor", 3);
            Reanim_SetTrackGroup(a, "anim_screendoor", 1);
            break;
        case ShieldKind::Newspaper:
            Zombie_HideTrack(zombie, "Zombie_paper_hands", 3);
            Reanim_SetTrackGroup(a, "Zombie_paper_paper", 1);
            break;
        case ShieldKind::Ladder:
            Zombie_HideTrack(zombie, "Zombie_outerarm", 3);
            Reanim_SetTrackGroup(a, "Zombie_ladder_1", 1);
            break;
        default: break;
    }
}
REPLACE_VOID(0x547B00, 0, Zombie_ShowShield, eax)
}  // namespace pvzre
