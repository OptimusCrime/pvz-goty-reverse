// How a plant looks: place, size and colour of its animation, blinking, worn pictures, the heads that shoot (re/plant_life.md, re/drawing.md).
#include <cmath>

#include "game/plants/plant_parts.h"

namespace pvzre {
Plant* Board_PotAt(Board* board, int column, int row);
bool Board_HasPool(Board* board);
bool Board_HasRoof(Board* board);
bool Board_IsWater(Board* board, int column, int row);
float Random_Between(float from, float to);
float Plant_PotHeight(PlantKind type, float size);
bool Plant_IsAbsent(Plant* plant);
bool Plant_IsUpgradeSquare(Plant* plant, PlantKind type);
Zombie* Plant_FindTarget(Plant* plant, int row, int way);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_PlayIdle(Plant* plant, float rate);
void Plant_AddParticle(Plant* plant, int x, int y, int order, int kind);
void Plant_Fire(Plant* plant, Zombie* target, int row, int way);

namespace {
// From one value to another while the time goes from 0 to 1.
float Between(float from, float to, float time) {
    if (time <= 0) return from;
    if (!(time < 1)) return to;
    return static_cast<float>((static_cast<double>(to) - from) * time + from);
}
void SetColour(int (&to)[4], Colour colour) { to[0] = colour.red; to[1] = colour.green; to[2] = colour.blue; to[3] = colour.alpha; }
}  // namespace

// Up or down from its square: rocking on the water, higher on a pot, and what its kind needs.
float Plant_DrawOffset(Plant* maybePlant, PlantKind type, Board* maybeBoard, int column, int row) {
    const Plant* plant = maybePlant;
    Board* board = maybeBoard;
    float up = 0;
    if (type != PlantKind::CoffeeBean) {
        bool rocks;
        int time = 0;
        if (!board) {
            rocks = IsOneOf(type, PlantKind::LilyPad, PlantKind::TangleKelp, PlantKind::SeaShroom, PlantKind::Cattail);
            if (rocks) time = g_app->counter;
        } else {
            rocks = (column >= 0 && row >= 0 && board->squares[column][row] == SquareKind::Water) || (plant && board->scene == Scene::Aquarium && column < 5);
            if (rocks) time = board->counter;
        }
        if (rocks) {
            const float place = static_cast<float>(row * 3.1415927410125732 + column * 0.7853981852531433);
            const float turn = static_cast<float>(static_cast<float>(time * 6.2831854820251465 / 200.0) + static_cast<double>(place));
            const float wave = static_cast<float>(std::sin(static_cast<double>(turn)));
            up = wave + wave;
        }
    }
    if (board && (!plant || !plant->flat)) {
        const Plant* pot = Board_PotAt(board, column, row);
        if (pot && !pot->flat && type != PlantKind::FlowerPot) up = static_cast<float>(static_cast<double>(Plant_PotHeight(type, 1)) + up);
    }
    const auto plus = [&up](double more) { return static_cast<float>(up + more); };
    switch (type) {
        case PlantKind::FlowerPot: return plus(26);
        case PlantKind::LilyPad: return plus(25);
        case PlantKind::Starfruit: return plus(10);
        case PlantKind::TangleKelp: return plus(24);
        case PlantKind::SeaShroom: return plus(28);
        case PlantKind::CoffeeBean: return plus(-20);
        case PlantKind::Pumpkin: return plus(15);
        case PlantKind::PuffShroom: return plus(5);
        case PlantKind::ScaredyShroom: return plus(-14);
        case PlantKind::GraveBuster: return plus(-40);
        case PlantKind::Spikeweed: case PlantKind::Spikerock: break;
        default: return up;
    }
    const int lastRow = board && Board_HasPool(board) ? 5 : 4;
    if (type == PlantKind::Spikerock) up = plus(6);
    if (board) {
        if (Board_PotAt(board, column, row) && g_app->mode != Mode::Garden) return plus(5);
        if (Board_HasRoof(board)) return plus(15);
        if (Board_IsWater(board, column, row)) return plus(0);
    }
    if (row != lastRow) return plus(15);
    if (column < 7) return plus(12);
    return plus(Board_HasPool(board) ? 1 : 15);
}
REPLACE_VOID(0x46B470, 0, Plant_DrawOffset, eax, esi, edi, s0, s1)

// Its own colour, the light added when it glows, and white over it when it is hit; the one the player is about to plant on or to move shows it.
void Plant_UpdateColour(Plant* plant) {
    if (!plant->onBoard) return;
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    if (!body) return;
    Board* board = plant->board;
    const PlantKind held = Board_PointerSeed(board);
    const Hand* hand = board->hand;
    const Plant* moved = hand->holds == Holds::GardenPlant ? board->plants.Find(hand->gardenPlant) : nullptr;
    const auto fits = [&](int column) { return Board_CanPlantAt(board, column, plant->row, held) == 0; };
    Colour colour{255, 255, 255, 255};
    if (moved && moved->column == plant->column && moved->row == plant->row) {
        colour = {128, 128, 128, 255};
    } else if ((Plant_IsUpgradeSquare(plant, held) && fits(plant->column)) || (held == PlantKind::CobCannon && plant->type == PlantKind::KernelPult && fits(plant->column - 1))) {
        int room[4];
        const int* grey = &Colour_Flash(reinterpret_cast<Colour*>(room), 90, board->counter)->red;
        colour = {grey[0], grey[1], grey[2], grey[3]};
    } else if (plant->type == PlantKind::ExplodingNut) {
        colour = {255, 64, 64, 255};
    }
    SetColour(body->tint, colour);

    const bool imitated = plant->copied == PlantKind::Imitater;
    const auto flashing = [plant] { return Colour{255, 255, 255, Curve_WholeNumber(50, 0, plant->flash % 50, 0, 128, 9)}; };
    body->hasAdded = true;
    if (plant->highlighted) {
        SetColour(body->added, {255, 255, 255, imitated ? 92 : 196});
    } else if (plant->flash > 0) {
        SetColour(body->added, flashing());
    } else if (plant->glow > 0) {
        const int most = imitated ? 128 : 255, light = plant->glow * 3 <= 0 ? 0 : plant->glow * 3 < most ? plant->glow * 3 : most;
        SetColour(body->added, {light, light, light, 255});
    } else {
        body->hasAdded = false;
    }
    body->hasOverlay = plant->flash > 0;
    if (body->hasOverlay) SetColour(body->overlay, flashing());
    Reanim_ColourAttached(body);
}
REPLACE_VOID(0x4699B0, 4, Plant_UpdateColour, s0)

void Plant_UpdateAnimation(Plant* plant) {
    App* app = plant->app;
    Animation* body = FindAnimation(app, plant->animations[0]);
    if (!body) return;
    Plant_UpdateColour(plant);
    float x = plant->shakeX, y = static_cast<float>(static_cast<double>(Plant_DrawOffset(plant, plant->type, plant->board, plant->column, plant->row)) + plant->shakeY);
    float width = 1, height = 1;
    const auto size = [&](float by, double dx, double dy) {
        width = height = by;
        x = static_cast<float>(x + dx);
        y = static_cast<float>(y + dy);
    };
    if (app->mode == Mode::BigPlants && IsOneOf(plant->type, PlantKind::WallNut, PlantKind::Sunflower, PlantKind::Marigold)) size(1.5f, -20, -40);
    if (plant->type == PlantKind::GiantNut) size(2, -76, -64);
    else if (plant->type == PlantKind::CoffeeBean) size(0.8f, 12, 10);
    else if (plant->type == PlantKind::PotatoMine) size(0.8f, 12, 12);
    if (plant->state == PlantState::BusterEats) y = static_cast<float>(static_cast<double>(Between(0, 30, static_cast<float>((plant->stateTime - 400) / -400.0))) + y);  // eats its way down
    if (plant->wakeTime > 0) {  // stretches while it wakes up
        const float time = static_cast<float>((plant->wakeTime - 70) / -70.0);
        float stretch = 1;
        if (time > 0 && time < 1) {
            const float turn = static_cast<float>(Curve_SCurve(time) * 6.2831854820251465);
            stretch = static_cast<float>(static_cast<float>(std::sin(static_cast<double>(turn))) * -0.19999998807907104 + 1.0);
        }
        height = static_cast<float>(static_cast<double>(stretch) * height);
        y = static_cast<float>(80.0 - stretch * 80.0 + y);
    }
    Reanim_Update(body);
    const auto turnRound = [&] { x = static_cast<float>(width * 80.0 + x); width = -width; };
    if (plant->type == PlantKind::LeftRepeater) turnRound();
    if (plant->pot != -1) {  // in the garden it grows with its age
        const PottedPlant& pot = app->player->pots[plant->pot];
        if (pot.facing == 1) turnRound();
        const float time = static_cast<float>((plant->stateTime - 100) / -100.0);
        const float right = pot.age == 1 ? 20.0f : pot.age == 2 ? Between(20, 10, time) : Between(10, 0, time);
        const float down = pot.age == 1 ? 40.0f : pot.age == 2 ? Between(40, 20, time) : Between(20, 0, time);
        const float part = pot.age == 1 ? 0.5f : pot.age == 2 ? Between(0.5f, 0.75f, time) : Between(0.75f, 1, time);
        x = static_cast<float>(static_cast<double>(right) * width + x);
        y = static_cast<float>(static_cast<double>(down) * height + y);
        width = static_cast<float>(static_cast<double>(part) * width);
        height = static_cast<float>(static_cast<double>(part) * height);
        const int more = pot.facing == 1 && pot.type == PlantKind::PotatoMine ? -6 : 0;
        x = static_cast<float>(static_cast<double>(more) + x);
        y = static_cast<float>(static_cast<double>(ZenGarden_PlantOffset(plant->type, height)) + y);
    }
    body->moveX = x;
    body->moveY = y;
    body->scaleX = width;
    body->scaleY = height;
}
REPLACE_VOID(0x469D40, 0, Plant_UpdateAnimation, ebx)

// Starts a blink: a small animation of its own on the head. Nuts blink more than once, plants with several heads with one of them.
Animation* Plant_UpdateBlink(Plant* plant, Animation* body) {
    Animation* head = body;
    const char *blink = "anim_blink", *face = nullptr;
    const auto on = [body](const char* track) { return Attachment_FirstReanim(&TrackOf(*body, track).attached); };
    switch (plant->type) {
        case PlantKind::WallNut: case PlantKind::TallNut: case PlantKind::ExplodingNut: case PlantKind::GiantNut: {
            const int which = RandomBelow(10);
            if (which < 1 && Reanim_HasTrack(body, "anim_blink_twitch")) blink = "anim_blink_twitch";
            else blink = which < 7 ? "anim_blink_twice" : "anim_blink_thrice";
            break;
        }
        case PlantKind::Threepeater: {
            const int which = RandomBelow(3);
            if (which == 0) { blink = "anim_blink1"; face = "anim_face1"; head = on("anim_head1"); }
            else if (which == 1) { blink = "anim_blink2"; face = "anim_face2"; head = on("anim_head2"); }
            else { blink = "anim_blink3"; face = "anim_face3"; head = on("anim_head3"); }
            break;
        }
        case PlantKind::SplitPea:
            if (RandomBelow(2) == 0) { face = "anim_face"; head = FindAnimation(plant->app, plant->animations[1]); }
            else { blink = "anim_SplitPea_Blink"; face = "SplitPea_head"; head = FindAnimation(plant->app, plant->animations[2]); }
            break;
        case PlantKind::TwinSunflower:
            if (RandomBelow(2) == 0) face = "anim_face";
            else { blink = "anim_blink2"; face = "anim_face2"; }
            break;
        case PlantKind::Peashooter: case PlantKind::SnowPea: case PlantKind::Repeater: case PlantKind::LeftRepeater: case PlantKind::GatlingPea:
            if (Reanim_HasTrack(body, "anim_stem")) head = on("anim_stem");
            else if (Reanim_HasTrack(body, "anim_idle")) head = on("anim_idle");
            break;
        default: break;
    }
    if (!head || !Reanim_HasTrack(body, blink)) return nullptr;
    Animation* eyes = Reanim_AddToPool(g_newRecordsApp->effects->animations, g_plantRows[static_cast<int>(plant->type)].animation, 0, 0, 0);
    Reanim_SetPart(eyes, blink);
    eyes->rate = 15;
    eyes->loop = 5;
    for (int i = 0; i < 4; ++i) eyes->tint[i] = body->tint[i];
    const char* const places[] = {face, "anim_face", "anim_idle"};
    for (const char* track : places) {
        if (!track || !Reanim_HasTrack(head, track)) continue;
        Reanim_AttachTo(eyes, head, track);
        break;
    }
    eyes->colour = body->colour;
    return eyes;
}
REPLACE(0x46A350, 0, Plant_UpdateBlink, eax, edi)

// For the two nuts, in spite of the name: their worn pictures, crumbs when one changes, and standing still while they are eaten.
void Plant_ShowBlinkOrSleep(Plant* plant) {
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    const bool tall = plant->type == PlantKind::TallNut;
    if (!body || (!tall && plant->type != PlantKind::WallNut)) return;
    AnimationTrack& face = TrackOf(*body, tall ? "anim_idle" : "anim_face");
    void* little = tall ? g_pictureTallNutWorn1 : g_pictureWallNutWorn1;
    void* much = tall ? g_pictureTallNutWorn2 : g_pictureWallNutWorn2;
    const int stage = plant->health < plant->fullHealth / 3 ? 2 : plant->health < 2 * plant->fullHealth / 3 ? 1 : 0;
    void* worn = stage == 2 ? much : stage == 1 ? little : nullptr;
    const bool crumbs = stage != 0 && face.picture != worn;
    face.picture = worn;
    if (crumbs) App_AddParticles(plant->app, Whole(plant->place.x + 40), Whole(plant->place.y + (tall ? -22 : 10)), plant->drawOrder + 4, 36);

    if (!plant->onBoard || IsOneOf(plant->app->mode, Mode::Garden, Mode::Tree) || App_IsZombiePuzzle(plant->app)) return;
    if (plant->bittenTime > 0) body->rate = 0.1f;
    else if (body->rate < 1 && plant->carried != 2) body->rate = Random_Between(10, 15);
}
REPLACE_VOID(0x46A8B0, 0, Plant_ShowBlinkOrSleep, edi)

// Counts down to the shot, lets it go, and when the animation has ended puts body and heads back into step.
void Plant_AnimateShootingHead(Plant* plant) {
    if (Plant_IsAbsent(plant) || plant->shotTime == 0) return;
    const int time = --plant->shotTime, row = plant->row;
    const PlantKind type = plant->type;
    App* app = plant->app;
    const Rect& place = plant->place;
    if (type == PlantKind::FumeShroom && time == 15) Plant_AddParticle(plant, place.x + 85, place.y + 31, 10000 * row + 307000, 2);
    if (type == PlantKind::GloomShroom) {
        if (IsOneOf(time, 136, 108, 80, 52)) Plant_AddParticle(plant, place.x + 40, place.y + 40, 10000 * row + 307000, 60);
        if (IsOneOf(time, 126, 98, 70, 42)) Plant_Fire(plant, nullptr, row, 0);
    } else if (type == PlantKind::GatlingPea) {
        if (IsOneOf(time, 18, 35, 51, 68)) Plant_Fire(plant, nullptr, row, 0);
    } else if (type == PlantKind::Cattail) {
        if (time == 19) if (Zombie* target = Plant_FindTarget(plant, row, 0)) Plant_Fire(plant, target, row, 0);
    } else if (time == 1) {
        const auto shoots = [&](int head) { return FindAnimation(app, plant->animations[head])->loop == kHold; };
        if (type == PlantKind::Threepeater) {
            const bool below = shoots(1);
            if (below) Plant_Fire(plant, nullptr, row + 1, 0);
            if (shoots(2)) Plant_Fire(plant, nullptr, plant->row, 0);
            if (shoots(3)) Plant_Fire(plant, nullptr, row - 1, 0);
        } else if (type == PlantKind::SplitPea) {
            if (shoots(1)) Plant_Fire(plant, nullptr, plant->row, 0);
            if (shoots(2)) Plant_Fire(plant, nullptr, plant->row, 1);
        } else if (plant->state == PlantState::CactusLow) {
            Plant_Fire(plant, nullptr, row, 1);
        } else if (IsOneOf(type, PlantKind::CabbagePult, PlantKind::KernelPult, PlantKind::MelonPult, PlantKind::WinterMelon)) {
            const int way = plant->state == PlantState::ButterNext ? 1 : 0;
            if (way) {  // the butter is on its way
                Animation& body = BodyOf(plant);
                Reanim_SetGroupByPrefix(&body, "Cornpult_butter", -1);
                Reanim_SetGroupByPrefix(&body, "Cornpult_kernal", 0);
                plant->state = PlantState::Plain;
            }
            Plant_Fire(plant, Plant_FindTarget(plant, row, way), row, way);
        } else {
            Plant_Fire(plant, nullptr, row, 0);
        }
        return;
    }
    if (plant->shotTime != 0) return;

    Animation* body = FindAnimation(app, plant->animations[0]);
    Animation* head = FindAnimation(app, plant->animations[1]);
    const auto backInStep = [body](Animation& part, const char* idle) {
        Reanim_PlayTrack(&part, 20);
        part.loop = kLoop;
        Reanim_SetPart(&part, idle);
        part.rate = body->rate;
        part.at = body->at;
    };
    if (type == PlantKind::Threepeater) {
        Animation *middle = FindAnimation(app, plant->animations[2]), *last = FindAnimation(app, plant->animations[3]);
        if (middle->loops <= 0) { plant->shotTime = 1; return; }
        if (head->loop == kHold) backInStep(*head, "anim_head_idle1");
        backInStep(*middle, "anim_head_idle2");
        if (last->loop == kHold) backInStep(*last, "anim_head_idle3");
    } else if (type == PlantKind::SplitPea) {
        Animation& back = HeadOf(plant, 2);
        if (head->loops > 0) backInStep(*head, "anim_head_idle");
        if (back.loops > 0) backInStep(back, "anim_splitpea_idle");
    } else if (plant->state == PlantState::CactusHigh) {
        if (body->loops <= 0) { plant->shotTime = 1; return; }
        Plant_PlayTrack(plant, "anim_idlehigh", kLoop, 0, 20);
        body->rate = body->data->rate;
        if (App_IsZombiePuzzle(app)) body->rate = 0;
    } else if (head) {
        if (head->loops <= 0) { plant->shotTime = 1; return; }
        backInStep(*head, "anim_head_idle");
    } else if (type == PlantKind::CobCannon) {
        if (body->loops <= 0) { plant->shotTime = 1; return; }
        plant->state = PlantState::CannonEmpty;
        plant->stateTime = 3000;
        Reanim_PlayAndStart(body, "anim_unarmed_idle", kLoop, 20, body->data->rate);
    } else if (body && body->loops > 0) {
        Plant_PlayIdle(plant, body->data->rate);
    } else {
        plant->shotTime = 1;
    }
}
REPLACE_VOID(0x46AC50, 0, Plant_AnimateShootingHead, eax)

// Loads the animations a kind will need, before it is planted.
void Plant_PreloadReanim(PlantKind type) {
    const auto load = [](int kind) { Reanim_EnsureLoaded(kind, 1); };
    if (const int own = g_plantRows[static_cast<int>(type)].animation; own != -1) load(own);
    if (type == PlantKind::CherryBomb) load(36);
    else if (type == PlantKind::Jalapeno) load(34);
    else if (type == PlantKind::Torchwood) { load(90); load(34); }
    else if (IsOneOf(type, PlantKind::PuffShroom, PlantKind::SeaShroom, PlantKind::SunShroom, PlantKind::FumeShroom, PlantKind::HypnoShroom, PlantKind::DoomShroom, PlantKind::IceShroom, PlantKind::MagnetShroom, PlantKind::ScaredyShroom, PlantKind::GloomShroom)) load(68);
}
REPLACE_VOID(0x46E750, 0, Plant_PreloadReanim, esi)
}  // namespace pvzre
