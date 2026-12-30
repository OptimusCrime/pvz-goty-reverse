// One update of a plant: what its kind does, then glow, shaking and pictures (re/plant_life.md).
#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_TargetFlags(Plant* plant, int way);
int Plant_DrawOrder(Plant* plant);
bool Plant_IsProducer(Plant* plant);
Zombie* Plant_FindTarget(Plant* plant, int row, int way);
int Board_ColumnToPixelY(Board* board, int column, int row);
void Plant_Remove(Plant* plant);
void Plant_SetAsleep(Plant* plant, bool asleep);
void Plant_UpdateBlinking(Plant* plant);
void Plant_UpdateSquash(Plant* plant);
void Plant_UpdateDoomOrIceCharge(Plant* plant);
void Plant_UpdateChomper(Plant* plant);
void Plant_UpdateBlover(Plant* plant);
void Plant_UpdateImitater(Plant* plant);
void Plant_RemoveWhenShown(Plant* plant);
void Plant_UpdateUmbrella(Plant* plant);
void Plant_UpdateCobCannon(Plant* plant);
void Plant_UpdateCactus(Plant* plant);
void Plant_UpdateGoldMagnet(Plant* plant);
void Plant_UpdateGrowing(Plant* plant);
void Plant_UpdateProducer(Plant* plant);
void Plant_UpdateGraveBuster(Plant* plant);
void Plant_UpdateTorchwood(Plant* plant);
void Plant_UpdateBuried(Plant* plant);
void Plant_UpdateTangleKelp(Plant* plant);
void Plant_UpdateScaredy(Plant* plant);
void Plant_UpdateFumeOrGloom(Plant* plant);
void Plant_UpdateShooting(Plant* plant);
void Plant_DoSpecial(Plant* plant);
void Plant_AnimateShootingHead(Plant* plant);
void Plant_UpdateMagnet(Plant* plant);
void Plant_ShowBlinkOrSleep(Plant* plant);
void Plant_UpdateAnimation(Plant* plant);

namespace {
// The picture for a part of a plant that has been eaten at, or none while more than two thirds of its health are left.
void* WornPicture(const Plant* plant, void* little, void* much) { return plant->health < plant->fullHealth / 3 ? much : plant->health < 2 * plant->fullHealth / 3 ? little : nullptr; }
}  // namespace

// The garlic: when much of it is gone, its stem, too.
void Plant_ShowBlinkFace(Plant* plant) {
    Animation& body = BodyOf(plant);
    AnimationTrack& face = TrackOf(body, "anim_face");
    const bool worst = plant->health < plant->fullHealth / 3, damaged = plant->health < 2 * plant->fullHealth / 3;
    if (!worst && !damaged) { face.picture = nullptr; return; }
    void* worn = worst ? g_pictureGarlicWorn2 : g_pictureGarlicWorn1;
    if (face.picture == worn) return;
    face.picture = worn;
    if (worst) Reanim_SetGroupByPrefix(&body, "Garlic_stem", -1);
}
REPLACE_VOID(0x46AAB0, 0, Plant_ShowBlinkFace, eax)

void Plant_ShowPumpkinFront(Plant* plant) { TrackOf(BodyOf(plant), "Pumpkin_front").picture = WornPicture(plant, g_picturePumpkinWorn1, g_picturePumpkinWorn2); }
REPLACE_VOID(0x46AB90, 0, Plant_ShowPumpkinFront, eax)

void Plant_UpdateGlowAndRecoil(Plant* plant) {
    if (IsOneOf(plant->type, PlantKind::CherryBomb, PlantKind::Jalapeno) && plant->app->mode != Mode::Garden) {
        plant->shakeX = static_cast<float>(RandomFloatBelow(2) - 1.0);
        plant->shakeY = static_cast<float>(RandomFloatBelow(2) - 1.0);
    }
    if (plant->bittenTime > 0) --plant->bittenTime;
    if (plant->glow > 0) --plant->glow;
    if (plant->flash > 0) --plant->flash;
    if (plant->flat) { plant->frame = 0; return; }

    if (IsOneOf(plant->type, PlantKind::WallNut, PlantKind::TallNut)) Plant_ShowBlinkOrSleep(plant);
    else if (plant->type == PlantKind::Garlic) Plant_ShowBlinkFace(plant);
    else if (plant->type == PlantKind::Pumpkin) Plant_ShowPumpkinFront(plant);
    Plant_UpdateBlinking(plant);

    // The old kind of pictures: forth and back.
    int time = plant->frameTime;
    if (plant->framesForward) {
        if (time < plant->frameCount * plant->frameLength - 1) ++time;
        else { time -= plant->frameLength; plant->framesForward = false; }
    } else if (time > 0) {
        --time;
    } else {
        time += plant->frameLength;
        plant->framesForward = true;
    }
    plant->frameTime = time;
    plant->frame = time / plant->frameLength;
}
REPLACE_VOID(0x46B1E0, 0, Plant_UpdateGlowAndRecoil, eax)

