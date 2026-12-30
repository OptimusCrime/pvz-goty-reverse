// Zombies: what the kinds of the pool and of the fish tank do in an update of their own (re/zombie_life.md, re/puzzles.md).
#include <cmath>
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using P = PlantKind;
namespace {
constexpr int kEntersFrom = 720, kEntersTo = 700, kInWater = 2;  // height kind
constexpr int kSoundSplash = 53, kSoundGroupBonk = 48, kBonk = 29;
constexpr float kDeep = -90, kBelowEdge = -40;
bool AtTheEdge(const Zombie* z) { return z->place.x > kEntersTo && z->place.x <= kEntersFrom; }
void ClimbsOut(Zombie* z, float height, int state) {
    z->height = height;
    z->heightKind = kInWater;
    z->state = state;
    Zombie_Splash(z, false);
}
}

void Zombie_UpdateDolphinRider(Zombie* zombie) {
    enum { kWalks = 51, kDives, kRides, kLeapsOver, kSwims, kLeft };
    if (Zombie_IsPulledUnder(zombie)) return;
    const bool right = Zombie_WalksRight(zombie);
    const auto swimAlone = [&](float height) {
        zombie->height = height;
        zombie->boxes[1] = {30, 0, 30, 115};
        zombie->boxes[0] = {20, 0, 42, 115};
        zombie->state = kSwims;
        Zombie_ChooseWalkAnimation(zombie, 0);
    };
    switch (zombie->state) {
        case kWalks:
            if (right || !AtTheEdge(zombie)) return;
            zombie->state = kDives;
            Zombie_PlayTrack(zombie, "anim_jumpinpool", 3, 20, 16);
            break;
        case kDives: {
            Animation* a = SurelyBodyOf(zombie);
            if (Reanim_PassedTime(a, 0.56f)) {
                SplashAt(zombie, -83, -46);
                PlayVaried(zombie->app, kSoundSplash);
            }
            if (a->loops <= 0) return;
            zombie->x = static_cast<float>(zombie->x - 70.0);
            zombie->boxes[1] = {-29, 0, 70, 115};
            zombie->state = kRides;
            zombie->inWater = true;
            Zombie_PlayTrack(zombie, "anim_ride", 1, 0, 12);
            break;
        }
        case kRides:
            if (zombie->place.x <= 10) {
                ClimbsOut(zombie, kBelowEdge, kWalks);
                Zombie_PlayTrack(zombie, "anim_walkdolphin", 0, 0, 0);
                Zombie_StartWalkAnimation(zombie);
                return;
            }
            if (!zombie->hasHead || Zombie_SpikeHeld(zombie) || !Zombie_FindPlantInFront(zombie, kLeaps)) return;
            App_PlaySoundGroup(zombie->app, 50);
            App_PlaySoundGroup(zombie->app, 52);
            zombie->speed = 0.5f;
            zombie->state = kLeapsOver;
            zombie->stateTime = 120;
            Zombie_PlayTrack(zombie, "anim_dolphinjump", 3, 0, 10);
            break;
        case kLeapsOver: {
            Animation* a = SurelyBodyOf(zombie);
            zombie->height = Curve_BetweenTimes(120, 0, zombie->stateTime, 0, 10, 1);
            if (Reanim_PassedTime(a, 0.3f)) {
                const Plant* plant = Zombie_FindPlantInFront(zombie, kLeaps);
                if (!plant || plant->type != P::TallNut) return;
                App_PlaySoundGroup(zombie->app, kSoundGroupBonk);
                App_AddParticles(zombie->app, static_cast<float>(plant->place.x + 60), static_cast<float>(plant->place.y - 20), zombie->drawOrder + 1, kBonk);
                zombie->heightKind = 7;
                zombie->x = static_cast<float>(plant->place.x + 25.0);
                swimAlone(30);
            } else if (Reanim_PassedTime(a, 0.49f)) {
                SplashAt(zombie, -63, -26);
                App_PlaySoundGroup(zombie->app, kSoundSplash);
                zombie->speed = 0;
            } else if (a->loops > 0) {
                zombie->x = static_cast<float>(zombie->x - 94.0);
                swimAlone(0);
            }
            break;
        }
        case kSwims:
            if (right ? zombie->place.x <= 680 : zombie->place.x > 10) return;
            ClimbsOut(zombie, kBelowEdge, kLeft);
            Zombie_PlayTrack(zombie, "anim_walk", 0, 0, 0);
            Zombie_StartWalkAnimation(zombie);
            break;
        default: break;
    }
}
REPLACE_VOID(0x53A9E0, 0, Zombie_UpdateDolphinRider, eax)

