// A new plant: what every one starts with, its animation and heads, then what is special to its kind (re/plants.md).
#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_DrawOrder(Plant* plant);
float Plant_DrawOffset(Plant* plant, PlantKind type, Board* board, int column, int row);
bool Plant_StandsStill(Plant* plant);
void Plant_SetAsleep(Plant* plant, bool asleep);
void Plant_AddParticle(Plant* plant, int x, int y, int order, int kind);
float Random_Between(float from, float to);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);

namespace {
constexpr const char* kIdle = "anim_idle";

// A head that shoots by itself while the stem goes on: starts at `idle` and hangs on `stem`.
Animation& AddHead(Plant* plant, int number, int animation, Animation& body, const char* idle, const char* stem) {
    Animation* head = App_AddReanim(plant->app, 0, 0, plant->drawOrder + 2, animation);
    head->loop = kLoop;
    head->rate = body.rate;
    Reanim_SetPart(head, idle);
    plant->animations[number] = head->id;
    if (stem) Reanim_AttachTo(head, &body, stem);
    return *head;
}
// Parts vanish when their next picture is not shown, unless this is off.
void KeepParts(Animation& body) {
    for (int i = 0; i < body.data->trackCount; ++i) body.tracks[i].vanishes = false;
}
Animation* AddBody(Plant* plant, int animation) {
    const float down = Plant_DrawOffset(plant, plant->type, plant->board, plant->column, plant->row);
    Animation* body = App_AddReanim(plant->app, 0, down, plant->drawOrder + 1, animation);
    body->loop = kLoop;
    body->rate = RandomRate(5, 10);
    if (Reanim_HasTrack(body, kIdle)) Reanim_SetPart(body, kIdle);
    if (plant->app->board && App_IsNutLevel(plant->app) && Reanim_HasTrack(body, "_ground")) {  // it rolls
        Reanim_SetPart(body, "_ground");
        if (IsOneOf(plant->type, PlantKind::WallNut, PlantKind::ExplodingNut)) body->rate = Random_Between(12, 18);
        else if (plant->type == PlantKind::GiantNut) body->rate = Random_Between(6, 10);
    }
    body->hanging = true;
    plant->animations[0] = body->id;
    plant->blinkTime = RandomBelow(400) + 400;
    return body;
}
void StartKind(Plant* plant, PlantKind type, Animation* body, int animation) {
    const auto shiftALittle = [plant](int down) {
        plant->place.x += RandomBelow(10) - 5;
        plant->place.y += RandomBelow(2 * down) - down;
    };
    const auto blinkLate = [plant] { plant->blinkTime = RandomBelow(1000) + 1000; };
    switch (type) {
        case PlantKind::Blover:
            plant->effectTime = 50;
            if (Plant_StandsStill(plant)) {
                Reanim_SetPart(body, "anim_blow");
                body->rate = 20;
                body->loop = kHold;
            } else {
                Reanim_SetPart(body, kIdle);
                body->rate = 10;
            }
            break;
        case PlantKind::Peashooter: case PlantKind::SnowPea: case PlantKind::Repeater: case PlantKind::LeftRepeater: case PlantKind::GatlingPea:
            if (body) {
                body->rate = RandomRate(5, 15);
                Animation& head = AddHead(plant, 1, animation, *body, "anim_head_idle", nullptr);
                const char* stem = Reanim_HasTrack(body, "anim_stem") ? "anim_stem" : Reanim_HasTrack(body, kIdle) ? kIdle : nullptr;
                if (stem) Reanim_AttachTo(&head, body, stem);
            }
            break;
        case PlantKind::SplitPea:
            body->rate = Random_Between(15, 20);
            AddHead(plant, 1, animation, *body, "anim_head_idle", kIdle);
            AddHead(plant, 2, animation, *body, "anim_splitpea_idle", kIdle);
            break;
        case PlantKind::Threepeater:
            body->rate = Random_Between(15, 20);
            AddHead(plant, 1, animation, *body, "anim_head_idle1", "anim_head1");
            AddHead(plant, 2, animation, *body, "anim_head_idle2", "anim_head2");
            AddHead(plant, 3, animation, *body, "anim_head_idle3", "anim_head3");
            break;
        case PlantKind::WallNut: case PlantKind::GiantNut: plant->health = 4000; blinkLate(); break;
        case PlantKind::ExplodingNut:
            plant->health = 4000;
            blinkLate();
            body->tint[0] = 255;  // red
            body->tint[1] = body->tint[2] = 64;
            body->tint[3] = 255;
            break;
        case PlantKind::TallNut: plant->health = 8000; plant->place.height = 80; blinkLate(); break;
        case PlantKind::Garlic: plant->health = 400; KeepParts(*body); break;
        case PlantKind::GoldMagnet: case PlantKind::MagnetShroom: case PlantKind::TangleKelp: KeepParts(*body); break;
        case PlantKind::Imitater:
            body->rate = Random_Between(25, 30);
            plant->stateTime = 200;
            break;
        case PlantKind::CherryBomb: case PlantKind::Jalapeno:
            if (!Plant_StandsStill(plant)) break;
            plant->effectTime = 100;
            Reanim_SetPart(body, "anim_explode");
            body->loop = kHold;
            App_PlaySoundGroup(plant->app, 57);
            break;
        case PlantKind::PotatoMine:
            body->rate = 12;
            if (Plant_StandsStill(plant)) {
                Reanim_SetTrackGroup(body, "anim_glow", -1);
                plant->stateTime = 1500;
            } else {
                Reanim_SetPart(body, "anim_armed");
                plant->state = PlantState::MineReady;
            }
            break;
        case PlantKind::GraveBuster:
            if (!Plant_StandsStill(plant)) break;
            Reanim_SetPart(body, "anim_land");
            body->loop = kHold;
            plant->state = PlantState::BusterArrives;
            App_PlaySoundGroup(plant->app, 54);
            break;
        case PlantKind::SunShroom:  // small at first
            body->childOrder = 6;
            if (Plant_StandsStill(plant)) shiftALittle(5);
            else Reanim_SetPart(body, plant->asleep ? "anim_bigsleep" : "anim_bigidle");
            plant->state = PlantState::SunSmall;
            plant->stateTime = 12000;
            break;
        case PlantKind::PuffShroom: case PlantKind::SeaShroom: if (Plant_StandsStill(plant)) shiftALittle(3); break;
        case PlantKind::Pumpkin:
            plant->health = 4000;
            plant->place.width = 120;
            Reanim_SetTrackGroup(body, "Pumpkin_back", 1);
            break;
        case PlantKind::Chomper: case PlantKind::ScaredyShroom: plant->state = PlantState::Ready; break;
        case PlantKind::Plantern:
            plant->stateTime = 50;
            if (!plant->onBoard || plant->app->mode != Mode::Garden) Plant_AddParticle(plant, plant->place.x + 40, plant->place.y + 40, 500001, 46);
            if (Plant_StandsStill(plant)) PlaySample(plant->app, g_soundLantern);
            break;
        case PlantKind::Marigold: body->rate = Random_Between(15, 20); break;
        case PlantKind::Cactus: plant->state = PlantState::CactusLow; break;
        case PlantKind::CoffeeBean: plant->effectTime = 100; break;
        case PlantKind::CobCannon:
            if (!Plant_StandsStill(plant)) break;
            plant->state = PlantState::CannonEmpty;
            plant->stateTime = 500;
            Reanim_SetPart(body, "anim_unarmed_idle");
            break;
        case PlantKind::KernelPult: Reanim_SetGroupByPrefix(body, "Cornpult_butter", -1); break;
        case PlantKind::Spikerock: plant->health = 450; break;
        case PlantKind::FlowerPot: if (Plant_StandsStill(plant)) { plant->state = PlantState::PotLands; plant->stateTime = 100; } break;
        case PlantKind::LilyPad: if (Plant_StandsStill(plant)) { plant->state = PlantState::LeafLands; plant->stateTime = 100; } break;
        default: break;
    }
}
}  // namespace

