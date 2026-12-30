// What becomes of a plant: asleep, flattened, used up, replaced, gone; and what the ones that work once do (re/plants.md, re/plant_life.md).
#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_TargetFlags(Plant* plant, int way);
int Plant_DrawOrder(Plant* plant);
bool Plant_IsAbsent(Plant* plant);
bool Plant_StandsStill(Plant* plant);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_StopBlink(Plant* plant);
void Plant_DoSpecial(Plant* plant);
void Plant_RemoveEffects(Plant* plant);
Plant* Board_PotAt(Board* board, int column, int row);
GridItem* Board_GridItemAt(Board* board, int type, int column, int row);
Zombie* Board_FindBoss(Board* board);
float Random_Between(float from, float to);

namespace {
constexpr int kLadder = 3;
PlantsOn OnSquareOf(const Plant* plant) {
    PlantsOn on;
    Board_PlantsAt(&on, plant->board, plant->column, plant->row);
    return on;
}
void RemoveLadder(const Plant* plant) { if (GridItem* ladder = Board_GridItemAt(plant->board, kLadder, plant->column, plant->row)) GridItem_Remove(ladder); }
void Shake(Board* board) { board->shakeTime = 12; board->shakeX = 3; board->shakeY = -4; }
void Achieve(App* app, int which) { const bool show = true; Achievements_Unlock(&which, app, &show); }
}  // namespace

// A kelp lets its zombie go down with it, a ladder falls, and an empty pot begins to move again.
void Plant_Remove(Plant* plant) {
    if (plant->onBoard && plant->type == PlantKind::TangleKelp)
        if (Zombie* held = plant->board->zombies.Find(plant->target)) Zombie_DieWithLoot(held);
    plant->gone = true;
    Plant_RemoveEffects(plant);
    if (plant->type != PlantKind::CoffeeBean) {
        if (!plant->onBoard) return;
        RemoveLadder(plant);
    }
    if (!plant->onBoard) return;
    const PlantsOn on = OnSquareOf(plant);
    Plant* top = on.over ? on.over : on.plant ? on.plant : on.around ? on.around : on.under;
    Plant* pot = Board_PotAt(plant->board, plant->column, plant->row);
    if (pot && top == pot) plant->app->effects->animations->block[pot->animations[0] & 0xFFFF].rate = RandomRate(5, 10);
}
REPLACE_VOID(0x46DE50, 4, Plant_Remove, s0)

void Plant_SetAsleep(Plant* plant, bool asleep) {
    if (plant->asleep == asleep || Plant_IsAbsent(plant)) return;
    plant->asleep = asleep;
    if (asleep) {
        float x = static_cast<float>(plant->place.x + 50.0), y = static_cast<float>(plant->place.y + 40.0);
        if (plant->type == PlantKind::FumeShroom) x += 12;
        else if (plant->type == PlantKind::ScaredyShroom) y -= 20;
        else if (plant->type == PlantKind::GloomShroom) y -= 12;
        Animation* sleep = App_AddReanim(plant->app, x, y, plant->drawOrder + 2, 68);
        sleep->loop = kLoop;
        sleep->rate = RandomRate(2, 6);
        sleep->at = RandomFloatBelow(0.9f);
        plant->sleepAnimation = sleep->id;
    } else {
        App_FreeReanim(plant->app, plant->sleepAnimation);
        plant->sleepAnimation = 0;
    }
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    if (!body) return;
    const auto goOn = [body](const char* part) {  // another part, at the same place in it
        const float at = body->at;
        Reanim_PlayTrack(body, 20);
        Reanim_SetPart(body, part);
        body->at = at;
    };
    const bool grown = !Plant_StandsStill(plant) && plant->type == PlantKind::SunShroom;
    if (asleep) {
        if (grown) Reanim_SetPart(body, "anim_bigsleep");
        else if (Reanim_HasTrack(body, "anim_sleep")) goOn("anim_sleep");
        else body->rate = 1;
        Plant_StopBlink(plant);
        return;
    }
    if (grown) Reanim_SetPart(body, "anim_bigidle");
    else if (Reanim_HasTrack(body, "anim_idle")) goOn("anim_idle");
    if (body->rate < 2 && Plant_StandsStill(plant)) body->rate = Random_Between(10, 15);
}
REPLACE_VOID(0x464B70, 4, Plant_SetAsleep, edi, s0)

