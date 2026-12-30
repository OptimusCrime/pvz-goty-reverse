// Zombies with the head of a plant: what the head does in an update (re/zombies.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
namespace {
constexpr int kPause = 150, kFliesLeft = 6;
Animation* HeadOf(const Zombie* z) { return SurelyAnimation(z->app, z->extraAnimation); }
void Aim(Zombie* z, float rate) {
    Animation* head = HeadOf(z);
    Reanim_PlayTrack(head, 20);
    StartPart(head, "anim_shooting", rate);
}
void Shoot(Zombie* z, float height) {
    constexpr int kSoundShoots = 3;
    constexpr float kNone = -10000;
    PlayVaried(z->app, kSoundShoots);
    Animation* a = SurelyBodyOf(z);
    AnimationFrame head{kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone, nullptr, nullptr, ""};
    Reanim_TrackState(a, Reanim_TrackNumber(a, "anim_head1"), &head);
    const float x = static_cast<float>(double(z->x) + head.x - 9.0), y = static_cast<float>(double(z->y) + head.y + 6.0 - height);
    Board_AddProjectile(z->board, Whole(x), Whole(y), z->drawOrder, z->row, ShotKind::ZombiePea)->way = kFliesLeft;
}
void Rest(Zombie* z) { Reanim_PlayAndStart(HeadOf(z), "anim_head_idle", 3, 20, 15); }
}

void Zombie_UpdatePeaHead(Zombie* zombie) {
    if (!zombie->hasHead) return;
    if (zombie->stateTime == 35) Aim(zombie, 35);
    else if (zombie->stateTime == 0) {
        Rest(zombie);
        Shoot(zombie, zombie->height);
        zombie->stateTime = kPause;
    }
}
REPLACE_VOID(0x53BBC0, 0, Zombie_UpdatePeaHead, eax)

void Zombie_UpdateGatlingHead(Zombie* zombie) {
    if (!zombie->hasHead) return;
    if (zombie->stateTime == 100) Aim(zombie, 38);
    else if (IsOneOf(zombie->stateTime, 18, 35, 51, 68)) Shoot(zombie, 0);
    else if (zombie->stateTime == 0) {
        Rest(zombie);
        zombie->stateTime = kPause;
    }
}
REPLACE_VOID(0x53BF40, 0, Zombie_UpdateGatlingHead, eax)

void Zombie_UpdateJalapenoHead(Zombie* zombie) {
    if (!zombie->hasHead || zombie->stateTime != 0) return;
    PlayVaried(zombie->app, 56);
    PlayVaried(zombie->app, 65);
    Board* board = zombie->board;
    Board_BurnRow(board, zombie->row);
    ShakeBoard(board, 3, -4);
    for (Plant& p : Each<Plant>(board)) {
        if (p.row != zombie->row || !StandsThere(p)) continue;
        ++board->plantsCrushed;
        Plant_Remove(&p);
    }
    Zombie_Remove(zombie);
}
REPLACE_VOID(0x53BDB0, 0, Zombie_UpdateJalapenoHead, edi)

// The head leaves the body when it eats, jumps up over the square and comes down on it.
void Zombie_UpdateSquashHead(Zombie* zombie) {
    constexpr double kLeft = 6, kUp = 21;
    Board* board = zombie->board;
    if (zombie->hasHead && zombie->eating && zombie->state == ZombieState::SquashSits) {
        Zombie_StopEating(zombie);
        Zombie_PlayTrack(zombie, "anim_idle", 0, 20, 12);
        zombie->hasHead = false;
        Animation* head = HeadOf(zombie);
        Reanim_PlayAndStart(head, "anim_jumpup", 3, 20, 24);
        head->drawOrder = zombie->drawOrder + 1;
        head->moveX = static_cast<float>(zombie->x + kLeft);
        head->moveY = static_cast<float>(zombie->y - kUp);
        Attachment_DetachById(&TrackOf(SurelyBodyOf(zombie), "anim_head1").attached);
        head->scaleX = head->scaleY = 0.75f;
        *reinterpret_cast<float*>(head->all + 0x30) = 0;
        zombie->state = ZombieState::SquashRises;
        zombie->stateTime = 95;
    }
    const auto squareX = [&] { return Board_ColumnToPixelX(board, Board_PixelToColumnMin0(board, zombie->place.x, zombie->place.y), zombie->row); };
    if (zombie->state == ZombieState::SquashRises) {
        const int toX = squareX();
        Animation* head = HeadOf(zombie);
        const int up = Curve_WholeNumber(50, 20, zombie->stateTime, 0, -20, 4);
        const float y = static_cast<float>(zombie->y - kUp + up);
        const int along = Curve_WholeNumber(50, 20, zombie->stateTime, 0, Whole(toX - double(zombie->x)), 4);
        head->moveX = static_cast<float>(zombie->x + kLeft + along);
        head->moveY = y;
        if (zombie->stateTime == 0) {
            StartPart(head, "anim_jumpdown", 60);
            zombie->state = ZombieState::SquashFalls;
            zombie->stateTime = 10;
        }
    }
    if (zombie->state == ZombieState::SquashFalls) {
        const int down = Curve_WholeNumber(10, 0, zombie->stateTime, -20, 74, 1);
        const int toX = squareX();
        Animation* head = HeadOf(zombie);
        head->moveX = static_cast<float>(zombie->x + kLeft + toX - zombie->x);
        head->moveY = static_cast<float>(zombie->y - kUp + down);
        if (zombie->stateTime == 2) Zombie_SquishAt(zombie, Board_PixelToColumnMin0(board, zombie->place.x, zombie->place.y), zombie->row, kEats);
        if (zombie->stateTime == 0) {
            zombie->state = ZombieState::SquashLies;
            zombie->stateTime = 100;
            ShakeBoard(board, 1, 4);
            PlayVaried(zombie->app, 40);
        }
    }
    if (zombie->state == ZombieState::SquashLies && zombie->stateTime == 0) {
        Reanim_Free(HeadOf(zombie));
        zombie->extraAnimation = 0;
        Zombie_TakeDamage(zombie, kPastShield | kNoFlash, 1800);
    }
}
REPLACE_VOID(0x53C290, 4, Zombie_UpdateSquashHead, s0)
}  // namespace pvzre
