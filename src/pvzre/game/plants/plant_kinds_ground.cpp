// Plants with an action of their own: sun, growing, graves, mines, spikes, weed under water, hiding, torches (re/plants.md).
#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_TargetFlags(Plant* plant, int way);
Rect* Plant_Reach(Rect* box, Plant* plant, int way);
Zombie* Plant_FindTarget(Plant* plant, int row, int way);
int Plant_FindBuriedTarget(Plant* plant);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_PlayIdle(Plant* plant, float rate);
void Plant_AddParticle(Plant* plant, int x, int y, int order, int kind);
void Plant_Remove(Plant* plant);
void Plant_DoSpecial(Plant* plant);
bool Plant_OnRaisedGround(Plant* plant);
GridItem* Board_GridItemAt(Board* board, ItemKind type, int column, int row);
Rect* Projectile_HitBox(Rect* box, Projectile* shot);
void Projectile_TurnToFire(Projectile* shot, int column);
void Projectile_LeaveFire(Projectile* shot, int column);
void Zombie_HideWater538b50(Zombie* zombie);
void Plant_SpikesWear(Plant* plant);

// Sun and money: now and then something falls out of the plant.
void Plant_UpdateProducer(Plant* plant) {
    App* app = plant->app;
    Board* board = plant->board;
    if (!plant->onBoard || IsOneOf(app->mode, Mode::Garden, Mode::Tree) || App_IsZombiePuzzle(app) || IsOneOf(app->mode, Mode::Advert, Mode::Credits) || Board_IsEnding(board)) return;
    if (plant->type == PlantKind::Marigold && board->wavesStarted == board->waves) {  // once the last wave is there it goes on for a while only
        if (plant->state != PlantState::GardenSleeps) { plant->state = PlantState::GardenSleeps; plant->stateTime = 6000; }
        else if (plant->stateTime == 0) return;
    }
    if (app->mode == Mode::LastStand && board->challenge->state != 10) return;

    --plant->actionTime;
    if (plant->actionTime <= 100) {  // glows before
        const int glow = Curve_WholeNumber(100, 0, plant->actionTime, 0, 100, kStraight);
        if (glow > plant->glow) plant->glow = glow;
    }
    if (plant->actionTime > 0) return;
    plant->actionTime = RandomBelow(151) + (plant->interval - 150);
    App_PlaySoundGroup(app, 4);
    constexpr int kFromPlant = 2, kMoneyFromPlant = 3;
    const int x = plant->place.x, y = plant->place.y;
    switch (plant->type) {
        case PlantKind::SunShroom: Board_AddCoin(board, x, y, plant->state == PlantState::SunSmall ? CoinKind::SmallSun : CoinKind::Sun, kFromPlant); break;
        case PlantKind::Sunflower: Board_AddCoin(board, x, y, CoinKind::Sun, kFromPlant); break;
        case PlantKind::TwinSunflower:
            Board_AddCoin(board, x, y, CoinKind::Sun, kFromPlant);
            Board_AddCoin(board, x, y, CoinKind::Sun, kFromPlant);
            break;
        case PlantKind::Marigold: Board_AddCoin(board, x, y, RandomBelow(100) < 10 ? CoinKind::Gold : CoinKind::Silver, kMoneyFromPlant); break;
        default: break;
    }
    if (app->mode == Mode::BigPlants) {
        if (plant->type == PlantKind::Sunflower) Board_AddCoin(board, x, y, CoinKind::Sun, kFromPlant);
        else if (plant->type == PlantKind::Marigold) Board_AddCoin(board, x, y, CoinKind::Silver, kMoneyFromPlant);
    }
}
REPLACE_VOID(0x465D50, 0, Plant_UpdateProducer, edi)

