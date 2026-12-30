// Zombies: catapult, ice machine and bobsled (re/zombies.md).
#include <algorithm>
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using P = PlantKind;
constexpr int kLawnWidth = 800;

namespace {
struct PictureEntry { int rest[4]; void* picture; };  // of an animation's own list; its frames name them by number from 1
struct PictureHolder { int rest[3]; PictureEntry* entries; };
}

// The picture that the arm of the catapult has just now.
void* Zombie_CatapultPole(Animation* animation) {
    constexpr float kNone = -10000;
    AnimationFrame now{kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone, nullptr, nullptr, ""};
    Reanim_TrackState(animation, Reanim_TrackNumber(animation, "Zombie_catapult_pole"), &now);
    const auto number = static_cast<int>(reinterpret_cast<std::intptr_t>(now.picture));
    const PictureEntry* entries = reinterpret_cast<const PictureHolder*>(animation->data)->entries;
    return entries && number != 0 && number <= 1000 ? entries[number - 1].picture : now.picture;
}
REPLACE(0x47AB10, 0, Zombie_CatapultPole, esi)

// The plant of its row that is furthest to the left, of a square the one that is hit first.
Plant* Zombie_CatapultFindTarget(Zombie* zombie) {
    Plant* best = nullptr;
    for (Plant& p : Each<Plant>(zombie->board)) {
        if (p.row != zombie->row || zombie->place.x < p.place.x + 100 || !StandsThere(p) || IsSpikes(p.type)) continue;
        if (!best || p.column < best->column) best = TopOf(PlantsOf(zombie->board, p.column, p.row));
    }
    return best;
}
REPLACE(0x53A090, 4, Zombie_CatapultFindTarget, s0)

void Zombie_CatapultThrow(Zombie* zombie, Plant* target) {
    constexpr int kSoundThrows = 37;
    constexpr double kFlight = 120;
    const float x = static_cast<float>(zombie->x + 113.0), y = static_cast<float>(zombie->y - 44.0);
    const int toX = target ? target->place.x : Whole(zombie->x - 300.0), toY = target ? target->place.y : 0;
    PlayVaried(zombie->app, kSoundThrows);
    Projectile* shot = ProjectilePool_Allocate(&zombie->board->projectiles);
    Projectile_Initialise(shot, Whole(x), Whole(y), zombie->drawOrder, zombie->row, ShotKind::BossBall);
    float distance = static_cast<float>(x - double(toX) - 20.0);
    if (distance < 40) distance = 40;
    const float down = static_cast<float>(toY - double(y));
    shot->way = 1;
    shot->speedX = static_cast<float>(-distance / kFlight);
    shot->speedY = 0;
    shot->speedHeight = static_cast<float>(down / kFlight - 7.0);
    shot->gravity = 0.115f;
}
REPLACE_VOID(0x539F30, 0, Zombie_CatapultThrow, ecx, eax)

void Zombie_UpdateCatapult(Zombie* zombie) {
    const auto aim = [&](int mixing) {
        zombie->state = ZombieState::CatapultThrows;
        zombie->stateTime = 300;
        Zombie_PlayTrack(zombie, "anim_shoot", 3, mixing, 24);
    };
    const auto drive = [&] { Zombie_PlayTrack(zombie, "anim_walk", 0, 20, 6); zombie->state = ZombieState::Walks; };
    if (zombie->state == ZombieState::Walks) {
        if (zombie->x <= 650 && Zombie_CatapultFindTarget(zombie) && zombie->count > 0) aim(0);
    } else if (zombie->state == ZombieState::CatapultThrows) {
        const Animation* a = SurelyBodyOf(zombie);
        if (Reanim_PassedTime(SurelyBodyOf(zombie), 0.545f)) Zombie_CatapultThrow(zombie, Zombie_CatapultFindTarget(zombie));
        if (a->loops <= 0) return;
        --zombie->count;
        switch (zombie->count) {  // one ball less to see
            case 4: Zombie_SetTrackPicture(zombie, "Zombie_catapult_basketball"); break;
            case 3: Zombie_SetTrackPicture(zombie, "Zombie_catapult_basketball2"); break;
            case 2: Zombie_SetTrackPicture(zombie, "Zombie_catapult_basketball3"); break;
            case 1: Zombie_SetTrackPicture(zombie, "Zombie_catapult_basketball4"); break;
            default: break;
        }
        if (zombie->count == 0) { drive(); return; }
        Zombie_PlayTrack(zombie, "anim_idle", 0, 20, 12);
        zombie->state = ZombieState::CatapultReloads;
    } else if (zombie->state == ZombieState::CatapultReloads && zombie->stateTime == 0) {
        if (Zombie_CatapultFindTarget(zombie)) aim(20); else drive();
    }
}
REPLACE_VOID(0x53A1D0, 0, Zombie_UpdateCatapult, eax)