// Those that work once go off instead of being flattened; a mine only when it is ready.
void Plant_Squish(Plant* plant) {
    if (Plant_IsAbsent(plant)) return;
    if (!plant->asleep && (IsOneOf(plant->type, PlantKind::CherryBomb, PlantKind::Jalapeno, PlantKind::DoomShroom, PlantKind::IceShroom) || (plant->type == PlantKind::PotatoMine && plant->state != PlantState::Plain))) {
        Plant_DoSpecial(plant);
        return;
    }
    if (plant->type == PlantKind::Squash && plant->state != PlantState::Plain) return;
    plant->drawOrder = 10000 * plant->row + 301008;
    plant->flat = true;
    plant->removeTime = 500;
    App_PlaySoundGroup(plant->app, 21);
    Plant_RemoveEffects(plant);
    RemoveLadder(plant);
    if (App_IsZombiePuzzle(plant->app)) IZombie_SunForPlant(plant->board->challenge, plant);
}
REPLACE_VOID(0x468F60, 4, Plant_Squish, s0)

void Plant_FreezeAll(Plant* plant) {
    Board* board = plant->board;
    for (Zombie& z : Zombies{board}) Zombie_Freeze(&z);
    board->poolFrozen = 300;
    if (Particles* sparkle = plant->app->effects->particles->systems.Find(board->poolSparkle)) sparkle->hidden = true;
    if (Zombie* boss = Board_FindBoss(board)) Boss_PutOutFireBall(boss);
}
REPLACE_VOID(0x46C870, 0, Plant_FreezeAll, edi)

void Plant_BurnRow(Plant* plant, int row) {
    const int flags = Plant_TargetFlags(plant, 0);
    Board* board = plant->board;
    for (Zombie& z : Zombies{board}) {
        if (!IsBossOrInRow(z, plant->row) || !Zombie_CanBeTarget(&z, flags)) continue;
        if (z.frozen > 0) Zombie_EndFreeze(&z);
        if (z.slowed > 0) { z.slowed = 0; Zombie_SetAnimationSpeed(&z); }
        Zombie_Burn(&z);
    }
    for (GridItem& item : GridItems{board}) if (item.row == row && item.type == kLadder) GridItem_Remove(&item);
    Zombie* boss = Board_FindBoss(board);
    if (boss && boss->ballRow == row) Boss_MeltIceBall(boss);
}
REPLACE_VOID(0x46C900, 4, Plant_BurnRow, edi, s0)

// Balloons leave the lawn, fog goes away for a while.
void Plant_BlowAway(Plant* plant) {
    for (Zombie& z : Zombies{plant->board}) if (!z.gone && z.state == ZombieState::BalloonFlies) z.blownAway = true;
    PlaySample(plant->app, g_soundBlover);
    plant->board->fogBlownFor = 4000;
}
REPLACE_VOID(0x46CA00, 4, Plant_BlowAway, s0)

void Plant_RemoveSquare(Plant* plant) { for (Plant& other : Plants{plant->board}) if (other.row == plant->row && other.column == plant->column) Plant_Remove(&other); }
REPLACE_VOID(0x46CAA0, 0, Plant_RemoveSquare, edi)

// What the plants do that work once, and the umbrella each time something falls on it.
void Plant_DoSpecial(Plant* plant) {
    App* app = plant->app;
    Board* board = plant->board;
    const int x = plant->place.x + plant->place.width / 2, y = plant->place.y + plant->place.height / 2, flags = Plant_TargetFlags(plant, 0);
    constexpr int kFront = 400000;
    switch (plant->type) {
        case PlantKind::Blover:
            if (plant->state == PlantState::GoesOff) return;
            plant->state = PlantState::GoesOff;
            Plant_BlowAway(plant);
            return;
        case PlantKind::CherryBomb:
            App_PlaySoundGroup(app, 55);
            App_PlaySoundGroup(app, 65);
            if (Board_KillInRadius(board, plant->row, x, y, 115, 1, true, flags) >= 10) Achieve(app, 5);
            Effects_AddParticles(app->effects->particles, Whole(x), Whole(y), kFront, 4);
            break;
        case PlantKind::DoomShroom:
            PlaySample(app, g_soundDoom);
            Board_KillInRadius(board, plant->row, x, y, 250, 3, true, flags);
            Plant_RemoveSquare(plant);
            Effects_AddParticles(app->effects->particles, Whole(x), Whole(y), kFront, 30);
            Board_AddCrater(board, plant->column, plant->row)->count = 18000;
            break;
        case PlantKind::Jalapeno:
            App_PlaySoundGroup(app, 56);
            App_PlaySoundGroup(app, 65);
            Board_BurnRow(board, plant->row);
            Shake(board);
            Plant_BurnRow(plant, plant->row);
            board->iceTime[plant->row] = 20;
            Plant_Remove(plant);
            return;
        case PlantKind::UmbrellaLeaf:
            if (IsOneOf(plant->state, PlantState::UmbrellaOpens, PlantState::UmbrellaOpen)) return;
            plant->state = PlantState::UmbrellaOpens;
            plant->stateTime = 5;
            Plant_PlayTrack(plant, "anim_block", kHold, 22, 0);
            return;
        case PlantKind::IceShroom:
            App_PlaySoundGroup(app, 18);
            Plant_FreezeAll(plant);
            App_AddParticles(app, Whole(x), Whole(y), kFront, 42);
            Plant_Remove(plant);
            return;
        case PlantKind::PotatoMine: {
            PlaySample(app, g_soundMine);
            const int middle = x - 20;
            if (Board_KillInRadius(board, plant->row, middle, y, 60, 0, false, flags) >= 1) Achieve(app, 4);
            App_AddParticles(app, static_cast<float>(middle + 20.0), Whole(y), 10000 * plant->row + 307000, 48);
            break;
        }
        case PlantKind::CoffeeBean: {
            Plant* sleeper = OnSquareOf(plant).plant;
            if (sleeper && sleeper->asleep) sleeper->wakeTime = 100;
            plant->state = PlantState::GoesOff;
            Plant_PlayTrack(plant, "anim_crumble", kHold, 22, 20);
            App_PlaySoundGroup(app, 69);
            return;
        }
        default: return;
    }
    Shake(board);
    Plant_Remove(plant);
}
REPLACE_VOID(0x46CAF0, 4, Plant_DoSpecial, s0)

