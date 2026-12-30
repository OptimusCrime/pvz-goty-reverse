// Plants that shoot: the timer between actions, looking for a target, the start of the shooting animation (re/plants.md, re/plant_life.md).
#include <cmath>

#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_TargetFlags(Plant* plant, int way);
Zombie* Plant_FindTarget(Plant* plant, int row, int way);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_StopBlink(Plant* plant);
void Plant_Fire(Plant* plant, Zombie* target, int row, int way);
Projectile* ProjectilePool_Allocate(Pool<Projectile>* pool);
void Projectile_Initialise(Projectile* shot, int x, int y, int order, int row, ShotKind type);

namespace {
// Starts a part of one head's animation, to be played once.
void StartHead(Animation& head, const char* part, float rate, int mixing) {
    Reanim_PlayTrack(&head, mixing);
    head.rate = rate;
    head.loop = kHold;
    Reanim_SetPart(&head, part);
}
// A row the threepeater may shoot into: one that is there and not bare; in the sled level bare ones, too.
bool CanShootInto(const Board* board, int row) {
    if (row < 0 || row > 5) return false;
    return (board->app->mode == Mode::Bobsled && row <= 4) || board->rowKinds[row] != RowKind::Bare;
}
constexpr float kStarSpeed = 3.33f;
}  // namespace

// Looks for a target and starts to shoot at it; the shot itself leaves when `shotTime` has run out.
bool Plant_StartAction(Plant* plant, int row, int way) {
    Zombie* target = Plant_FindTarget(plant, row, way);
    if (!target) return false;
    Plant_StopBlink(plant);
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    Animation* head = FindAnimation(plant->app, plant->animations[1]);
    const PlantKind type = plant->type;
    constexpr const char* kShooting = "anim_shooting";
    if (type == PlantKind::SplitPea && way == 1) {
        StartHead(HeadOf(plant, 2), "anim_splitpea_shooting", 35, 20);
        plant->shotTime = 26;
        return true;
    }
    if (head && Reanim_HasTrack(head, kShooting)) {
        const bool twice = IsOneOf(type, PlantKind::Repeater, PlantKind::SplitPea, PlantKind::LeftRepeater), gatling = type == PlantKind::GatlingPea;
        StartHead(*head, kShooting, 35, 20);
        if (twice) head->rate = 45;
        if (gatling) head->rate = 38;
        plant->shotTime = twice ? 26 : gatling ? 100 : 35;
        return true;
    }
    if (plant->state == PlantState::CactusHigh) {  // a cactus standing high
        Plant_PlayTrack(plant, "anim_shootinghigh", kHold, 35, 20);
        plant->shotTime = 23;
    } else if (type == PlantKind::GloomShroom) {
        Plant_PlayTrack(plant, kShooting, kHold, 14, 20);
        plant->shotTime = 200;
    } else if (type == PlantKind::Cattail) {
        Plant_PlayTrack(plant, kShooting, kHold, 30, 10);
        plant->shotTime = 50;
    } else if (body && Reanim_HasTrack(body, kShooting)) {
        Plant_PlayTrack(plant, kShooting, kHold, 35, 20);
        switch (type) {
            case PlantKind::FumeShroom: plant->shotTime = 50; break;
            case PlantKind::PuffShroom: plant->shotTime = 29; break;
            case PlantKind::ScaredyShroom: plant->shotTime = 25; break;
            case PlantKind::CabbagePult: plant->shotTime = 32; break;
            case PlantKind::MelonPult: case PlantKind::WinterMelon: plant->shotTime = 36; break;
            case PlantKind::KernelPult:
                if (RandomBelow(4) == 0) {  // butter lies in the basket this time
                    Reanim_SetGroupByPrefix(&BodyOf(plant), "Cornpult_butter", 0);
                    Reanim_SetGroupByPrefix(&BodyOf(plant), "Cornpult_kernal", -1);
                    plant->state = PlantState::ButterNext;
                }
                plant->shotTime = 30;
                break;
            case PlantKind::Cactus: plant->shotTime = 35; break;
            default: plant->shotTime = 29;
        }
    } else {
        Plant_Fire(plant, target, row, way);
    }
    return true;
}
REPLACE(0x465220, 8, Plant_StartAction, esi, s0, s1)

// The threepeater shoots with all heads as soon as one of its rows has a target; heads without a row stay still.
void Plant_AimThreeRows(Plant* plant) {
    const int above = plant->row - 1, below = plant->row + 1;
    if (!Plant_FindTarget(plant, plant->row, 0) && !(CanShootInto(plant->board, above) && Plant_FindTarget(plant, above, 0)) &&
        !(CanShootInto(plant->board, below) && Plant_FindTarget(plant, below, 0))) return;
    if (CanShootInto(plant->board, below)) StartHead(HeadOf(plant, 1), "anim_shooting1", 20, 10);
    StartHead(HeadOf(plant, 2), "anim_shooting2", 20, 10);
    if (CanShootInto(plant->board, above)) StartHead(HeadOf(plant, 3), "anim_shooting3", 20, 10);
    plant->shotTime = 35;
}
REPLACE_VOID(0x4655D0, 0, Plant_AimThreeRows, edi)

