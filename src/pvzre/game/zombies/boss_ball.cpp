// The boss: its head and the ball of fire or ice (re/boss.md, re/objects_life.md).
#include <cmath>
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
namespace {
constexpr int kInFrontOfAll = 400000, kGlows = 7;  // drawing order; a group of tracks
constexpr int kFireTrail = 79, kIceTrail = 78, kSoundMoves = 89;
Animation* BallOf(const Zombie* boss) { return FindAnimation(*boss->app, boss->ballAnimation); }
// The rest of its body, which has an animation of its own.
void DriverPlays(const Zombie* boss, const char* part, float rate) {
    Animation* driver = FindAnimation(*boss->app, boss->extraAnimation);
    Reanim_PlayTrack(driver, 20);
    StartPart(driver, part, rate, 0);
}
void EndBall(Zombie* boss, Animation* ball) { Reanim_Free(ball); boss->ballAnimation = 0; }
Particles* AddParticles(const Zombie* z, float x, float y, int order, int kind) { return Effects_AddParticles(z->app->effects->particles, x, y, order, kind); }
}

void Boss_ShootHead(Zombie* boss) {
    static constexpr const char* kParts[] = {"anim_head_attack_1", "anim_head_attack_2", "anim_head_attack_3", "anim_head_attack_4", "anim_head_attack_5"};
    constexpr int kShoots = 89;
    if (Animation* old = BallOf(boss)) EndBall(boss, old);
    boss->state = kShoots;
    boss->ballRow = RandomBelow(5);
    boss->ballIsFire = RandomBelow(2) == 0;
    Zombie_PlayTrack(boss, kParts[boss->ballRow], 3, 20, 12);
    Animation* a = SurelyBodyOf(boss);
    TrackOf(a, "Boss_eyeglow_red").picture = boss->ballIsFire ? nullptr : PictureOf(Picture::BossEyeglowBlue);
    TrackOf(a, "Boss_mouthglow_red").picture = boss->ballIsFire ? nullptr : PictureOf(Picture::BossMouthglowBlue);
    DriverPlays(boss, "anim_drive", 36);
}
REPLACE_VOID(0x549FA0, 0, Boss_ShootHead, eax)

void Boss_MeltIceBall(Zombie* boss) {
    constexpr int kMelts = 77;
    Animation* ball = BallOf(boss);
    if (!ball || boss->ballIsFire) return;
    AddParticles(boss, static_cast<float>(ball->moveX + 80.0), static_cast<float>(ball->moveY + 80.0), kInFrontOfAll, kMelts);
    EndBall(boss, ball);
    Board_StopEffects(boss->board, kIceTrail);
}
REPLACE_VOID(0x54A1A0, 0, Boss_MeltIceBall, eax)

// Six clouds in a circle.
void Boss_PutOutFireBall(Zombie* boss) {
    constexpr int kCloud = 34, kClouds = 6;
    constexpr double kFullCircle = 6.2831854820251465, kQuarter = 1.5707963705062866;
    Animation* ball = BallOf(boss);
    if (!ball || !boss->ballIsFire) return;
    const float x = static_cast<float>(ball->moveX + 80.0), y = static_cast<float>(ball->moveY + 40.0);
    for (int i = 0; i < kClouds; ++i) {
        const float angle = static_cast<float>(i * kFullCircle / 6.0 + kQuarter);
        const float right = static_cast<float>(std::sin(static_cast<double>(angle))), down = static_cast<float>(std::cos(static_cast<double>(angle)));
        Animation* cloud = App_AddReanim(boss->app, static_cast<float>(right * 60.0 + x), static_cast<float>(down * 60.0 + y), kInFrontOfAll, kCloud);
        cloud->at = 0.2f;
        cloud->loop = 4;
        cloud->rate = static_cast<float>(RandomFloatBelow(5) + 20.0);
    }
    EndBall(boss, ball);
    Board_StopEffects(boss->board, kFireTrail);
}
REPLACE_VOID(0x54A250, 4, Boss_PutOutFireBall, s0)