// The sun-shroom: small (23), growing (24), large (25).
void Plant_UpdateGrowing(Plant* plant) {
    if (plant->state == PlantState::SunGrows) {
        if (BodyOf(plant).loops <= 0) return;
        Plant_PlayTrack(plant, "anim_bigidle", kLoop, RandomRate(3, 12), 10);
        plant->state = PlantState::SunLarge;
        return;
    }
    if (plant->state == PlantState::SunSmall && plant->stateTime == 0) {
        Plant_PlayTrack(plant, "anim_grow", kHold, 12, 10);
        plant->state = PlantState::SunGrows;
        App_PlaySoundGroup(plant->app, 63);
    }
    Plant_UpdateProducer(plant);
}
REPLACE_VOID(0x465F20, 0, Plant_UpdateGrowing, eax)

// Settles on a grave (8), eats it (9); then both are gone and there may be something in it.
void Plant_UpdateGraveBuster(Plant* plant) {
    const int x = plant->place.x, y = plant->place.y;
    if (plant->state == PlantState::BusterArrives) {
        if (BodyOf(plant).loops <= 0) return;
        Plant_PlayTrack(plant, "anim_idle", kLoop, 12, 10);
        plant->stateTime = 400;
        plant->state = PlantState::BusterEats;
        Plant_AddParticle(plant, x + 40, y + 40, plant->drawOrder + 4, 24);
    } else if (plant->state == PlantState::BusterEats && plant->stateTime == 0) {
        if (GridItem* grave = Board_GridItemAt(plant->board, ItemKind::Grave, plant->column, plant->row)) {
            GridItem_Remove(grave);
            ++plant->board->gravesCleared;
        }
        Effects_AddParticles(plant->app->effects->particles, Whole(x + 40), Whole(y + 80), plant->drawOrder + 4, 25);
        Plant_Remove(plant);
        Board_DropReward(plant->board, plant->place.x + 40, plant->place.y, 12);
    }
}
REPLACE_VOID(0x466020, 4, Plant_UpdateGraveBuster, s0)

// The mine: under the ground (0), rises (15), armed (16). Its light blinks the faster the nearer a zombie is.
void Plant_UpdateBuried(Plant* plant) {
    if (plant->state == PlantState::Plain) {
        if (plant->stateTime) return;
        const Rect& p = plant->place;
        Effects_AddParticles(plant->app->effects->particles, Whole(p.x + p.width / 2), Whole(p.y + p.height / 2), plant->drawOrder, 49);
        Plant_PlayTrack(plant, "anim_rise", kHold, 18, 20);
        plant->state = PlantState::MineRises;
        App_PlaySoundGroup(plant->app, 80);
    } else if (plant->state == PlantState::MineRises) {
        Animation& body = BodyOf(plant);
        if (body.loops <= 0) return;
        const float rate = RandomRate(3, 12);
        Plant_PlayTrack(plant, "anim_armed", kLoop, rate, 0);
        Animation* light = App_AddReanim(plant->app, 0, 0, plant->drawOrder + 2, g_plantRows[static_cast<int>(plant->type)].animation);
        light->loop = kLoop;
        light->rate = static_cast<float>(rate - 2.0);
        Reanim_SetPart(light, "anim_glow");
        light->frameCount = 10;
        Reanim_ShowOnlyGlow(light);
        Reanim_KeepUntilGone(light, "anim_glow");
        plant->lightAnimation = light->id;
        Reanim_AttachTo(light, &body, "anim_light");
        plant->state = PlantState::MineReady;
        plant->blinkTime = RandomBelow(400) + 400;
    } else if (plant->state == PlantState::MineReady) {
        if (Plant_FindTarget(plant, plant->row, 0)) Plant_DoSpecial(plant);
        else if (Animation* light = FindAnimation(plant->app, plant->lightAnimation)) light->frameCount = Curve_WholeNumber(200, 50, Plant_FindBuriedTarget(plant), 10, 3, kStraight);
    }
}
REPLACE_VOID(0x4661D0, 0, Plant_UpdateBuried, eax)