// Whether one of the starfruit's five directions would meet a zombie that goes on as it does now.
bool Plant_AnyOnFiveWays(Plant* plant) {
    if (plant->bittenTime > 0) return true;
    const int flags = Plant_TargetFlags(plant, 0), x = plant->place.x + 40, y = plant->place.y + 40;
    for (Zombie& z : Zombies{plant->board}) {
        Rect body;
        Zombie_HitBox(&body, &z);
        if (!Zombie_CanBeTarget(&z, flags)) continue;
        if (z.type == ZombieKind::Boss && plant->column >= 5) return true;
        if (z.row == plant->row) {  // straight to the left
            if (body.x + body.width < x) return true;
            continue;
        }
        if (z.type == ZombieKind::Digger) body.width += 10;
        const int halfWidth = body.width / 2, halfHeight = body.height / 2;
        const double dx = static_cast<double>(Whole(halfWidth + body.x)) - Whole(x), dy = static_cast<double>(Whole(halfHeight + body.y)) - Whole(y);
        const float away = static_cast<float>(std::sqrt(static_cast<double>(static_cast<float>(dx * dx + dy * dy))));
        const float time = static_cast<float>(away / static_cast<double>(kStarSpeed));
        const int left = static_cast<int>(static_cast<double>(Zombie_XAfter(&z, time)) - halfWidth);
        if (left + body.width > x && left < x) return true;  // straight up or down

        const float up = Whole(halfHeight - y + body.y), across = Whole(halfWidth - x + left);
        const float angle = static_cast<float>(static_cast<double>(static_cast<float>(std::atan2(static_cast<double>(up), static_cast<double>(across)))) * 57.2957763671875);
        const int rows = z.row > plant->row ? z.row - plant->row : plant->row - z.row;
        if (rows < 2 ? (angle > 20 && angle < 40) || (angle < -25 && angle > -45) : (angle > 25 && angle < 35) || (angle < -28 && angle > -38)) return true;
    }
    return false;
}
REPLACE(0x4657A0, 4, Plant_AnyOnFiveWays, s0)

// For the starfruit, in spite of the name.
void Plant_StartGloom(Plant* plant) {
    if (!Plant_AnyOnFiveWays(plant)) return;
    Plant_PlayTrack(plant, "anim_shoot", kHold, 28, 20);
    plant->shotTime = 40;
}
REPLACE_VOID(0x465A20, 0, Plant_StartGloom, esi)

// Left, down, up, and to the right 30 degrees down and up.
void Plant_FireStarfruit(Plant* plant) {
    App_PlaySoundGroup(plant->app, 3);
    constexpr double kAngle = 0.5235987901687622;
    const float across = static_cast<float>(static_cast<float>(std::cos(kAngle)) * static_cast<double>(kStarSpeed));
    const float down = static_cast<float>(static_cast<float>(std::sin(kAngle)) * static_cast<double>(kStarSpeed));
    const struct { float x, y; } speeds[] = {{-kStarSpeed, 0}, {0, kStarSpeed}, {0, -kStarSpeed}, {across, down}, {across, -down}};
    for (const auto& speed : speeds) {
        Projectile* shot = ProjectilePool_Allocate(&plant->board->projectiles);
        Projectile_Initialise(shot, plant->place.x + 25, plant->place.y + 25, plant->drawOrder - 1, plant->row, ShotKind::Star);
        shot->targets = Plant_TargetFlags(plant, 0);
        shot->way = 7;
        shot->speedX = speed.x;
        shot->speedY = speed.y;
    }
}
REPLACE_VOID(0x465A60, 0, Plant_FireStarfruit, esi)

// When the timer has run out it is set again and the plant looks for a target; those that shoot more than once a round do so again a little later.
void Plant_UpdateShooting(Plant* plant) {
    if (--plant->actionTime <= 0) {
        plant->actionTime = plant->interval - RandomBelow(15);
        switch (plant->type) {
            case PlantKind::Threepeater: Plant_AimThreeRows(plant); break;
            case PlantKind::Starfruit: Plant_StartGloom(plant); break;
            case PlantKind::SplitPea: {
                Plant_StartAction(plant, plant->row, 1);
                const Animation& body = BodyOf(plant);  // the front head goes back into step with the body
                Animation& front = HeadOf(plant, 1);
                Reanim_PlayTrack(&front, 20);
                front.loop = kLoop;
                Reanim_SetPart(&front, "anim_head_idle");
                front.rate = body.rate;
                front.at = body.at;
                break;
            }
            case PlantKind::Cactus:
                if (plant->state == PlantState::CactusHigh) Plant_StartAction(plant, plant->row, 0);
                else if (plant->state == PlantState::CactusLow) Plant_StartAction(plant, plant->row, 1);
                break;
            default: Plant_StartAction(plant, plant->row, 0);
        }
    }
    if (plant->actionTime == 50 && plant->type == PlantKind::Cattail) Plant_StartAction(plant, plant->row, 0);
    if (plant->actionTime == 25) {
        if (IsOneOf(plant->type, PlantKind::Repeater, PlantKind::LeftRepeater)) Plant_StartAction(plant, plant->row, 0);
        else if (plant->type == PlantKind::SplitPea) { Plant_StartAction(plant, plant->row, 0); Plant_StartAction(plant, plant->row, 1); }
    }
}
REPLACE_VOID(0x465BE0, 0, Plant_UpdateShooting, eax)
}  // namespace pvzre