void Zombie_UpdateSnorkel(Zombie* zombie) {
    enum { kWalks = 57, kDives, kSwims, kComesUp, kEats, kGoesDown };
    const bool right = Zombie_WalksRight(zombie);
    const auto goDown = [&] { zombie->state = kGoesDown; Zombie_PlayTrack(zombie, "anim_uptoeat", 3, 0, -24); };
    switch (zombie->state) {
        case kWalks:
            if (right || !AtTheEdge(zombie)) return;
            zombie->speed = 0.2f;
            zombie->state = kDives;
            Zombie_PlayTrack(zombie, "anim_jumpinpool", 3, 20, 16);
            break;
        case kDives: {
            Animation* a = SurelyBodyOf(zombie);
            const float way = static_cast<float>(Whole(a->at * 1000.0) / 1000.0);
            zombie->height = way <= 0 ? 0.0f : way >= 1 ? 10.0f : static_cast<float>(way * 10.0);
            if (Reanim_PassedTime(a, 0.83f)) {
                SplashAt(zombie, -47, -10);
                PlayVaried(zombie->app, kSoundSplash);
            }
            if (a->loops <= 0) return;
            zombie->state = kSwims;
            zombie->inWater = true;
            Zombie_PlayTrack(zombie, "anim_swim", 1, 0, 12);
            break;
        }
        case kSwims:
            if (!zombie->hasHead) { Zombie_TakeDamage(zombie, kPastShield | kNoFlash, 1800); return; }
            if (right ? zombie->place.x > 640 : zombie->place.x <= 25) {
                zombie->x = static_cast<float>(zombie->x + (right ? 15.0 : -15.0));
                ClimbsOut(zombie, kDeep, kWalks);
                Zombie_ChooseWalkAnimation(zombie, 0);
            } else if (zombie->eating) {
                zombie->state = kComesUp;
                Zombie_PlayTrack(zombie, "anim_uptoeat", 3, 0, 24);
            }
            break;
        case kComesUp:
            if (!zombie->eating) { goDown(); return; }
            if (SurelyBodyOf(zombie)->loops <= 0) return;
            zombie->state = kEats;
            Zombie_PlayTrack(zombie, "anim_eat", 0, 0, 0);
            break;
        case kEats: if (!zombie->eating) goDown(); break;
        case kGoesDown:
            if (SurelyBodyOf(zombie)->loops <= 0) return;
            zombie->state = kSwims;
            Zombie_PlayTrack(zombie, "anim_swim", 1, 0, 0);
            Zombie_StartWalkAnimation(zombie);
            break;
        default: break;
    }
}
REPLACE_VOID(0x53AF10, 0, Zombie_UpdateSnorkel, eax)

namespace {
enum { kSwimsOn = 63, kTurnsSlowly = 64, kAlongTheTank = 65, kSnaps = 66 };
constexpr double kFullCircle = 6.2831854820251465;
bool TankOver(const Board* b) { return b->won || b->nextRoundIn > 0 || b->fadeOut >= 0; }
}

