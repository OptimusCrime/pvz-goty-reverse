// Zombies: what is put on or taken off them, the sound they come with, what is drawn of them (re/zombie_life.md).
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr int kStreet = -3;  // wave of those shown in the street
constexpr int kHidden = -1, kShown = 0;
}

void Zombie_ShowMustache(Zombie* zombie, bool on) {
    constexpr const char* kPart = "Zombie_mustache";
    if (zombie->wave == kStreet || !zombie->hasHead || HasPlantHead(zombie)) return;
    Animation* a = BodyOf(zombie);
    if (!a || !Reanim_HasTrack(a, kPart)) return;
    Reanim_SetGroupByPrefix(a, kPart, on ? kShown : kHidden);
    if (!on) return;
    const int which = RandomBelow(3);
    TrackOf(a, kPart).picture = which == 0 ? nullptr : PictureOf(which == 1 ? PictureName::Mustache2 : PictureName::Mustache3);
}
REPLACE_VOID(0x54B7F0, 4, Zombie_ShowMustache, eax, s0)

void Zombie_ShowGlasses(Zombie* zombie, bool on) {
    constexpr int kUsualBody = 21;  // kind of animation
    constexpr PictureName kGlasses[] = {PictureName::HeadSunglasses1, PictureName::HeadSunglasses2, PictureName::HeadSunglasses3, PictureName::HeadSunglasses4};
    if (zombie->wave == kStreet || HasPlantHead(zombie)) return;
    Animation* a = BodyOf(zombie);
    if (!a || a->kind != kUsualBody) return;
    TrackOf(a, "anim_head1").picture = on ? PictureOf(kGlasses[zombie->id % 4]) : nullptr;
}
REPLACE_VOID(0x54B8F0, 4, Zombie_ShowGlasses, esi, s0)

// A magnet took the tool of the digger: it has to come up where it is.
void Zombie_LosePickaxe(Zombie* zombie) {
    constexpr int kDust = 32;
    if (zombie->state == ZombieState::DiggerTunnels) {
        zombie->rate = 0;
        zombie->state = ZombieState::DiggerPauses;
        zombie->stateTime = 200;
        Zombie_SetSpeedOfAnimation(zombie, 0);
        Zombie_SetAnimationSpeed(zombie);
        Attachment_EndParticlesOfKind(&zombie->attached, kDust);
        Zombie_Release(zombie);
    }
    zombie->facesRight = false;  // has it no more
    if (Animation* a = BodyOf(zombie)) {
        Reanim_SetTrackGroup(a, "Zombie_digger_pickaxe", kHidden);
        Reanim_SetTrackGroup(a, "Zombie_digger_dirt", kHidden);
    }
}
REPLACE_VOID(0x53CA30, 0, Zombie_LosePickaxe, eax)

void Zombie_AppearSound(Zombie* zombie) {
    if (zombie->type == Z::DolphinRider) PlayVaried(zombie->app, 51);
    else if (zombie->type == Z::Balloon) PlayVaried(zombie->app, 60);
    else if (zombie->type == Z::IceMachine) PlayVaried(zombie->app, 16);
}
REPLACE_VOID(0x545120, 0, Zombie_AppearSound, ecx)

bool Zombie_HasShadow(Zombie* zombie) {
    if (IsOneOf(zombie->state, ZombieState::Dying, ZombieState::PoleLeaps, ZombieState::RisesFromGrave, ZombieState::SledRides, ZombieState::DiggerTunnels, ZombieState::DiggerComesUp, ZombieState::DiggerPauses, ZombieState::DiggerComesUpLate, ZombieState::DancerRises, ZombieState::DolphinDives, ZombieState::SnorkelDives) || IsOneOf(zombie->type, Z::IceMachine, Z::Catapult, Z::Boss)) return false;
    if (zombie->type == Z::Bungee && (!Zombie_IsOnBoard(zombie) || zombie->bouncedOff)) return false;
    if (IsOneOf(zombie->heightKind, HeightKind::PulledUnder, HeightKind::StreetRoof, HeightKind::Hangs) || zombie->inWater) return false;
    const int mode = static_cast<int>(zombie->app->mode);
    if (Zombie_IsOnBoard(zombie) && mode == 23) return false;
    return mode != 21 || zombie->wave == kStreet;
}
REPLACE(0x548AC0, 0, Zombie_HasShadow, ecx)

// Those who walk into the house are seen only as far as the door. Tells whether to draw.
bool Zombie_ClipAtDoor(Zombie* zombie, Graphics* g) {
    constexpr int kInTheHouse = -4, kDoorTime = 1500, kWidth = 800;
    if (zombie->wave != kInTheHouse) return true;
    const Board* board = zombie->board;
    if (board->intro->time <= kDoorTime) return false;
    int left, bottom = 600;
    switch (board->scene) {
        case Scene::Day: case Scene::Night: left = -123; break;
        case Scene::Pool: case Scene::Fog: left = -172; break;
        case Scene::Roof: case Scene::RoofNight: left = -220; bottom = 187; break;
        default: return true;
    }
    Graphics_ClipRect(g, left - zombie->place.x, -zombie->place.y, kWidth, bottom);
    return true;
}
REPLACE(0x548B90, 0, Zombie_ClipAtDoor, edx, ecx)
}  // namespace pvzre