// Takes hold of a zombie in the water (34) and drags it under: at 50 it goes down, at 20 the water closes, at 0 both are gone.
void Plant_UpdateTangleKelp(Plant* plant) {
    if (plant->state != PlantState::KelpPulls) {
        Zombie* z = Plant_FindTarget(plant, plant->row, 0);
        if (!z) return;
        App_PlaySoundGroup(plant->app, 68);
        plant->state = PlantState::KelpPulls;
        plant->stateTime = 100;
        Zombie_Splash(z, 0);
        int x = -13, y = 15;
        if (z->type == ZombieKind::Snorkel) { x = -43; y = 55; }
        if (z->state == ZombieState::DolphinRides) { x = -20; y = 37; }
        if (Animation* arms = Zombie_AttachReanim(z, 51, x, y)) {
            Reanim_SetPart(arms, "anim_Grab");
            arms->rate = 24;
            arms->loop = kHold;
        }
        plant->target = z->id;
        return;
    }
    if (plant->stateTime == 50) {
        if (Zombie* z = plant->board->zombies.Find(plant->target)) {
            z->heightKind = HeightKind::PulledUnder;
            Zombie_StopEating(z);
            Zombie_HideWater538b50(z);
            Zombie_Splash(z, 0);
        }
    }
    if (plant->stateTime == 20) {
        const int order = 10000 * plant->row + 307000;
        Animation* splash = App_AddReanim(plant->app, Whole(plant->place.x - 23), Whole(plant->place.y + 7), order, 32);
        splash->scaleX = splash->scaleY = 1.3f;
        Effects_AddParticles(plant->app->effects->particles, Whole(plant->place.x + 31), Whole(plant->place.y + 64), order, 22);
        App_PlaySoundGroup(plant->app, 53);
    }
    if (plant->stateTime == 0) {
        Plant_Remove(plant);
        if (Zombie* z = plant->board->zombies.Find(plant->target)) {
            Zombie_Remove(z);
            Zombie_DropLoot(z);
        }
    }
}
REPLACE_VOID(0x466410, 4, Plant_UpdateTangleKelp, s0)

void Plant_StartSpikes(Plant* plant) {
    if (plant->state == PlantState::SpikesSting) return;
    Plant_PlayTrack(plant, "anim_attack", kHold, 18, 20);
    PlaySample(plant->app, g_soundThrow);
    plant->state = PlantState::SpikesSting;
    plant->stateTime = 100;
}
REPLACE_VOID(0x4666D0, 0, Plant_StartSpikes, esi)

// Hurts everything it reaches, on its own height only. A vehicle that must stop (flag 32) loses its tyres and the plant wears.
void Plant_DamageRow(Plant* plant, int damageFlags) {
    const int flags = Plant_TargetFlags(plant, 0);
    Rect reach;
    Plant_Reach(&reach, plant, 0);
    for (Zombie& z : Zombies{plant->board}) {
        const int rowsApart = z.type == ZombieKind::Boss ? 0 : z.row - plant->row, most = plant->type == PlantKind::GloomShroom ? 1 : 0;
        if (rowsApart < -most || rowsApart > most) continue;
        if (z.raised != Plant_OnRaisedGround(plant) || !Zombie_CanBeTarget(&z, flags)) continue;
        Rect body;
        Zombie_HitBox(&body, &z);
        if (OverlapAcross(reach, body) <= 0) continue;
        int damage = 20;
        if (IsOneOf(z.type, ZombieKind::IceMachine, ZombieKind::Catapult) && damageFlags & 0x20) {
            damage = 1800;
            if (plant->type == PlantKind::Spikerock) Plant_SpikesWear(plant); else Plant_Remove(plant);
        }
        Zombie_TakeDamage(&z, damageFlags, damage);
        App_PlaySoundGroup(plant->app, 1);
    }
}
REPLACE_VOID(0x465010, 8, Plant_DamageRow, s0, s1)

