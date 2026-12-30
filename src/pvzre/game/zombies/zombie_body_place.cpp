// Where the parts of a zombie are drawn and hit, by type, step and state (re/zombie_life.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
float Sum(double a, double b) { return static_cast<float>(a + b); }

// The head nods with the steps of the old pictures.
void PlaceHead(BodyPlace* place, const Zombie& z) {
    struct Nod { int x, y; };
    static constexpr Nod kSteps[] = {{50, 2}, {49, 1}, {49, 2}, {48, 4}, {48, 5}, {48, 4}, {48, 2}, {49, 1}, {49, 2}, {50, 4}, {50, 5}};
    const Nod nod = z.eating ? Nod{47, 4} : z.frame >= 0 && z.frame <= 10 ? kSteps[z.frame] : Nod{50, 4};
    place->headX = nod.x; place->headY = nod.y; place->neckY = nod.y / 2;
}
void ShiftByType(BodyPlace* place, Z type) {
    double x = 0, y = 0;
    switch (type) {
        case Z::Football: y = -16; break;
        case Z::Yeti: y = -20; break;
        case Z::Catapult: x = -25; y = -18; break;
        case Z::Pogo: y = 16; break;
        case Z::Balloon: y = 17; break;
        case Z::PoleVaulter: x = -6; y = -11; break;
        case Z::IceMachine: x = 68; y = -23; break;
        case Z::Giant: case Z::RedEyedGiant: y = -8; break;
        case Z::BobsledTeam: y = -12; break;
        default: break;
    }
    place->x = Sum(place->x, x); place->y = Sum(place->y, y);
}
// With its dolphin: as it leaps in, rides, leaps over a plant, swims.
void PlaceDolphinRider(BodyPlace* place, const Zombie& z) {
    const double up = -static_cast<double>(z.height);
    if (z.state == ZombieState::DolphinDives) {
        const float at = SurelyBodyOf(&z)->at;
        if (at >= 0.56f && at <= 0.65f) place->clip = 0;
        else if (at >= 0.75f) place->clip = Sum(up, -10);
    } else if (z.state == ZombieState::DolphinRides) {
        place->x = Sum(place->x, 70);
        place->clip = Sum(up, z.heightKind == HeightKind::PulledUnder ? -15 : -10);
    } else if (z.state == ZombieState::DolphinLeaps) {
        place->x = static_cast<float>(z.height + 70.0 + place->x);
        const float at = SurelyBodyOf(&z)->at;
        if (at <= 0.05999999865889549) place->clip = Sum(up, -10);
        else if (at >= 0.5f && at <= 0.76f) place->clip = -13;
    } else if (IsOneOf(z.state, ZombieState::DolphinSwims, ZombieState::Dying)) {
        place->y = Sum(place->y, 50);
        if (z.state == ZombieState::Dying) place->clip = Sum(up, 44);
        else if (z.heightKind == HeightKind::PulledUnder) place->clip = Sum(up, 36);
    } else if (IsOneOf(z.state, ZombieState::DolphinWalks, ZombieState::DolphinLeft) && z.heightKind == HeightKind::LeavesWater) place->clip = -z.height;
}
}

void Zombie_PlaceEffects(BodyPlace* place, Zombie* zombie) {
    const Zombie& z = *zombie;
    place->x = static_cast<float>(static_cast<double>(z.x) - z.place.x);
    place->y = static_cast<float>(static_cast<double>(z.y) - z.place.y);
    PlaceHead(place, z);
    if (z.type != Z::DolphinRider) ShiftByType(place, z.type);
    place->bodyY = -z.height;
    const auto onRaisedGround = [&] { if (Zombie_OnRaisedGround(zombie)) place->bodyY = Sum(place->bodyY, -30); };
    if (z.state == ZombieState::RisesFromGrave) {  // out of the ground
        const float earth = static_cast<float>(z.stateTime);
        place->clip = z.inWater ? place->bodyY : Sum(place->bodyY, earth < 40 ? earth : 40);
        return onRaisedGround();
    }
    place->clip = kNoClip;
    if (z.type == Z::DolphinRider) PlaceDolphinRider(place, z);
    else if (z.type == Z::Snorkel) {
        if (z.state == ZombieState::SnorkelDives) { if (SurelyBodyOf(zombie)->at >= 0.800000011920929) place->clip = -10; }
        else if (z.inWater) place->clip = Sum(Sum(-static_cast<double>(z.height), -5), 20 - 20.0 * z.size);
    } else if (z.inWater) {
        place->clip = Sum(Sum(-static_cast<double>(z.height), -7), 10 - 10.0 * z.size);
        if (z.eating) place->clip = Sum(place->clip, 7);
    } else if (z.state == ZombieState::DancerRises) { place->clip = -z.height; onRaisedGround(); }
    else if (IsOneOf(z.state, ZombieState::DiggerComesUp, ZombieState::DiggerComesUpLate)) { if (z.stateTime > 20) place->clip = -z.height; }
    else if (z.type == Z::Bungee) { place->x = Sum(place->x, -18); onRaisedGround(); }
}
REPLACE_VOID(0x542440, 0, Zombie_PlaceEffects, esi, ecx)
}  // namespace pvzre