// The imitater is gone and the plant it has copied stands there, in grey or washed out.
void Plant_Imitate(Plant* plant) {
    Plant_Remove(plant);
    Plant* copy = Board_AddPlantWithEffects(plant->board, plant->column, plant->row, plant->copied, PlantKind::Imitater);
    const std::uint32_t colour = IsOneOf(plant->copied, PlantKind::HypnoShroom, PlantKind::Squash, PlantKind::PotatoMine, PlantKind::Garlic, PlantKind::LilyPad) ? 1 : 0;
    for (const std::uint32_t id : copy->animations) if (Animation* part = FindAnimation(plant->app, id)) part->colour = colour;
}
REPLACE_VOID(0x46D010, 0, Plant_Imitate, eax)

void Plant_UpdateImitater(Plant* plant) {
    if (plant->state != PlantState::ImitaterTurns) {
        if (plant->stateTime) return;
        plant->state = PlantState::ImitaterTurns;
        Plant_PlayTrack(plant, "anim_explode", kHold, 26, 0);
        return;
    }
    Animation& body = BodyOf(plant);
    if (Reanim_PassedTime(&body, 0.8f)) Effects_AddParticles(plant->app->effects->particles, Whole(plant->place.x + 40), Whole(plant->place.y + 40), 400000, 71);
    if (body.loops > 0) Plant_Imitate(plant);
}
REPLACE_VOID(0x46D140, 0, Plant_UpdateImitater, edi)

// Is this one of the plants that grow on another, and is that the one it needs? A cattail only where no other one stands on the lily pad.
bool Plant_IsUpgradeOver(Plant* plant, PlantKind type) {
    const PlantKind below = plant->type;
    switch (type) {
        case PlantKind::GatlingPea: return below == PlantKind::Repeater;
        case PlantKind::WinterMelon: return below == PlantKind::MelonPult;
        case PlantKind::TwinSunflower: return below == PlantKind::Sunflower;
        case PlantKind::Spikerock: return below == PlantKind::Spikeweed;
        case PlantKind::GoldMagnet: return below == PlantKind::MagnetShroom;
        case PlantKind::GloomShroom: return below == PlantKind::FumeShroom;
        case PlantKind::CobCannon: return below == PlantKind::KernelPult && Board_CannonFitsAt(plant->board, plant->column, plant->row);
        case PlantKind::Cattail: {
            if (below != PlantKind::LilyPad) return false;
            const Plant* on = OnSquareOf(plant).plant;
            return !on || on->type != PlantKind::Cattail;
        }
        default: return false;
    }
}
REPLACE(0x469860, 4, Plant_IsUpgradeOver, ecx, s0)

// The cannon takes two squares: the plant below may be its right half, too.
bool Plant_IsUpgradeSquare(Plant* plant, PlantKind type) {
    if (type == PlantKind::CobCannon && plant->type == PlantKind::KernelPult)
        return Board_CannonFitsAt(plant->board, plant->column, plant->row) || Board_CannonFitsAt(plant->board, plant->column - 1, plant->row);
    return Plant_IsUpgradeOver(plant, type);
}
REPLACE(0x469810, 0, Plant_IsUpgradeSquare, esi, eax)

int Plant_RechargeTime(PlantKind type, PlantKind copied) {
    if (Seed_IsZombiePacket(type)) return 0;
    return g_plantRows[static_cast<int>(type == PlantKind::Imitater && copied != PlantKind::None ? copied : type)].recharge;
}
REPLACE(0x46E3A0, 0, Plant_RechargeTime, ecx, edx)
}  // namespace pvzre