// The spikerock loses one of its three stages at 300, 150 and 0.
void Plant_SpikesWear(Plant* plant) {
    Animation& body = BodyOf(plant);
    Plant_StartSpikes(plant);
    plant->health -= 50;
    if (plant->health <= 300) Reanim_SetTrackGroup(&body, "bigspike3", -1);
    if (plant->health <= 150) Reanim_SetTrackGroup(&body, "bigspike2", -1);
    if (plant->health <= 0) {
        App_PlaySoundGroup(plant->app, 21);
        Plant_Remove(plant);
    }
}
REPLACE_VOID(0x464F10, 0, Plant_SpikesWear, esi)

// For the two kinds of spikes, in spite of the name: the weed stings once in a round, the rock twice.
void Plant_UpdateFumeOrGloom(Plant* plant) {
    if (plant->state != PlantState::SpikesSting) {
        if (Plant_FindTarget(plant, plant->row, 0)) Plant_StartSpikes(plant);
        return;
    }
    const int time = plant->stateTime;
    if (time == 0) plant->state = PlantState::Plain;
    else if (plant->type == PlantKind::Spikerock ? time == 70 || time == 32 : time == 75) Plant_DamageRow(plant, 0x21);
    if (BodyOf(plant).loops > 0) Plant_PlayIdle(plant, RandomRate(3, 12));
}
REPLACE_VOID(0x466720, 0, Plant_UpdateFumeOrGloom, eax)

// Shoots (1), ducks (20), stays down (21) while an enemy is near, comes up again (22).
void Plant_UpdateScaredy(Plant* plant) {
    if (plant->shotTime > 0) return;
    bool near = false;
    for (Zombie& z : Zombies{plant->board}) {
        Rect body;
        Zombie_HitBox(&body, &z);
        const int rowsApart = z.type == ZombieKind::Boss ? 0 : z.row - plant->row;
        if (z.turned || z.gone || IsOneOf(z.state, ZombieState::Dying, ZombieState::Burnt, ZombieState::Mown) || rowsApart < -1 || rowsApart > 1) continue;
        if (Rect_NearCircle(&body, plant->place.x, plant->place.y + 20, 120)) { near = true; break; }
    }
    const auto shown = [plant] { return BodyOf(plant).loops > 0; };
    if (plant->state == PlantState::Ready) {
        if (near) { plant->state = PlantState::ScaredyDucks; Plant_PlayTrack(plant, "anim_scared", kHold, 10, 10); }
    } else if (plant->state == PlantState::ScaredyDucks) {
        if (shown()) { plant->state = PlantState::ScaredyHides; Plant_PlayTrack(plant, "anim_scaredidle", kLoop, 0, 10); }
    } else if (plant->state == PlantState::ScaredyHides) {
        if (!near) { plant->state = PlantState::ScaredyRises; Plant_PlayTrack(plant, "anim_grow", kHold, RandomRate(5, 7), 10); }
    } else if (plant->state == PlantState::ScaredyRises) {
        if (shown()) { plant->state = PlantState::Ready; Plant_PlayIdle(plant, RandomRate(5, 10)); }
    }
    if (plant->state != PlantState::Ready) plant->actionTime = plant->interval;
}
REPLACE_VOID(0x4667D0, 4, Plant_UpdateScaredy, s0)

// Peas that pass burn from then on; frozen ones only thaw.
void Plant_UpdateTorchwood(Plant* plant) {
    Rect reach;
    Plant_Reach(&reach, plant, 0);
    for (Projectile& shot : Projectiles{plant->board}) {
        if (shot.row != plant->row || !IsOneOf(shot.type, ShotKind::Pea, ShotKind::SnowPea)) continue;
        Rect box;
        Projectile_HitBox(&box, &shot);
        if (OverlapAcross(reach, box) < 10) continue;
        if (shot.type == ShotKind::Pea) Projectile_TurnToFire(&shot, plant->column); else Projectile_LeaveFire(&shot, plant->column);
    }
}
REPLACE_VOID(0x4669B0, 4, Plant_UpdateTorchwood, s0)
}  // namespace pvzre