// In the fish tank: eats the nearest brain, or turns towards it. Tells whether it has turned.
bool Zombie_AquariumFindFood(Zombie* zombie) {
    constexpr int kBrain = 6, kSinksFirst = 15, kSoundEats = 24, kHungry = 150;
    if (TankOver(zombie->board) || zombie->health > kHungry) return false;
    GridItem* nearest = nullptr;
    float least = 0;
    for (GridItem& item : Each<GridItem>(zombie->board)) {
        if (item.type != kBrain || item.count < kSinksFirst) continue;
        const float x = static_cast<float>(item.x + 15.0), y = static_cast<float>(item.y + 15.0);
        const float mouthX = static_cast<float>(zombie->x + 50.0), mouthY = static_cast<float>(zombie->y + 40.0);
        const double dx = mouthX - double(x), dy = mouthY - double(y);
        const float distance = static_cast<float>(std::sqrt(static_cast<double>(static_cast<float>(dx * dx + dy * dy))));
        if (!nearest || distance < least) { least = distance; nearest = &item; }
    }
    if (!nearest) return false;
    if (least < 50) {
        GridItem_Remove(nearest);
        PlayVaried(zombie->app, kSoundEats);
        zombie->health = zombie->health + 200 > zombie->fullHealth ? zombie->fullHealth : zombie->health + 200;
        Zombie_PlayTrack(zombie, "anim_aquarium_bite", 3, 10, 24);
        zombie->state = kSnaps;
        zombie->stateTime = 200;
        return false;
    }
    const float dx = static_cast<float>((nearest->x + 15.0) - (zombie->x + 50.0)), dy = static_cast<float>((nearest->y + 15.0) - (zombie->y + 40.0));
    zombie->angle = Math_Atan2(dy, dx);
    if (zombie->angle < 0) zombie->angle = static_cast<float>(zombie->angle + kFullCircle);
    zombie->state = kSwimsOn;
    return true;
}
REPLACE(0x53D810, 0, Zombie_AquariumFindFood, eax)

void Zombie_UpdateAquarium(Zombie* zombie) {
    constexpr float kPi = 3.14159274f;
    if (zombie->gone || IsDying(*zombie)) return;
    Animation* a = SurelyBodyOf(zombie);
    if (zombie->state == kSnaps) {
        if (a->loops > 0) {
            const float rate = static_cast<float>(RandomFloatBelow(2) + 8.0);
            Zombie_PlayTrack(zombie, "anim_aquarium_swim", 0, 20, rate);
            zombie->state = kTurnsSlowly;
            zombie->stateTime = 100;
        }
    } else if (!Zombie_AquariumFindFood(zombie) && zombie->stateTime == 0) {
        const int choice = RandomBelow(7);
        zombie->state = choice <= 4 ? kSwimsOn : kAlongTheTank;
        zombie->angle = choice <= 4 ? Random_Between(0, static_cast<float>(kFullCircle)) : choice == 5 ? 0 : kPi;
        zombie->stateTime = 300 + RandomBelow(701);
        a->rate = Random_Between(15, 20);
    }
    const float right = static_cast<float>(std::cos(static_cast<double>(zombie->angle))), down = static_cast<float>(std::sin(static_cast<double>(zombie->angle)));
    const bool atGlass = (zombie->x < 0 && right < 0) || (zombie->x > 680 && right > 0) || (zombie->y < 100 && down < 0) || (zombie->y > 400 && down > 0);
    float most = 0.5f;
    if (atGlass) {
        most = static_cast<float>(zombie->speed * double(0.3f));
        if (zombie->stateTime > 100) zombie->stateTime = 100;
    } else if (zombie->state == kAlongTheTank) {
        if (zombie->x < 200 && right < 0) zombie->angle = 0;
        if (zombie->x > 550 && right > 0) zombie->angle = kPi;
        most = 0.3f;
    } else if (zombie->state == kTurnsSlowly || zombie->state == kSnaps) {
        most = 0.05f;
    }
    const double faster = zombie->speed + double(0.01f);
    zombie->speed = static_cast<float>(most < faster ? most : faster);
    zombie->x = static_cast<float>(right * double(zombie->speed)) + zombie->x;
    zombie->y = zombie->y + static_cast<float>(down * double(zombie->speed));
    if (TankOver(zombie->board)) return;
    if (zombie->count > 0 && --zombie->count == 0) {  // a sun
        PlayVaried(zombie->app, 4);
        Board_AddCoin(zombie->board, zombie->place.x + 50, zombie->place.y + 40, 4, 2);
        zombie->count = RandomBelow(501) + 1000;
    }
    if (zombie->age % 100 != 0) return;
    Zombie_TakeDamage(zombie, kNoFlash, 10);  // hunger
    if (zombie->gone || IsDying(*zombie)) PlaySample(zombie->app, *reinterpret_cast<int*>(0x72EBD8));
}
REPLACE_VOID(0x53DA80, 0, Zombie_UpdateAquarium, eax)
}  // namespace pvzre