// The further it has come, the slower; it leaves ice behind.
void Zombie_UpdateZamboni(Zombie* zombie) {
    constexpr float kFast = 0.25f, kSlow = 0.05f, kBrakes = 0.0005f;
    if (zombie->broken) {
        if (zombie->speed > kBrakes) zombie->speed = static_cast<float>(zombie->speed - double(kBrakes));
    } else if (zombie->x > 400) {
        const float way = static_cast<float>((Whole(zombie->x) - 700) / -400.0);
        zombie->speed = way <= 0 ? kFast : way >= 1 ? kSlow : static_cast<float>(way * (double(kSlow) - 0.25) + 0.25);
    }
    Board* board = zombie->board;
    const int edge = std::max(Whole(zombie->x + 118.0), IsRoof(board) ? 500 : 25);
    if (edge < board->iceFrom[zombie->row]) board->iceFrom[zombie->row] = edge;
    if (edge >= kLawnWidth) return;
    board->iceTime[zombie->row] = static_cast<int>(zombie->app->mode) == 28 ? 0x7FFFFFFF : 3000;
}
REPLACE_VOID(0x53F1B0, 0, Zombie_UpdateZamboni, esi)

// Four of them: they push the sled, jump in one after the other and ride as far as the ice goes.
void Zombie_UpdateBobsled(Zombie* zombie) {
    constexpr int kJumpLength = 50;
    if (zombie->state == ZombieState::SledBreaks) {
        if (zombie->stateTime != 0) return;
        zombie->state = ZombieState::Walks;
        if (Zombie_BobsledPosition(zombie) != 0) return;
        for (int i = 0; i < 3; ++i) {
            Zombie* other = &zombie->board->zombies.block[zombie->followers[i] & 0xFFFF];
            other->leader = 0;
            zombie->followers[i] = 0;
            Zombie_StartWalkAnimation(other);
        }
        Zombie_StartWalkAnimation(zombie);
        return;
    }
    if (zombie->state == ZombieState::SledPushed) {
        if (zombie->stateTime == 0) { zombie->state = ZombieState::SledRides; Zombie_PlayTrack(zombie, "anim_jump", 3, 0, 20); }
    } else if (zombie->state == ZombieState::SledRides) {
        const int now = Whole(SurelyBodyOf(zombie)->at * double(kJumpLength));
        if (IsOneOf(Zombie_BobsledPosition(zombie), 1, 3)) {
            const float way = static_cast<float>(now / double(kJumpLength));
            zombie->height = way <= 0 ? 8.0f : way >= 1 ? 18.0f : static_cast<float>(way * 10.0 + 8.0);
        } else {
            zombie->height = Curve_BetweenTimes(0, kJumpLength, now, -9, 18, 1);
        }
    } else {
        return;
    }
    int& iceTime = zombie->board->iceTime[zombie->row];
    iceTime = std::max(iceTime, 500);
    if (zombie->board->iceFrom[zombie->row] > zombie->x + 10.0 && Zombie_BobsledPosition(zombie) == 0) Zombie_TakeDamage(zombie, kNoFlash, 6);
}
REPLACE_VOID(0x53C840, 0, Zombie_UpdateBobsled, eax)
}  // namespace pvzre