void Boss_BreathEffect(Zombie* boss) {
    constexpr int kBreath = 75, kSoundBreath = 93;
    constexpr float kNone = -10000;
    Animation* a = SurelyBodyOf(boss);
    AnimationFrame jaw{kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone, nullptr, nullptr, ""};
    Reanim_TrackState(a, Reanim_TrackNumber(a, "Boss_jaw"), &jaw);
    Particles* breath = AddParticles(boss, static_cast<float>(double(boss->x) + jaw.x + 100.0), static_cast<float>(double(boss->y) + jaw.y + 50.0), boss->drawOrder + 2, kBreath);
    if (breath && !boss->ballIsFire) Particles_SetImage(breath, PictureOf(Picture::BossIceballParticles));
    PlayVaried(boss->app, kSoundBreath);
}
REPLACE_VOID(0x54A3F0, 0, Boss_BreathEffect, eax)

void Boss_MakeBall(Zombie* boss) {
    constexpr int kFireBall = 82, kIceBall = 81;
    const float y = static_cast<float>(Board_GroundHeight(boss->board, boss->ballRow, 550) - 90.0);
    Animation* ball = App_AddReanim(boss->app, 455, y, boss->drawOrder + 1, boss->ballIsFire ? kFireBall : kIceBall);
    StartPart(ball, "anim_form", 16);
    ball->hanging = true;
    if (boss->ballIsFire) {
        Reanim_SetTrackGroup(ball, "additive", kGlows);
        Reanim_SetTrackGroup(ball, "superglow", kGlows);
    } else {
        Reanim_SetTrackGroup(ball, "ice_highlight", kGlows);
    }
    boss->ballAnimation = ball->id;
    DriverPlays(boss, "anim_laugh", 18);
    PlayVaried(boss->app, kSoundMoves);
}
REPLACE_VOID(0x54A5F0, 0, Boss_MakeBall, eax)

// It rolls over the roof, crushes plants and mowers and leaves a trail.
void Boss_RollBall(Zombie* boss) {
    constexpr int kMowerFlat = 3, kOnce = 3, kOverTheRow = 307000, kTrailLayer = 301006;
    Animation* ball = BallOf(boss);
    if (!ball) return;
    Board* board = boss->board;
    const int row = boss->ballRow;
    const float speed = Reanim_GroundSpeed(ball);
    const float x = static_cast<float>(ball->moveX - double(speed));
    ball->moveX = x;
    const double middle = x + 75.0;
    const float y = static_cast<float>(Board_GroundHeight(board, row, static_cast<float>(middle)) - 90.0);
    ball->moveY = y;
    if (x < -180) EndBall(boss, ball);
    Zombie_SquishAt(boss, Board_PixelToColumn(board, Whole(middle), Whole(y)), row, kCrushes);
    for (Mower& mower : Each<Mower>(board))
        if (mower.state != kMowerFlat && mower.row == row && mower.x > x && mower.x < x + 50.0) LawnMower_Crush(&mower);
    if (ball->loop == kOnce && ball->loops > 0) {
        Reanim_PlayAndStart(ball, "anim_role", 0, 0, 2);
        ball->drawOrder = RowOrder(row, kOverTheRow);
    }
    if (ball->loop == 0 && RandomBelow(10) == 0) {
        const float trailX = static_cast<float>(Random_Between(0, 20) + (x + 100.0));
        const double ground = Board_GroundHeight(board, row, static_cast<float>(trailX - 40.0)) + 90.0;
        const float trailY = static_cast<float>(Random_Between(-50, 0) + ground);
        App_AddParticles(boss->app, trailX, trailY, RowOrder(row, kTrailLayer), boss->ballIsFire ? kFireTrail : kIceTrail);
    }
    Reanim_Update(ball);
}
REPLACE_VOID(0x54A7E0, 0, Boss_RollBall, ebx)
}  // namespace pvzre