// The nuts of the bowling levels: roll to the right, bounce off what they hit into another row; money for hitting several.
void Plant_UpdateRolling(Plant* plant) {
    constexpr PlantState kUp = PlantState::BowlsUp, kDown = PlantState::BowlsDown;
    constexpr int kPlayerMoney = 3;
    Rect& place = plant->place;
    Board* board = plant->board;
    App* app = plant->app;
    const bool giant = plant->type == PlantKind::GiantNut;
    if (Animation* body = FindAnimation(app, plant->animations[0]); body && Reanim_HasTrack(body, "_ground")) {
        float speed = Reanim_GroundSpeed(body);
        if (giant) speed += speed;
        place.x = static_cast<int>(static_cast<double>(place.x) - speed);
        if (place.x > 800) Plant_Remove(plant);
    }
    if (plant->state == PlantState::BowlsUp) place.y -= 2;
    else if (plant->state == PlantState::BowlsDown) place.y += 2;
    const int apart = Board_ColumnToPixelY(board, 0, plant->row) - place.y;
    if (apart < -2 || apart > 2) return;  // between two rows

    const auto turn = [plant](PlantState way) {
        plant->state = way;
        if (way == kUp) --plant->row;
        plant->drawOrder = Plant_DrawOrder(plant);
        if (way == kDown) ++plant->row;
    };
    PlantState way = plant->state;
    if (way == kUp && plant->row == 0) way = kDown;
    else if (way == kDown && plant->row == 4) way = kUp;
    Zombie* z = Plant_FindTarget(plant, plant->row, 0);
    if (!z) {
        if (IsOneOf(way, kUp, kDown)) turn(way);
        return;
    }
    const int x = place.x + place.width / 2, y = place.y + place.height / 2;
    if (plant->type == PlantKind::ExplodingNut) {
        App_PlaySoundGroup(app, 55);
        PlaySample(app, g_soundNutBlast);
        Board_KillInRadius(board, plant->row, x, y, 90, 1, true, Plant_TargetFlags(plant, 0) | 0x20);
        Effects_AddParticles(app->effects->particles, Whole(x), Whole(y), 400000, 4);
        board->shakeTime = 12;
        board->shakeX = 3;
        board->shakeY = -4;
        Plant_Remove(plant);
        return;
    }
    App_PlaySoundGroup(app, 20);
    board->shakeTime = 12;
    board->shakeX = 1;
    board->shakeY = -2;
    if (!giant && !(z->shield == ShieldKind::Door && plant->state != PlantState::Plain) && z->shield != ShieldKind::None) {
        Zombie_DamageShield(z, 400, 0);
    } else if (!giant && z->shield == ShieldKind::None && z->headItem != HeadItem::None) {
        if (z->headItem == HeadItem::Bucket) App_PlaySoundGroup(app, 46);
        else if (z->headItem == HeadItem::Cone) App_PlaySoundGroup(app, 58);
        Zombie_DamageHeadItem(z, 900, 0);
    } else {
        Zombie_TakeDamage(z, 0, 1800);
    }

    if ((!App_IsFirstAdventure(app) || board->level > 10) && plant->type == PlantKind::WallNut) {
        const int hits = ++plant->actionTime;
        if (hits >= 2) App_PlaySoundGroup(app, 4);
        if (hits == 2) {
            Board_AddCoin(board, x, y, CoinKind::Silver, kPlayerMoney);
        } else if (hits == 3) {
            Board_AddCoin(board, x - 5, y, CoinKind::Silver, kPlayerMoney);
            Board_AddCoin(board, x + 5, y, CoinKind::Silver, kPlayerMoney);
        } else if (hits == 4) {
            Board_AddCoin(board, x - 10, y, CoinKind::Silver, kPlayerMoney);
            Board_AddCoin(board, x, y, CoinKind::Silver, kPlayerMoney);
            Board_AddCoin(board, x + 10, y, CoinKind::Silver, kPlayerMoney);
        } else if (hits >= 5) {
            Board_AddCoin(board, x, y, CoinKind::Gold, kPlayerMoney);
            Board_UnlockAchievement(board, 8);
        }
    }
    if (giant) {
        if (IsOneOf(way, kUp, kDown)) turn(way);
    } else if (plant->row == 4 || plant->state == PlantState::BowlsDown) {
        turn(kUp);
    } else if (plant->row == 0 || plant->state == PlantState::BowlsUp) {
        turn(kDown);
    } else {
        turn(RandomBelow(2) ? kUp : kDown);
    }
}
REPLACE_VOID(0x4690C0, 0, Plant_UpdateRolling, edi)

