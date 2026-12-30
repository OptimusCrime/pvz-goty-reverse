// Plants: what they reach and whom they pick (re/plants.md).
#include <cmath>

#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_TargetFlags(Plant* plant, int way);

namespace {
// The place in the middle between two points, as the original rounds it.
double Distance(float ax, float ay, float bx, float by) {
    const double dx = static_cast<double>(bx) - ax, dy = static_cast<double>(by) - ay;
    return static_cast<float>(std::sqrt(static_cast<double>(static_cast<float>(dx * dx + dy * dy))));
}
}  // namespace

// The box in which it can hit. In bowling levels the nut's own; `way` 1 is the second direction of a split pea.
Rect* Plant_Reach(Rect* box, Plant* plant, int way) {
    const Rect& p = plant->place;
    const App& app = *plant->app;
    if (app.board && (IsOneOf(app.mode, Mode::NutBowling, Mode::NutBowling2) || (app.mode == Mode::Adventure && app.player->level == 5))) {
        *box = {p.x, p.y, p.width - 20, p.height};
        return box;
    }
    if (way == 1 && plant->type == PlantKind::SplitPea) { *box = {0, p.y, p.x + 16, p.height}; return box; }
    switch (plant->type) {
        case PlantKind::LeftRepeater: *box = {0, p.y, p.x, p.height}; break;
        case PlantKind::Squash: *box = {p.x + 20, p.y, p.width - 35, p.height}; break;
        case PlantKind::Chomper: *box = {p.x + 80, p.y, 40, p.height}; break;
        case PlantKind::Spikeweed: case PlantKind::Spikerock: *box = {p.x + 20, p.y, p.width - 50, p.height}; break;
        case PlantKind::PotatoMine: *box = {p.x, p.y, p.width - 25, p.height}; break;
        case PlantKind::Torchwood: *box = {p.x + 50, p.y, 30, p.height}; break;
        case PlantKind::PuffShroom: case PlantKind::SeaShroom: *box = {p.x + 60, p.y, 230, p.height}; break;
        case PlantKind::FumeShroom: *box = {p.x + 60, p.y, 340, p.height}; break;
        case PlantKind::GloomShroom: *box = {p.x - 80, p.y - 80, 240, 240}; break;
        case PlantKind::TangleKelp: *box = p; break;
        case PlantKind::Cattail: *box = {-800, -600, 1600, 1200}; break;
        default: *box = {p.x + 60, p.y, 800, p.height};
    }
    return box;
}
REPLACE(0x46E500, 4, Plant_Reach, eax, ecx, s0)

// Of all zombies it can hit the one furthest left; for the cattail the nearest, flying ones first.
Zombie* Plant_FindTarget(Plant* plant, int row, int way) {
    const PlantKind type = plant->type;
    const int flags = Plant_TargetFlags(plant, way);
    Rect reach;
    Plant_Reach(&reach, plant, way);
    Zombie* best = nullptr;
    int bestWorth = 0;
    for (Zombie& z : Zombies{plant->board}) {
        if ((!z.hasHead || Zombie_IsPulledUnder(&z)) && IsOneOf(type, PlantKind::PotatoMine, PlantKind::Chomper, PlantKind::TangleKelp)) continue;
        const int rowsApart = z.type == ZombieKind::Boss ? 0 : z.row - row;
        const bool throughGates = plant->app->mode == Mode::Gates && IsOneOf(type, PlantKind::Peashooter, PlantKind::Cactus, PlantKind::Repeater);
        if (type == PlantKind::GloomShroom) { if (rowsApart < -1 || rowsApart > 1) continue; }
        else if (type == PlantKind::Cattail) {}
        else if (throughGates) { if (!Portal_TargetInReach(plant->board->challenge, plant, &z)) continue; }
        else if (rowsApart) continue;
        if (!Zombie_CanBeTarget(&z, flags)) continue;

        int further = 0;  // reaches this much more for one that is eating
        if (type == PlantKind::Chomper) {
            if (z.state == ZombieState::DiggerWalksBack) { reach.x += 20; reach.width -= 20; }  // digger on foot; the reach stays so for those after it
            if (z.state == ZombieState::PogoBounces || (z.type == ZombieKind::Bungee && z.targetColumn == plant->column)) continue;
            if (z.eating || plant->state == PlantState::ChomperBites) further = 60;
        } else if (type == PlantKind::PotatoMine) {
            if ((z.type == ZombieKind::Pogo && z.facesRight) || IsOneOf(z.state, ZombieState::PoleRuns, ZombieState::PoleLeaps)) continue;
            if (z.type == ZombieKind::PoleVaulter) { reach.x += 40; reach.width -= 40; }
            if (z.type == ZombieKind::Bungee && z.targetColumn != plant->column) continue;
            if (z.eating) further = 30;
        } else if (type == PlantKind::ExplodingNut) {
            if (z.state == ZombieState::PoleLeaps) continue;
        } else if (type == PlantKind::TangleKelp) {
            if (!z.inWater) continue;
        }
        Rect body;
        Zombie_HitBox(&body, &z);
        if (!throughGates && OverlapAcross(reach, body) < -further) continue;

        int worth = -body.x;
        if (type == PlantKind::Cattail) {
            const float x = static_cast<float>(plant->place.x + 40.0), y = static_cast<float>(plant->place.y + 40.0);
            worth = -static_cast<int>(Distance(x, y, Whole(body.x + body.width / 2), Whole(body.y + body.height / 2)));
            if (IsOneOf(z.state, ZombieState::BalloonFlies, ZombieState::BalloonPops)) worth += 10000;
        }
        if (!best || worth > bestWorth) { best = &z; bestWorth = worth; }
    }
    return best;
}
REPLACE(0x46DA60, 8, Plant_FindTarget, s0, s1, ecx)

// How far the nearest zombie is that would set off the mine; 1000 if there is none.
int Plant_FindBuriedTarget(Plant* plant) {
    const int flags = Plant_TargetFlags(plant, 0);
    Rect reach;
    Plant_Reach(&reach, plant, 0);
    int nearest = 1000;
    for (Zombie& z : Zombies{plant->board}) {
        if (z.row != plant->row || !Zombie_CanBeTarget(&z, flags)) continue;
        Rect body;
        Zombie_HitBox(&body, &z);
        const int gap = -OverlapAcross(reach, body);
        if (gap < nearest) nearest = gap > 0 ? gap : 0;
    }
    return nearest;
}
REPLACE(0x46DD50, 4, Plant_FindBuriedTarget, s0)
}  // namespace pvzre
