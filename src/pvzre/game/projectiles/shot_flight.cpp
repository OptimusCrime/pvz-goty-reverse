// Shots: start, flight, what they meet, the end (re/projectiles.md).
#include <cmath>

#include "game/plants/plant_parts.h"

namespace pvzre {
int Board_PixelToColumn(Board* board, int x, int y);
int Board_ColumnToPixelY(Board* board, int column, int row);
int Board_PixelToRowOrFirst(Board* board, int x, int y);
float Random_Between(float from, float to);
bool Plant_IsAbsent(Plant* plant);
Rect* Plant_HitBox(Rect* box, Plant* plant);
Rect* Plant_Reach(Rect* box, Plant* plant, int way);
void Plant_DoSpecial(Plant* plant);
Rect* Projectile_HitBox(Rect* box, Projectile* shot);
int Projectile_DamageFlags(Projectile* shot, Zombie* target);
bool Projectile_IsSplash(Projectile* shot, Zombie* target);
bool Projectile_PassesRaised(Projectile* shot);
void Projectile_Hit(Projectile* shot, Zombie* target);

namespace {
constexpr int kThrown = 1, kToNextRow = 2, kFollows = 9;  // ways to move
constexpr int kFront = 400000;
int DamageOf(const Projectile* shot) { return g_shotRows[static_cast<int>(shot->type)].damage; }
int ColumnAt(Board* board, int x, int y) { const int column = Board_PixelToColumn(board, x, y); return column > 0 ? column : 0; }
void DropAttached(Projectile* shot, void (*drop)(Attachment*)) {
    if (!shot->attached) return;
    Attachment* attachment = g_effects->attachments->Find(shot->attached);
    shot->attached = 0;
    if (attachment) drop(attachment);
}
void HurtPlant(Plant* plant, const Projectile* shot) {
    plant->health -= DamageOf(shot);
    if (plant->glow <= 25) plant->glow = 25;
}
struct Direction { float x, y; };
Direction Normalised(Direction d) {
    const float squares = static_cast<float>(static_cast<double>(d.x) * d.x + static_cast<double>(d.y) * d.y);
    const float length = static_cast<float>(std::sqrt(static_cast<double>(squares)));
    if (length == 0) return d;
    return {static_cast<float>(static_cast<double>(d.x) / length), static_cast<float>(static_cast<double>(d.y) / length)};
}
}  // namespace

void Projectile_Initialise(Projectile* shot, int x, int y, int order, int row, ShotKind type) {
    Board* board = shot->board;
    const int column = ColumnAt(board, x, y);
    const float startX = Whole(x), startY = Whole(y);
    shot->type = type;
    shot->x = startX;
    shot->y = startY;
    shot->height = shot->speedX = shot->speedY = shot->speedHeight = shot->gravity = 0;
    shot->shadowY = static_cast<float>(Board_ColumnToPixelY(board, column, row) + 67.0);
    shot->lastTorch = shot->spare = -1;
    shot->way = shot->frame = 0;
    shot->frames = 1;
    shot->row = row;
    shot->targetX = 0;
    shot->targets = 0;
    shot->gone = false;
    shot->attached = 0;
    shot->targetRow = 0;
    shot->followed = 0;
    shot->startedHigh = board->squares[column][row] == SquareKind::High;
    if (IsOneOf(board->scene, Scene::Roof, Scene::RoofNight) && startX < 480) shot->shadowY = static_cast<float>(shot->shadowY - 12.0);
    shot->drawOrder = order;
    shot->angle = shot->turning = 0;
    shot->place.width = shot->place.height = 40;
    shot->age = shot->waiting = shot->frameLength = 0;

    const auto tumble = [shot](float angle) { shot->angle = angle; shot->turning = static_cast<float>(RandomFloatBelow(0.06f) - static_cast<double>(0.08f)); };
    const auto trail = [&](int kind, double dx) {
        Particles* system = App_AddParticles(shot->app, static_cast<float>(startX + dx), static_cast<float>(startY + 13.0), kFront, kind);
        Attachment_AddParticles(&shot->attached, system, static_cast<float>(dx), 13);
    };
    switch (type) {
        case ShotKind::Cabbage: case ShotKind::Butter: tumble(-0.8796459436416626f); break;
        case ShotKind::Melon: case ShotKind::WinterMelon: tumble(-1.2566370964050293f); break;
        case ShotKind::Kernel: shot->turning = Random_Between(-0.2f, -0.08f); break;
        case ShotKind::SnowPea: trail(45, 8); break;
        case ShotKind::Puff: trail(50, 13); break;
        case ShotKind::Cob:
            shot->place.width = Image_GetWidth(g_pictureCob);
            shot->place.height = Image_GetHeight(g_pictureCob);
            shot->angle = 1.5707963705062866f;
            break;
        case ShotKind::BossBall:
            shot->angle = RandomFloatBelow(6.2831854820251465f);
            shot->turning = Random_Between(0.05f, 0.1f);
            break;
        case ShotKind::Star:
            shot->shadowY = static_cast<float>(shot->shadowY + 15.0);
            shot->turning = Random_Between(0.05f, 0.1f);
            if (RandomBelow(2) == 0) shot->turning = -shot->turning;
            break;
        default: break;
    }
    shot->frameTime = 0;
    shot->place.x = static_cast<int>(shot->x);
    shot->place.y = static_cast<int>(shot->y);
}
REPLACE_VOID(0x474750, 20, Projectile_Initialise, s0, s1, s2, s3, eax, s4)

// What a zombie's shot meets: the pea none of the low plants, and of a square the pumpkin first; the thrown ball what stands on top.
Plant* Projectile_FindPlant(Projectile* shot) {
    Rect box;
    Projectile_HitBox(&box, shot);
    const bool pea = shot->type == ShotKind::ZombiePea;
    for (Plant& plant : Plants{shot->board}) {
        if (plant.row != shot->row) continue;
        if (pea && IsOneOf(plant.type, PlantKind::PuffShroom, PlantKind::SunShroom, PlantKind::PotatoMine, PlantKind::Spikeweed, PlantKind::Spikerock, PlantKind::LilyPad)) continue;
        Rect body;
        Plant_HitBox(&body, &plant);
        if (OverlapAcross(box, body) <= 8) continue;
        PlantsOn on;
        Board_PlantsAt(&on, shot->board, plant.column, plant.row);
        if (pea) return on.around ? on.around : on.plant ? on.plant : on.under;
        return on.over ? on.over : on.plant ? on.plant : on.around ? on.around : on.under;
    }
    return nullptr;
}
REPLACE(0x474AB0, 4, Projectile_FindPlant, s0)

// Just before a torch it has not been through yet: then it hits nothing until it burns.
bool Projectile_AtTorch(Projectile* shot) {
    if (shot->way != 0 || !IsOneOf(shot->type, ShotKind::Pea, ShotKind::SnowPea)) return false;
    for (Plant& plant : Plants{shot->board}) {
        if (plant.type != PlantKind::Torchwood || plant.row != shot->row || Plant_IsAbsent(&plant) || shot->lastTorch == plant.column) continue;
        Rect reach, box;
        Plant_Reach(&reach, &plant, 0);
        Projectile_HitBox(&box, shot);
        box.x += 40;
        if (OverlapAcross(reach, box) > 10) return true;
    }
    return false;
}
REPLACE(0x474C40, 0, Projectile_AtTorch, edi)

// The leftmost zombie the shot touches.
Zombie* Projectile_FindZombie(Projectile* shot) {
    if (Projectile_AtTorch(shot)) return nullptr;
    Rect box;
    Projectile_HitBox(&box, shot);
    Zombie* best = nullptr;
    int bestX = 0;
    for (Zombie& z : Zombies{shot->board}) {
        if (!IsBossOrInRow(z, shot->row) || !Zombie_CanBeTarget(&z, shot->targets)) continue;
        if (z.state == ZombieState::SnorkelSwims && !(shot->height > 45)) continue;
        if (shot->type == ShotKind::Star && shot->age < 25 && !(shot->speedX < 0) && z.type == ZombieKind::Digger) continue;
        Rect body;
        Zombie_HitBox(&body, &z);
        if (OverlapAcross(box, body) < 0 || (best && z.place.x >= bestX)) continue;
        best = &z;
        bestX = z.place.x;
    }
    return best;
}
REPLACE(0x474D50, 4, Projectile_FindZombie, s0)

void Projectile_Remove(Projectile* shot) {
    shot->gone = true;
    if (IsOneOf(shot->type, ShotKind::Puff, ShotKind::SnowPea)) {  // its trail fades by itself
        if (Attachment* trail = g_effects->attachments->Find(shot->attached)) Attachment_FadeOutParticles(trail);
        DropAttached(shot, Attachment_Detach);
    } else {
        DropAttached(shot, Attachment_Free);
    }
}
REPLACE_VOID(0x476B70, 0, Projectile_Remove, eax)

void Projectile_CheckHit(Projectile* shot) {
    Board* board = shot->board;
    if ((shot->way == 5 && shot->age >= 75) || shot->x > 800 || static_cast<double>(shot->place.width) + shot->x < 0) { Projectile_Remove(shot); return; }
    if (shot->way == kFollows) {
        Zombie* z = board->zombies.Find(shot->followed);
        if (!z || !Zombie_CanBeTarget(z, shot->targets)) return;
        Rect box, body;
        Projectile_HitBox(&box, shot);
        Zombie_HitBox(&body, z);
        if (OverlapAcross(box, body) >= 0 && shot->y > body.y && shot->y < body.y + body.height) Projectile_Hit(shot, z);
        return;
    }
    if (shot->type == ShotKind::Star && (shot->y > 600 || shot->y < 40)) { Projectile_Remove(shot); return; }
    if (IsOneOf(shot->type, ShotKind::Pea, ShotKind::Star) && static_cast<double>(shot->shadowY) - shot->y > 90) return;  // too high
    if (shot->way == 8) return;
    if (shot->type == ShotKind::ZombiePea) {
        Plant* plant = Projectile_FindPlant(shot);
        if (!plant) return;
        HurtPlant(plant, shot);
        App_PlaySoundGroup(shot->app, 1);
        App_AddParticles(shot->app, static_cast<float>(shot->x - 3.0), static_cast<float>(shot->y + 17.0), shot->drawOrder + 1, 37);
        Projectile_Remove(shot);
        return;
    }
    Zombie* z = Projectile_FindZombie(shot);
    if (z && !(z->raised && Projectile_PassesRaised(shot))) Projectile_Hit(shot, z);
}
REPLACE_VOID(0x474E90, 4, Projectile_CheckHit, s0)

void Projectile_CheckGround(Projectile* shot) {
    const float above = static_cast<float>(static_cast<double>(shot->shadowY) - shot->y);
    if (IsOneOf(shot->type, ShotKind::Pea, ShotKind::SnowPea, ShotKind::FirePea, ShotKind::Spike, ShotKind::Cob) && above < 28) { Projectile_Hit(shot, nullptr); return; }
    if (shot->type == ShotKind::Puff && above < 0) { Projectile_Hit(shot, nullptr); return; }
    if (shot->type == ShotKind::Star && above < 23) { Projectile_Hit(shot, nullptr); return; }
    if (IsOneOf(shot->way, 6, kFollows) || shot->startedHigh || !IsOneOf(shot->type, ShotKind::Pea, ShotKind::SnowPea, ShotKind::Star, ShotKind::Puff, ShotKind::FirePea)) return;
    const int column = ColumnAt(shot->board, static_cast<int>(shot->x) + 30, static_cast<int>(shot->y));
    if (shot->board->squares[column][shot->row] == SquareKind::High) Projectile_Hit(shot, nullptr);
}
REPLACE_VOID(0x4750E0, 0, Projectile_CheckGround, esi)

// Melons reach the rows next to theirs; fire only its own, and nothing it can not set alight.
bool Projectile_InSplash(Zombie* zombie, Projectile* shot) {
    Rect box, body;
    Projectile_HitBox(&box, shot);
    const bool fire = shot->type == ShotKind::FirePea;
    if (fire) box.width = 100;
    int rowsApart = zombie->row - shot->row;
    Zombie_HitBox(&body, zombie);
    if (fire && (IsOneOf(zombie->type, ZombieKind::Catapult, ZombieKind::IceMachine) || IsOneOf(zombie->shield, ShieldKind::Door, ShieldKind::Ladder))) return false;
    if (zombie->type == ZombieKind::Boss) rowsApart = 0;
    if (fire ? rowsApart != 0 : rowsApart < -1 || rowsApart > 1) return false;
    return Zombie_CanBeTarget(zombie, shot->targets) && OverlapAcross(box, body) >= 0;
}
REPLACE(0x4752C0, 4, Projectile_InSplash, eax, s0)

// The one it hits takes all, the others a third; if they are many, less, so that together it is no more than seven times the damage.
void Projectile_Splash(Projectile* shot, Zombie* target) {
    int others = 0;
    for (Zombie& z : Zombies{shot->board}) if (&z != target && Projectile_InSplash(&z, shot)) ++others;
    const int damage = DamageOf(shot), most = shot->type == ShotKind::FirePea ? damage : 7 * damage;
    int part = damage / 3;
    if (part * others > most) {
        part = damage * most / (part * others * 3);
        if (part < 1) part = 1;
    }
    for (Zombie& z : Zombies{shot->board})
        if (Projectile_InSplash(&z, shot)) Zombie_TakeDamage(&z, Projectile_DamageFlags(shot, &z), &z == target ? damage : part);
}
REPLACE_VOID(0x4753A0, 4, Projectile_Splash, eax, s0)

// In an arc. It hits only on its way down, from a height that depends on what it is; an umbrella keeps it off.
void Projectile_MoveThrown(Projectile* shot) {
    App* app = shot->app;
    Board* board = shot->board;
    const bool cob = shot->type == ShotKind::Cob;
    if (cob && shot->height < -700) {  // out of sight: comes down over its target
        shot->speedHeight = 8;
        shot->row = shot->targetRow;
        shot->x = shot->targetX;
        const int column = ColumnAt(board, static_cast<int>(shot->targetX), 0);
        shot->y = Whole(Board_ColumnToPixelY(board, column, shot->targetRow));
        shot->shadowY = static_cast<float>(shot->y + 67.0);
        shot->angle = -1.5707963705062866f;
    }
    shot->speedHeight = static_cast<float>(static_cast<double>(shot->gravity) + shot->speedHeight);
    if (app->mode == Mode::HeavyShots) shot->speedHeight = static_cast<float>(static_cast<double>(shot->speedHeight) + shot->gravity);
    shot->x = static_cast<float>(static_cast<double>(shot->speedX) + shot->x);
    shot->y = static_cast<float>(static_cast<double>(shot->speedY) + shot->y);
    shot->height = static_cast<float>(static_cast<double>(shot->speedHeight) + shot->height);
    const bool up = shot->speedHeight < 0;
    if (up && (cob || shot->type == ShotKind::BossBall)) return;
    if (shot->age > 20) {
        if (up) return;
        float from = 0;
        switch (shot->type) {
            case ShotKind::Butter: from = -32; break;
            case ShotKind::BossBall: from = 60; break;
            case ShotKind::Melon: case ShotKind::WinterMelon: from = -35; break;
            case ShotKind::Cabbage: case ShotKind::Kernel: from = -30; break;
            case ShotKind::Cob: from = -60; break;
            default: break;
        }
        if (board->rowKinds[shot->row] == RowKind::Water) from += 40;
        if (!(shot->height > from)) return;
    }
    Plant* plant = nullptr;
    Zombie* z = nullptr;
    if (IsOneOf(shot->type, ShotKind::BossBall, ShotKind::ZombiePea)) plant = Projectile_FindPlant(shot);
    else z = Projectile_FindZombie(shot);
    const bool landed = shot->height > (cob ? -40 : 80);
    if (plant) {
        Plant* umbrella = Board_UmbrellaAt(board, plant->column, plant->row);
        if (!umbrella) {
            HurtPlant(plant, shot);
            App_PlaySoundGroup(app, 1);
            Projectile_Remove(shot);
        } else if (umbrella->state == PlantState::UmbrellaOpen) {
            App_PlaySoundGroup(app, 1);
            App_AddParticles(app, static_cast<float>(shot->x + 20.0), static_cast<float>(shot->y + 20.0), kFront + 1, 55);
            Projectile_Remove(shot);
        } else if (umbrella->state != PlantState::UmbrellaOpens) {
            App_PlaySoundGroup(app, 73);
            Plant_DoSpecial(umbrella);
        }
        return;
    }
    if (!z && !landed) return;
    if (!cob) { Projectile_Hit(shot, z); return; }
    const int before = Board_CountGargantuars(board);
    Board_KillInRadius(board, shot->row, static_cast<int>(shot->x + 80.0), static_cast<int>(shot->y + 40.0), 115, 1, true, shot->targets);
    board->cobKills += before - Board_CountGargantuars(board);
    if (board->cobKills >= 2) Board_UnlockAchievement(board, 13);
    Projectile_Hit(shot, nullptr);
}
REPLACE_VOID(0x4754A0, 4, Projectile_MoveThrown, s0)

// All other ways: to the right or left, into the next row, in any direction, after a zombie, rolling off a roof.
void Projectile_MoveStraight(Projectile* shot) {
    Board* board = shot->board;
    constexpr float kSpeed = 3.33f;
    const auto across = [shot](double by) { shot->x = static_cast<float>(shot->x + by); };
    const auto fly = [shot] {
        shot->y = static_cast<float>(static_cast<double>(shot->y) + shot->speedY);
        shot->x = static_cast<float>(static_cast<double>(shot->speedX) + shot->x);
        shot->shadowY = static_cast<float>(static_cast<double>(shot->shadowY) + shot->speedY);
    };
    switch (shot->way) {
        case 6: across(-static_cast<double>(kSpeed)); break;
        case kFollows: {
            Zombie* z = board->zombies.Find(shot->followed);
            if (z && Zombie_CanBeTarget(z, shot->targets)) {
                Rect body;
                Zombie_HitBox(&body, z);
                const float goalX = Zombie_XAfter(z, 0), goalY = Whole(body.height / 2 + body.y);
                const float x = static_cast<float>(static_cast<double>(shot->place.width / 2) + shot->x), y = static_cast<float>(static_cast<double>(shot->place.height / 2) + shot->y);
                const Direction to = Normalised({static_cast<float>(static_cast<double>(goalX) - x), static_cast<float>(static_cast<double>(goalY) - y)});
                const float turn = static_cast<float>(shot->age * static_cast<double>(0.001f));  // the longer it flies the better it steers
                const float byX = static_cast<float>(static_cast<double>(to.x) * turn), byY = static_cast<float>(static_cast<double>(to.y) * turn);
                const Direction now = Normalised({static_cast<float>(static_cast<double>(byX) + shot->speedX), static_cast<float>(static_cast<double>(byY) + shot->speedY)});
                shot->speedX = static_cast<float>(now.x * 2.0);
                shot->speedY = static_cast<float>(now.y * 2.0);
                shot->angle = -static_cast<float>(std::atan2(static_cast<double>(shot->speedY), static_cast<double>(shot->speedX)));
            }
            fly();
            shot->row = Board_PixelToRowOrFirst(board, static_cast<int>(shot->x), static_cast<int>(shot->y));
            break;
        }
        case 7:
            fly();
            if (shot->speedY != 0) shot->row = Board_PixelToRowOrFirst(board, static_cast<int>(shot->x), static_cast<int>(shot->y));
            break;
        case 3: case 4:
            if (shot->age < 60) shot->y = static_cast<float>(shot->y - 0.5);
            across(shot->way == 3 ? kSpeed : -static_cast<double>(kSpeed));
            break;
        case 8:
            if (shot->speedHeight < 0) {
                float speed = static_cast<float>(shot->speedHeight + static_cast<double>(0.002f));
                if (!(speed < 0)) speed = 0;
                shot->speedHeight = speed;
                shot->y = static_cast<float>(static_cast<double>(shot->y) + speed);
                shot->angle = static_cast<float>(static_cast<double>(speed) * static_cast<double>(-0.70000005f) * static_cast<double>(0.7853981852531433f) + static_cast<double>(0.3f));
            }
            across(0.4f);
            break;
        default:
            across(kSpeed);
            if (shot->way == kToNextRow) {
                shot->y = static_cast<float>(static_cast<double>(shot->y) + shot->speedY);
                shot->speedY = static_cast<float>(shot->speedY * static_cast<double>(0.97f));
                shot->shadowY = static_cast<float>(static_cast<double>(shot->speedY) + shot->shadowY);
            }
    }
    if (shot->app->mode == Mode::HeavyShots) {
        shot->speedHeight = static_cast<float>(shot->speedHeight + static_cast<double>(shot->way == 8 ? 0.004f : 0.2f));
        shot->y = static_cast<float>(static_cast<double>(shot->speedHeight) + shot->y);
    }
    Projectile_CheckHit(shot);
    Projectile_CheckGround(shot);
}
REPLACE_VOID(0x4758D0, 4, Projectile_MoveStraight, s0)

// The slope of a roof lifts its shadow, and the shot itself where it is thrown or rolls.
void Projectile_Move(Projectile* shot) {
    if (shot->frameLength > 0) {
        shot->frameTime = (shot->frameTime + 1) % (shot->frames * shot->frameLength);
        shot->frame = shot->frameTime / shot->frameLength;
    }
    const int row = shot->row;
    const float before = Board_GroundHeight(shot->board, row, shot->x);
    if (shot->way == kThrown) Projectile_MoveThrown(shot); else Projectile_MoveStraight(shot);
    float slope = static_cast<float>(static_cast<double>(Board_GroundHeight(shot->board, row, shot->x)) - before);
    if (shot->type == ShotKind::Cob) slope = 0;
    if (IsOneOf(shot->way, 8, kThrown)) shot->y = static_cast<float>(static_cast<double>(shot->y) + slope);
    if (shot->way == kThrown) shot->height = static_cast<float>(static_cast<double>(shot->height) - slope);
    shot->shadowY = static_cast<float>(static_cast<double>(slope) + shot->shadowY);
    shot->place.x = static_cast<int>(shot->x);
    shot->place.y = static_cast<int>(static_cast<double>(shot->height) + shot->y);
}
REPLACE_VOID(0x475CA0, 0, Projectile_Move, esi)

void Projectile_HitSound(Projectile* shot, Zombie* target) {
    App* app = shot->app;
    bool plain = true;  // the ordinary splat as well
    switch (shot->type) {
        case ShotKind::Kernel: App_PlaySoundGroup(app, 32); return;
        case ShotKind::Butter: App_PlaySoundGroup(app, 43); plain = false; break;
        case ShotKind::FirePea: if (Projectile_IsSplash(shot, target)) { App_PlaySoundGroup(app, 38); return; } break;
        case ShotKind::Melon: case ShotKind::WinterMelon: App_PlaySoundGroup(app, 62); plain = false; break;
        default: break;
    }
    if (target && target->headItem == HeadItem::Bucket) { App_PlaySoundGroup(app, 46); return; }
    if (target && IsOneOf(target->headItem, HeadItem::Cone, HeadItem::MinersHat, HeadItem::Helmet)) App_PlaySoundGroup(app, 58);
    if (plain) App_PlaySoundGroup(app, 1);
}
REPLACE_VOID(0x475D60, 4, Projectile_HitSound, eax, s0)

// Damage, then what is seen of it: on the zombie, or on the ground without one.
void Projectile_Hit(Projectile* shot, Zombie* target) {
    App* app = shot->app;
    Projectile_HitSound(shot, target);
    if (Projectile_IsSplash(shot, target)) {
        if (shot->type == ShotKind::FirePea && target) Zombie_EndSlowDown(target);
        Projectile_Splash(shot, target);
    } else if (target) {
        Zombie_TakeDamage(target, Projectile_DamageFlags(shot, target), DamageOf(shot));
    }

    const float lastX = static_cast<float>(static_cast<double>(shot->x) - shot->speedX);
    const float lastY = static_cast<float>(static_cast<double>(shot->height) + shot->y - shot->speedY - shot->speedHeight);
    float x = static_cast<float>(shot->x + 12.0), y = static_cast<float>(shot->y + 12.0);
    const int order = shot->drawOrder + 1;
    const auto add = [app](float atX, float atY, int drawOrder, int kind) { Effects_AddParticles(app->effects->particles, atX, atY, drawOrder, kind); };
    int splat = -1;
    switch (shot->type) {
        case ShotKind::Melon: case ShotKind::WinterMelon:
            add(static_cast<float>(lastX + 30.0), static_cast<float>(lastY + 30.0), order, shot->type == ShotKind::Melon ? 0 : 1);
            break;
        case ShotKind::Cob: {
            const float middleX = static_cast<float>(shot->x + 80.0), middleY = static_cast<float>(shot->y + 40.0);
            add(middleX, middleY, 10000 * shot->targetRow + 200002, 68);
            add(middleX, middleY, order, 3);
            PlaySample(app, g_soundDoom);
            shot->board->shakeTime = 12;
            shot->board->shakeX = 3;
            shot->board->shakeY = -4;
            break;
        }
        case ShotKind::Pea: splat = 37; x = static_cast<float>(x - 15.0); break;
        case ShotKind::SnowPea: splat = 43; x = static_cast<float>(x - 15.0); break;
        case ShotKind::FirePea:
            if (Projectile_IsSplash(shot, target)) {
                Animation* flames = App_AddReanim(app, static_cast<float>(shot->x + 38.0), static_cast<float>(shot->y - 20.0), order, 34);
                flames->at = 0.25f;
                flames->rate = 24;
                flames->scaleX = 0.7f;
                flames->scaleY = 0.4f;
            }
            break;
        case ShotKind::Star: splat = 41; break;
        case ShotKind::Puff: splat = 40; x = static_cast<float>(x - 20.0); break;
        case ShotKind::Cabbage: splat = 39; x = static_cast<float>(lastX - 38.0); y = static_cast<float>(lastY + 23.0); break;
        case ShotKind::Butter:
            splat = 38;
            x = static_cast<float>(lastX - 20.0);
            y = static_cast<float>(lastY + 63.0);
            if (target) Zombie_Hold(target);
            break;
        default: break;
    }
    if (splat >= 0 && target) {
        float dx = static_cast<float>(x + 52.0 - target->place.x), dy = static_cast<float>(static_cast<double>(y) - target->place.y);
        if (IsOneOf(target->state, ZombieState::SnorkelSwims, ZombieState::DolphinSwims)) dy = static_cast<float>(dy + 60.0);
        if (shot->way == 6) dx = static_cast<float>(dx - 80.0);
        else if (shot->x > target->place.x + 40 && shot->way != kThrown) dx = static_cast<float>(dx - 60.0);
        dy = dy <= 20 ? 20 : dy < 100 ? dy : 100;
        Zombie_AttachParticles(target, static_cast<int>(dx), static_cast<int>(dy), splat);
    } else if (splat >= 0) {
        add(x, y, order, splat);
    }
    Projectile_Remove(shot);
}
REPLACE_VOID(0x476030, 0, Projectile_Hit, ecx, eax)

void Projectile_Update(Projectile* shot) {
    ++shot->age;
    if (shot->app->state != AppState::Playing) {
        const Intro* intro = shot->board->intro;
        if (!IsOneOf(intro->app->mode, Mode::Advert, Mode::Credits) || intro->done) return;
    }
    const bool inFrontAtOnce = IsOneOf(shot->type, ShotKind::Pea, ShotKind::SnowPea, ShotKind::Cabbage, ShotKind::Melon, ShotKind::WinterMelon, ShotKind::Kernel, ShotKind::Butter, ShotKind::Cob, ShotKind::ZombiePea);
    if (shot->age > (inFrontAtOnce ? 0 : 20)) shot->drawOrder = 10000 * shot->row + 305000;
    if (shot->waiting > 0) --shot->waiting;
    shot->angle = static_cast<float>(static_cast<double>(shot->turning) + shot->angle);
    Projectile_Move(shot);
    Attachment_UpdateAtPlace(&shot->attached, shot->x, static_cast<float>(static_cast<double>(shot->height) + shot->y));
}
REPLACE_VOID(0x476490, 0, Projectile_Update, eax)

// Through a torch: once for each one.
void Projectile_TurnToFire(Projectile* shot, int column) {
    if (shot->lastTorch == column) return;
    shot->lastTorch = column;
    shot->type = ShotKind::FirePea;
    App_PlaySoundGroup(shot->app, 39);
    float dx = -25;
    Animation* flame = App_AddReanim(shot->app, 0, 0, 0, 90);
    if (shot->way == 6) { flame->scaleX = -1; flame->scaleY = 1; dx = 55; }  // to the left
    flame->loop = kLoop;
    flame->moveX = static_cast<float>(static_cast<double>(shot->x) + dx);
    flame->moveY = static_cast<float>(shot->y - 25.0);
    flame->rate = RandomRate(30, 50);
    Attachment_AddReanim(&shot->attached, flame, dx, -25);
}
REPLACE_VOID(0x476D00, 4, Projectile_TurnToFire, s0, eax)

// A frozen pea becomes an ordinary one.
void Projectile_LeaveFire(Projectile* shot, int column) {
    if (shot->lastTorch == column) return;
    DropAttached(shot, Attachment_Free);
    shot->type = ShotKind::Pea;
    shot->lastTorch = column;
    App_PlaySoundGroup(shot->app, 3);
}
REPLACE_VOID(0x476E50, 0, Projectile_LeaveFire, eax, ebx)
}  // namespace pvzre