void Plant_UpdateByType(Plant* plant) {
    App* app = plant->app;
    if (!plant->onBoard || IsOneOf(app->mode, Mode::Garden, Mode::Tree)) return;
    if ((plant->state == PlantState::GoesOff || plant->flat) && --plant->removeTime < 0) { Plant_Remove(plant); return; }
    if (plant->wakeTime > 0) {
        --plant->wakeTime;
        if (plant->wakeTime == 60) App_PlaySoundGroup(app, 83);
        if (plant->wakeTime == 0) Plant_SetAsleep(plant, false);
    }
    if (plant->asleep || plant->flat || plant->carried) return;
    Plant_AnimateShootingHead(plant);
    if (plant->stateTime > 0) --plant->stateTime;
    if (App_IsNutLevel(app)) { Plant_UpdateRolling(plant); return; }

    const auto restIfDone = [plant](PlantState from) { if (plant->state == from && plant->stateTime == 0) plant->state = PlantState::Plain; };
    switch (plant->type) {
        case PlantKind::Squash: Plant_UpdateSquash(plant); break;
        case PlantKind::DoomShroom: Plant_UpdateDoomOrIceCharge(plant); break;
        case PlantKind::IceShroom: if (!plant->asleep && plant->state != PlantState::GoesOff) { plant->state = PlantState::GoesOff; plant->effectTime = 100; } break;
        case PlantKind::Chomper: Plant_UpdateChomper(plant); break;
        case PlantKind::Blover: Plant_UpdateBlover(plant); break;
        case PlantKind::FlowerPot: restIfDone(PlantState::PotLands); break;
        case PlantKind::LilyPad: restIfDone(PlantState::LeafLands); break;
        case PlantKind::Imitater: Plant_UpdateImitater(plant); break;
        case PlantKind::CoffeeBean: Plant_RemoveWhenShown(plant); break;
        case PlantKind::UmbrellaLeaf: Plant_UpdateUmbrella(plant); break;
        case PlantKind::CobCannon: Plant_UpdateCobCannon(plant); break;
        case PlantKind::Cactus: Plant_UpdateCactus(plant); break;
        case PlantKind::MagnetShroom: Plant_UpdateMagnet(plant); break;
        case PlantKind::GoldMagnet: Plant_UpdateGoldMagnet(plant); break;
        case PlantKind::SunShroom: Plant_UpdateGrowing(plant); break;
        case PlantKind::GraveBuster: Plant_UpdateGraveBuster(plant); break;
        case PlantKind::Torchwood: Plant_UpdateTorchwood(plant); break;
        case PlantKind::PotatoMine: Plant_UpdateBuried(plant); break;
        case PlantKind::Spikeweed: case PlantKind::Spikerock: Plant_UpdateFumeOrGloom(plant); break;
        case PlantKind::TangleKelp: Plant_UpdateTangleKelp(plant); break;
        case PlantKind::ScaredyShroom: Plant_UpdateScaredy(plant); break;
        default: if (Plant_IsProducer(plant) || plant->type == PlantKind::Marigold) Plant_UpdateProducer(plant);
    }
    if (plant->shoots == 1) Plant_UpdateShooting(plant);
    if (plant->effectTime > 0 && --plant->effectTime == 0) Plant_DoSpecial(plant);
}
REPLACE_VOID(0x469550, 0, Plant_UpdateByType, eax)

// On the lawn only while the level runs; the bowling levels and those that show themselves go on before that.
void Plant_Update(Plant* plant) {
    App* app = plant->app;
    const bool early = app->state == AppState::Intro && App_IsNutLevel(app);
    if (plant->onBoard && !early && app->mode != Mode::Garden && app->state != AppState::Playing) {
        const Intro* intro = plant->board->intro;
        if (!(IsOneOf(intro->app->mode, Mode::Advert, Mode::Credits) && !intro->done)) return;
    }
    Plant_UpdateByType(plant);
    Plant_UpdateGlowAndRecoil(plant);
    if (plant->health < 0) Plant_Remove(plant);
    Plant_UpdateAnimation(plant);
}
REPLACE_VOID(0x46A260, 0, Plant_Update, eax)
}  // namespace pvzre
