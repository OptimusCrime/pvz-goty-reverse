// The shot leaves the plant: its kind, where it starts and how it flies (re/projectiles.md).
#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_TargetFlags(Plant* plant, int way);
void Plant_DamageRow(Plant* plant, int damageFlags);
void Plant_FireStarfruit(Plant* plant);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_ShootFrame(Plant* plant, int* x, int* y);
Plant* Board_PotAt(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
int Board_PixelToRowOrFirst(Board* board, int x, int y);

namespace {
ShotKind ShotOf(PlantKind type, int way) {
    switch (type) {
        case PlantKind::SnowPea: return ShotKind::SnowPea;
        case PlantKind::PuffShroom: case PlantKind::ScaredyShroom: case PlantKind::SeaShroom: return ShotKind::Puff;
        case PlantKind::Cactus: case PlantKind::Cattail: return ShotKind::Spike;
        case PlantKind::CabbagePult: return ShotKind::Cabbage;
        case PlantKind::KernelPult: return way == 1 ? ShotKind::Butter : ShotKind::Kernel;
        case PlantKind::MelonPult: return ShotKind::Melon;
        case PlantKind::WinterMelon: return ShotKind::WinterMelon;
        case PlantKind::CobCannon: return ShotKind::Cob;
        default: return ShotKind::Pea;
    }
}
// Where the shot starts, from the plant's own place; the heads of the pea plants nod.
Shift StartOf(Plant* plant, int way) {
    int x = 0, y = 0;
    switch (plant->type) {
        case PlantKind::PuffShroom: return {40, 40};
        case PlantKind::SeaShroom: return {45, 63};
        case PlantKind::CabbagePult: return {5, -12};
        case PlantKind::MelonPult: case PlantKind::WinterMelon: return {25, -46};
        case PlantKind::Cattail: return {20, -3};
        case PlantKind::KernelPult: if (way == 0) return {19, -37}; if (way == 1) return {12, -56}; return {10, 5};
        case PlantKind::Peashooter: case PlantKind::SnowPea: case PlantKind::Repeater: Plant_ShootFrame(plant, &x, &y); return {x + 24, y - 33};
        case PlantKind::LeftRepeater: Plant_ShootFrame(plant, &x, &y); return {27 - x, y - 33};
        case PlantKind::GatlingPea: Plant_ShootFrame(plant, &x, &y); return {x + 34, y - 33};
        case PlantKind::SplitPea: Plant_ShootFrame(plant, &x, &y); return {way == 1 ? x - 64 : x + 24, y - 33};
        case PlantKind::Threepeater: return {45, 10};
        case PlantKind::ScaredyShroom: return {29, 21};
        case PlantKind::Cactus: return way == 0 ? Shift{93, -50} : Shift{70, 23};
        case PlantKind::CobCannon: return {-44, -184};
        default: return {10, 5};
    }
}
// Thrown so that it comes down where the target will be after 50 updates; without one, far to the right.
void Throw(Projectile* shot, const Plant* plant, Zombie* target, int x, int y) {
    float across, down = 0;
    if (target) {
        Rect body;
        Zombie_HitBox(&body, target);
        across = static_cast<float>(static_cast<Real>(Zombie_XAfter(target, 50)) - x - 30.0);
        down = Whole(body.y - y);
        if (target->state == ZombieState::DolphinRides) across = static_cast<float>(across - 60.0);
        if (target->type == ZombieKind::Pogo && target->facesRight) across = static_cast<float>(across - 60.0);
        if (target->state == ZombieState::SnorkelSwims) across = static_cast<float>(across - 40.0);
        if (target->type == ZombieKind::Boss) down = Whole(Board_ColumnToPixelY(plant->board, 8, plant->row) - y);
    } else {
        across = static_cast<float>(700.0 - x);
    }
    if (across < 40) across = 40;
    shot->way = 1;
    shot->speedX = static_cast<float>(across / 120.0);
    shot->speedY = 0;
    shot->speedHeight = static_cast<float>(down / 120.0_r - 7.0_r);
    shot->gravity = 0.115f;
}
}  // namespace

void Plant_Fire(Plant* plant, Zombie* target, int row, int way) {
    App* app = plant->app;
    const PlantKind type = plant->type;
    if (type == PlantKind::FumeShroom) {
        Plant_DamageRow(plant, 2);
        App_PlaySoundGroup(app, 30);
        return;
    }
    if (type == PlantKind::GloomShroom) { Plant_DamageRow(plant, 2); return; }
    if (type == PlantKind::Starfruit) { Plant_FireStarfruit(plant); return; }

    const ShotKind kind = ShotOf(type, way);
    App_PlaySoundGroup(app, 3);
    if (IsOneOf(type, PlantKind::SnowPea, PlantKind::WinterMelon)) App_PlaySoundGroup(app, 27);
    else if (IsOneOf(type, PlantKind::PuffShroom, PlantKind::ScaredyShroom, PlantKind::SeaShroom)) App_PlaySoundGroup(app, 29);
    const Shift start = StartOf(plant, way);
    const int x = plant->place.x + start.x;
    int y = plant->place.y + start.y;
    if (Board_PotAt(plant->board, plant->column, plant->row)) y -= 5;

    const int order = 10000 * plant->row + 306001;
    if (type == PlantKind::SnowPea) App_AddParticles(app, Whole(x + 8), Whole(y + 13), order, 44);
    else if (type == PlantKind::PuffShroom) App_AddParticles(app, Whole(x + 18), Whole(y + 13), order, 51);
    else if (type == PlantKind::ScaredyShroom) App_AddParticles(app, Whole(x + 27), Whole(y + 13), order, 51);

    Projectile* shot = Board_AddProjectile(plant->board, x, y, plant->drawOrder - 1, row, kind);
    shot->targets = Plant_TargetFlags(plant, way);
    switch (type) {
        case PlantKind::CabbagePult: case PlantKind::KernelPult: case PlantKind::MelonPult: case PlantKind::WinterMelon: Throw(shot, plant, target, x, y); break;
        case PlantKind::Threepeater:  // over into the row next to it
            if (row == plant->row) break;
            shot->way = 2;
            shot->speedY = row < plant->row ? -3.0f : 3.0f;
            shot->shadowY = static_cast<float>(shot->shadowY + (row < plant->row ? 80.0 : -80.0));
            break;
        case PlantKind::PuffShroom: case PlantKind::SeaShroom: shot->way = 5; break;
        case PlantKind::SplitPea: if (way == 1) shot->way = 6; break;
        case PlantKind::LeftRepeater: shot->way = 6; break;
        case PlantKind::Cattail:
            shot->speedX = 2;
            shot->way = 9;
            shot->followed = target->id;
            break;
        case PlantKind::CobCannon:
            shot->targets = Plant_TargetFlags(plant, 0);
            shot->way = 1;
            shot->speedX = 0.001f;
            shot->speedY = shot->gravity = 0;
            shot->speedHeight = -8;
            shot->targetX = Whole(plant->targetX - 40);
            shot->targetRow = Board_PixelToRowOrFirst(plant->board, plant->targetX, plant->targetY);
            break;
        default: break;
    }
}
REPLACE_VOID(0x46D2A0, 16, Plant_Fire, s0, s1, s2, s3)

// The player has chosen where the cob goes; it leaves with the animation.
void Plant_LaunchCob(Plant* plant, int x, int y) {
    plant->state = PlantState::CannonFires;
    plant->shotTime = 206;
    Plant_PlayTrack(plant, "anim_shooting", kHold, 12, 20);
    plant->targetX = static_cast<int>(x - 47.0_r);
    plant->targetY = y;
    AnimationTrack& cob = TrackOf(BodyOf(plant), "CobCannon_cob");
    cob.colour[0] = g_colourPlain.red;
    cob.colour[1] = g_colourPlain.green;
    cob.colour[2] = g_colourPlain.blue;
    cob.colour[3] = g_colourPlain.alpha;
}
REPLACE_VOID(0x46D1F0, 8, Plant_LaunchCob, eax, s0, s1)
}  // namespace pvzre
