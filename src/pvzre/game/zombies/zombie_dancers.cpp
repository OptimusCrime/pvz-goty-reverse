// Zombies: the dancer and the four that come up around it (re/zombie_life.md). All of them take their step from the game's counter.
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
enum { kComesIn = 40, kPointsFirst, kPoints, kWaits, kWalks, kArmsUp, kArms2, kArms3, kArms4, kArms5, kRises };
constexpr int kSoundRises = 79, kSoundGroupDancer = 100;

void TakeStep(Zombie* z, int step) {
    if (step == z->state) return;
    z->state = step;
    if (step == kWalks) { Zombie_PlayTrack(z, "anim_walk", 0, 10, 0); return; }
    Zombie_PlayTrack(z, "anim_armraise", 0, 10, 18);
    if (step == kArmsUp) SurelyBodyOf(z)->at = 0.6f;
}
}

int Zombie_DanceTrack(Zombie* zombie) {
    const int step = Zombie_DanceFrame(zombie);
    return step <= 11 ? kWalks : step == 12 ? kArmsUp : step <= 18 ? kArms2 : kArms4;
}
REPLACE(0x542A40, 0, Zombie_DanceTrack, eax)

// The number of the new dancer, 0 where none can come.
std::uint32_t Zombie_SummonBackupDancer(Zombie* zombie, int row, int x) {
    Board* board = zombie->board;
    if (!Board_RowInUse(board, row)) return 0;
    if (static_cast<int>(board->app->mode) == 38 && board->rowKinds[row] == 0 && board->wavesStarted < 5) return 0;
    if (board->rowKinds[row] == 2) return 0;
    Zombie* dancer = NewZombie(board, Z::BackupDancer, zombie->wave);
    if (!dancer) return 0;
    dancer->x = static_cast<float>(x);
    dancer->y = Zombie_PosYForRow(zombie, row);
    dancer->row = row;
    dancer->drawOrder = RowOrder(row, kLayerZombies);
    dancer->place.x = Whole(dancer->x);
    dancer->place.y = Whole(dancer->y);
    dancer->height = -200;
    dancer->state = kRises;
    dancer->stateTime = 150;
    dancer->rate = 0;
    dancer->leader = zombie->id;
    Zombie_SetSpeedOfAnimation(dancer, 0);
    dancer->turned = zombie->turned;
    const int dustX = Whole(dancer->x) + 60, dustY = Whole(dancer->y) + (Zombie_OnRaisedGround(dancer) ? 80 : 110);
    App_AddParticles(zombie->app, static_cast<float>(dustX), static_cast<float>(dustY), RowOrder(row, 307000), 33);
    PlayVaried(zombie->app, kSoundRises);
    return dancer->id;
}
REPLACE(0x53CF50, 8, Zombie_SummonBackupDancer, eax, s0, s1)

// Above, below, in front and behind, where none is left.
void Zombie_SummonBackupDancers(Zombie* zombie) {
    if (!zombie->hasHead) return;
    constexpr struct { int row; double x; } kPlaces[] = {{-1, 0}, {1, 0}, {0, -100}, {0, 100}};
    for (int i = 0; i < 4; ++i)
        if (!zombie->board->zombies.Find(zombie->followers[i])) zombie->followers[i] = Zombie_SummonBackupDancer(zombie, zombie->row + kPlaces[i].row, Whole(zombie->x + kPlaces[i].x));
}
REPLACE_VOID(0x53D160, 0, Zombie_SummonBackupDancers, esi)

void Zombie_UpdateDancer(Zombie* zombie) {
    if (zombie->eating) return;
    const auto point = [&](int state) { zombie->state = state; Zombie_PlayTrack(zombie, "anim_point", 3, 20, 24); };
    if (zombie->count > 0 && --zombie->count == 0) {  // calls for new ones, but only at the right step
        if (Zombie_DanceFrame(zombie) == 12 && zombie->hasHead && zombie->x < 700) point(kPoints);
        else zombie->count = 1;
    }
    if (zombie->state == kComesIn) {
        if (!zombie->hasHead || zombie->stateTime != 0) return;
        point(kPointsFirst);
        Zombie_StartWalkAnimation(zombie);
        return;
    }
    if (zombie->state == kPointsFirst || zombie->state == kPoints) {
        if (SurelyBodyOf(zombie)->loops <= 0) return;
        if (zombie->state == kPointsFirst && Board_CountZombies(zombie->board) <= 15) App_PlaySoundGroup(zombie->app, kSoundGroupDancer);
        Zombie_SummonBackupDancers(zombie);
        zombie->state = kWaits;
        zombie->stateTime = 200;
        return;
    }
    if (zombie->state == kWaits) {
        if (zombie->stateTime != 0) return;
        zombie->state = kWalks;
        Zombie_PlayTrack(zombie, "anim_walk", 0, 20, 0);
    }
    TakeStep(zombie, Zombie_DanceTrack(zombie));
    if (zombie->hasHead && zombie->count == 0 && Zombie_DancersMissing(zombie)) zombie->count = 100;
}
REPLACE_VOID(0x53D4C0, 0, Zombie_UpdateDancer, eax)

void Zombie_BackupDancerRises(Zombie* zombie) {
    if (zombie->eating) return;
    if (zombie->state == kRises) {
        zombie->height = static_cast<float>(Curve_WholeNumber(150, 0, zombie->stateTime, -200, 0, 1));
        if (zombie->stateTime != 0) return;
        if (Zombie_OnRaisedGround(zombie)) zombie->height = 30;
    }
    TakeStep(zombie, Zombie_DanceTrack(zombie));
}
REPLACE_VOID(0x53D370, 0, Zombie_BackupDancerRises, eax)
}  // namespace pvzre
