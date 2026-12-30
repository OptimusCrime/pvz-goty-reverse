// Plants: new records, cost, boxes, order of drawing, what they can hit (re/plants.md, re/plant_life.md).
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
Plant* Plant_ConstructEmpty(Plant* plant) {
    plant->place = {};
    plant->visible = true;
    plant->row = -1;
    plant->drawOrder = 400000;
    plant->app = g_newRecordsApp;
    plant->board = plant->app->board;
    plant->boxes[0] = plant->boxes[1] = {};
    return plant;
}
REPLACE(0x4028E0, 0, Plant_ConstructEmpty, eax)

// Things with a price that are no plants: 53 to 55 of the puzzle with three in a row, from 56 on the zombies of the zombie puzzles.
int Plant_Cost(PlantKind type, PlantKind copied) {
    const int kind = static_cast<int>(type);
    if (IsOneOf(g_app->mode, Mode::Beghouled, Mode::BeghouledTwist)) {
        switch (kind) { case 7: return 1000; case 10: return 500; case 23: return 250; case 54: return 100; case 55: return 200; }
    }
    constexpr int kFirstZombie = 56;
    static constexpr int kZombiePrices[] = {0, 0, 100, 1000, 50, 75, 75, 125, 150, 125, 125, 175, 150, 100, 175, 200, 350, 300, 50};
    if (kind >= kFirstZombie && kind < kFirstZombie + 19) return kZombiePrices[kind - kFirstZombie];
    if (type == PlantKind::Imitater && copied != PlantKind::None) return g_plantRows[static_cast<int>(copied)].cost;
    return g_plantRows[kind].cost;
}
REPLACE(0x46DFA0, 0, Plant_Cost, eax, edx)

// Later rows lie over earlier ones, within a row the left over the right; carriers under what they carry, covers over it.
int Plant_DrawOrder(Plant* plant) {
    PlantKind type = plant->type;
    if (type == PlantKind::Imitater && plant->copied != PlantKind::None) type = plant->copied;
    const App& app = *plant->app;
    int base = 302000, layer = 1;
    if (app.board && (IsOneOf(app.mode, Mode::NutBowling, Mode::NutBowling2) || (app.mode == Mode::Adventure && app.player->level == 5))) base = 305000;
    else if (type == PlantKind::Pumpkin) layer = 2;
    else if (type == PlantKind::CoffeeBean) layer = 3;
    else if (type == PlantKind::FlowerPot || (type == PlantKind::LilyPad && app.mode != Mode::Garden)) layer = 0;
    return base + 5 * (2000 * plant->row + layer + 160) - plant->place.x;
}
REPLACE(0x464AD0, 0, Plant_DrawOrder, esi)

// What it can hit, as bits: 1 on the ground, 2 in the air, 4 under water, 8 lying or in a vehicle's way, 16 only the turned, 32 dying, 64 under the ground.
int Plant_TargetFlags(Plant* plant, int way) {
    switch (plant->type) {
        case PlantKind::Cactus: return way == 1 ? 1 : 2;
        case PlantKind::CherryBomb: case PlantKind::Jalapeno: case PlantKind::CobCannon: case PlantKind::DoomShroom: return 0x7F;
        case PlantKind::Squash: case PlantKind::CabbagePult: case PlantKind::KernelPult: case PlantKind::MelonPult: case PlantKind::WinterMelon: return 0x0D;
        case PlantKind::PotatoMine: return 0x4D;
        case PlantKind::PuffShroom: case PlantKind::SeaShroom: case PlantKind::FumeShroom: case PlantKind::GloomShroom: case PlantKind::Chomper: return 9;
        case PlantKind::Cattail: return 0x0B;
        case PlantKind::TangleKelp: return 5;
        case PlantKind::GiantNut: return 0x11;
        default: return 1;
    }
}
REPLACE(0x464E20, 4, Plant_TargetFlags, eax, s0)

bool Plant_OnRaisedGround(Plant* plant) { return plant->board && plant->board->squares[plant->column][plant->row] == SquareKind::High; }
REPLACE(0x464EE0, 0, Plant_OnRaisedGround, ecx)

// Where the next piece of metal goes: the gold magnet has five places (null when all are taken), the ordinary one a single one.
HeldMetal* Plant_FreeMagnetPlace(Plant* plant) {
    if (plant->type != PlantKind::GoldMagnet) return &plant->metal[0];
    for (HeldMetal& place : plant->metal) if (!place.kind) return &place;
    return nullptr;
}
REPLACE(0x467970, 0, Plant_FreeMagnetPlace, edx)

// How far to move a plant drawn at this size, so that it keeps standing on its foot.
float Plant_PotHeight(PlantKind type, float size) {
    float shift = static_cast<float>(size * -5.0), foot = 0;
    switch (type) {
        case PlantKind::Chomper: case PlantKind::Plantern: shift = static_cast<float>(shift - 5.0); break;
        case PlantKind::ScaredyShroom: shift = static_cast<float>(shift + 5.0); foot = -8; break;
        case PlantKind::HypnoShroom: case PlantKind::MagnetShroom: case PlantKind::Peashooter: case PlantKind::Repeater: case PlantKind::LeftRepeater:
        case PlantKind::SnowPea: case PlantKind::Threepeater: case PlantKind::Sunflower: case PlantKind::Marigold: case PlantKind::CabbagePult:
        case PlantKind::MelonPult: case PlantKind::TangleKelp: case PlantKind::Blover: case PlantKind::Spikeweed: foot = -8; break;
        case PlantKind::SunShroom: case PlantKind::PuffShroom: case PlantKind::SeaShroom: case PlantKind::PotatoMine: foot = -4; break;
        case PlantKind::LilyPad: foot = -16; break;
        case PlantKind::CoffeeBean: foot = -20; break;
        default: break;
    }
    return static_cast<float>(foot * static_cast<double>(size) - foot + shift);
}
REPLACE_VOID(0x46B320, 0, Plant_PotHeight, eax, s0)

Rect* Plant_HitBox(Rect* box, Plant* plant) {
    const Rect& p = plant->place;
    switch (plant->type) {
        case PlantKind::TallNut: *box = {p.x + 10, p.y, p.width, p.height}; break;
        case PlantKind::Pumpkin: *box = {p.x, p.y, p.width - 20, p.height}; break;
        case PlantKind::CobCannon: *box = {p.x, p.y, 140, 80}; break;
        default: *box = {p.x + 10, p.y, p.width - 20, p.height};
    }
    return box;
}
REPLACE(0x46E460, 0, Plant_HitBox, eax, ecx)

// The same tint for the body and all heads.
void Plant_ApplyColourAll(Challenge* owner, Plant* plant, unsigned colour) {
    if (!owner->app->effects) return;
    for (std::uint32_t id : plant->animations) if (Animation* a = owner->app->effects->animations->Find(id)) a->colour = colour;
}
REPLACE_VOID(0x42F2D0, 4, Plant_ApplyColourAll, eax, edi, s0)
}  // namespace pvzre