void Plant_Initialise(Plant* plant, int column, int row, PlantKind type, PlantKind copied) {
    plant->column = column;
    plant->row = row;
    if (Board* board = plant->board) {
        plant->place.x = Board_ColumnToPixelX(board, column, row);
        plant->place.y = Board_ColumnToPixelY(board, column, row);
    }
    plant->frameTime = plant->frame = plant->shotTime = 0;
    plant->framesForward = true;
    plant->frameLength = RandomBelow(7) + 12;
    plant->frameCount = 5;
    plant->shakeX = plant->shakeY = 0;
    plant->targetX = plant->targetY = -1;
    plant->startRow = row;
    plant->state = PlantState::Plain;
    plant->effectTime = plant->stateTime = 0;
    plant->gone = plant->flat = plant->asleep = false;
    plant->type = type;
    plant->copied = copied;
    plant->health = 300;
    plant->removeTime = 200;
    plant->particles = 0;
    for (std::uint32_t& id : plant->animations) id = 0;
    plant->blinkAnimation = plant->lightAnimation = plant->sleepAnimation = 0;
    plant->blinkTime = plant->bittenTime = plant->glow = plant->flash = 0;
    plant->place.width = plant->place.height = 80;
    for (HeldMetal& held : plant->metal) held = {};
    plant->wakeTime = plant->carried = 0;
    plant->pot = -1;
    const PlantRow& row_ = g_plantRows[static_cast<int>(type)];
    plant->interval = row_.interval;
    plant->shoots = row_.shoots;
    plant->drawOrder = Plant_DrawOrder(plant);

    Animation* body = row_.animation == -1 ? nullptr : AddBody(plant, row_.animation);
    const bool sleepsByDay = IsOneOf(type, PlantKind::PuffShroom, PlantKind::SeaShroom, PlantKind::SunShroom, PlantKind::FumeShroom, PlantKind::HypnoShroom, PlantKind::DoomShroom,
                                     PlantKind::IceShroom, PlantKind::MagnetShroom, PlantKind::ScaredyShroom, PlantKind::GloomShroom);
    if (sleepsByDay && plant->board && !IsOneOf(plant->board->scene, Scene::Night, Scene::Fog, Scene::RoofNight, Scene::MushroomGarden, Scene::Aquarium)) Plant_SetAsleep(plant, true);
    if (plant->interval <= 0) plant->actionTime = 0;
    else if (IsOneOf(type, PlantKind::Sunflower, PlantKind::TwinSunflower, PlantKind::SunShroom)) plant->actionTime = RandomBelow(plant->interval / 2 - 299) + 300;
    else plant->actionTime = RandomBelow(plant->interval + 1);

    StartKind(plant, type, body, row_.animation);

    if (plant->app->mode == Mode::BigPlants && IsOneOf(type, PlantKind::WallNut, PlantKind::Sunflower, PlantKind::Marigold)) plant->health *= 2;
    plant->fullHealth = plant->health;
    if (type == PlantKind::FlowerPot || !plant->onBoard) return;
    if (const Plant* pot = Board_PotAt(plant->board, column, row)) plant->app->effects->animations->block[pot->animations[0] & 0xFFFF].rate = 0;  // it does not nod under a plant
}
REPLACE_VOID(0x463E60, 16, Plant_Initialise, s0, s1, eax, s2, s3)
}  // namespace pvzre
