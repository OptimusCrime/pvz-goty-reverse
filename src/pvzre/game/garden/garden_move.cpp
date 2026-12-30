// Pots on the lawn of the garden: a plant with its pot from the player's list, moving one, leaving (re/garden.md, re/garden_life.md).
#include "game/garden/garden_shared.h"

namespace pvzre {
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
void ZenGarden_AddGlow(Garden* garden, Plant* plant);
int ZenGarden_PlantIsHappy(Garden* garden, Plant* plant);
void ZenGarden_RemoveGlow(Garden* garden, Plant* plant);
void ZenGarden_UpdateLook(Garden* garden, Plant* plant);
PottedPlant* ZenGarden_InWheelbarrow(Garden* garden);

namespace {
constexpr PlantKind kSprout{51};
constexpr int kAmongMushrooms = 1;
constexpr int kOrderOfPot = 302000, kOrderOfPlant = 302001;
}  // namespace

// How far down a plant stands in its pot, from its size: small ones are drawn higher, as their picture grows from its upper left.
float ZenGarden_PlantOffset(PlantKind type, float size) {
    using K = PlantKind;
    float low = 0, fixed = 0;  // so many pixels up at size 0; and always down
    switch (type) {
        case K::FlowerPot: break;
        case K::GraveBuster: low = 15, fixed = 50; break;
        case K::PuffShroom: case K::Starfruit: low = 24, fixed = 10; break;
        case K::SunShroom: low = 17, fixed = 10; break;
        case K::ScaredyShroom: low = 5, fixed = 5; break;
        case K::TangleKelp: low = 20, fixed = -18; break;
        case K::SeaShroom: low = 15, fixed = -20; break;
        case K::LilyPad: low = 30, fixed = -10; break;
        case K::HypnoShroom: case K::MagnetShroom: case K::Peashooter: case K::Repeater: case K::SnowPea: case K::Threepeater: case K::Sunflower:
        case K::Marigold: case K::Blover: case PlantKind{52}: low = 10; break;
        case K::CabbagePult: case K::MelonPult: low = 10, fixed = 3; break;
        case K::PotatoMine: low = 5; break;
        case K::Torchwood: low = 3; break;
        case K::Spikeweed: low = 10, fixed = -13; break;
        case K::Pumpkin: low = 20; break;
        case K::Plantern: low = -1; break;
        default: break;
    }
    return static_cast<float>(static_cast<double>(low) * size - low + fixed);
}
REPLACE_VOID(0x52E3B0, 4, ZenGarden_PlantOffset, eax, s0)

// The plant of a saved pot; in the greenhouse and the mushroom garden with the pot under it.
Plant* ZenGarden_CreatePlant(Garden* garden, int number) {
    const PottedPlant& pot = garden->app->player->pots[number];
    const PlantKind type = pot.age == 0 ? kSprout : pot.type;
    if ((garden->shown != kAmongMushrooms || GrowsInWater(type)) && garden->shown != kInAquarium) {
        const int column = pot.column, row = pot.row;
        Plant* under = PlantPool_Allocate(&garden->board->plants);
        under->onBoard = true;
        Plant_Initialise(under, column, row, PlantKind::FlowerPot, PlantKind::None);
        under->stateTime = 0;
        under->drawOrder = under->place.y + kOrderOfPot;
        Reanim_SetPart(&AnimationOf(garden->app, under->animations[0]), GrowsInWater(type) ? names::partPotWithWater : names::partPotPlain);
    }
    const int column = pot.column, row = pot.row;
    Plant* plant = PlantPool_Allocate(&garden->board->plants);
    plant->onBoard = true;
    Plant_Initialise(plant, column, row, type, PlantKind::None);
    plant->pot = number;
    plant->drawOrder = plant->place.y + kOrderOfPlant;
    plant->stateTime = 0;
    if (Animation* body = FindAnimation(*garden->app, plant->animations[0])) {
        if (type == kSprout) {
            if (pot.type != PlantKind::Marigold) Reanim_SetPart(body, names::partSproutOfOther);
        } else if (IsOneOf(type, PlantKind::TangleKelp, PlantKind::SeaShroom) && garden->shown == kInAquarium) {
            Reanim_SetPart(body, names::partInAquarium);
        } else if (pot.colours != 0) {
            PlantImage_Create(body, pot.colours);
        }
        Plant_UpdateAnimation(plant);
        Reanim_Update(body);
    }
    constexpr int kFreshMinutes = 5, kTiredMinutes = 30, kStraight = 1, kLeast = 1800;
    const int longest = Curve_WholeNumber(kFreshMinutes, kTiredMinutes, ZenGarden_PlantIsHappy(garden, plant), 3000, 15000, kStraight);
    plant->actionTime = RandomBelow(longest - (kLeast - 1)) + kLeast;
    ZenGarden_UpdateLook(garden, plant);
    return plant;
}
REPLACE(0x52BBB0, 8, ZenGarden_CreatePlant, s0, s1)

void ZenGarden_MovePlant(Garden* garden, Plant* plant, int column, int row) {
    constexpr int kGlows = 0x2D;
    if (garden->app->mode != Mode::Garden) return;
    const int x = Board_ColumnToPixelX(garden->board, column, row), y = Board_ColumnToPixelY(garden->board, column, row);
    const bool slept = plant->asleep;
    Plant_SetAsleep(plant, false);
    Plant* under = PotUnder(garden->board, plant->column, plant->row);
    if (under) {
        under->place.x = x;
        under->place.y = y;
        under->column = column;
        under->row = row;
        under->drawOrder = y + kOrderOfPot;
    }
    const float right = static_cast<float>(x - plant->place.x), down = static_cast<float>(y - plant->place.y);
    plant->place.x = x;
    plant->place.y = y;
    plant->column = column;
    plant->row = row;
    plant->drawOrder = y + kOrderOfPlant;
    Plant_SetAsleep(plant, slept);
    Particles* own = garden->app->effects->particles->systems.Find(plant->particles);
    if (own && own->emitterCount != 0) {
        const Emitter& first = own->pools->emitters.block[own->firstEmitter->id & 0xFFFF];
        ParticleSystem_SetPosition(own, static_cast<float>(static_cast<double>(first.x) + right), static_cast<float>(static_cast<double>(first.y) + down));
    }
    PottedPlant& pot = PotOf(garden, plant);
    pot.column = column;
    pot.row = row;
    if (static_cast<int>(plant->state) == kGlows) {
        ZenGarden_RemoveGlow(garden, plant);
        ZenGarden_AddGlow(garden, plant);
    }
    Board_PlantingEffects(garden->board, column, row, under ? under : plant);
}
REPLACE_VOID(0x52E170, 16, ZenGarden_MovePlant, s0, s1, s2, s3)

// The pot in the wheelbarrow is put down, if it may stand there.
void ZenGarden_PlacePottedPlant(Garden* garden, int x, int y) {
    PottedPlant* pot = ZenGarden_InWheelbarrow(garden);
    if (garden->app->garden->shown == kInAquarium && !GrowsInWater(pot->type)) {
        constexpr int kUntilClicked = 9;
        NamedText text(names::gardenOnlyInWater);
        Message_Show(garden->board->message, &text, kUntilClicked);
        garden->board->advice = -1;
        return;
    }
    const int column = Board_PixelToColumn(garden->board, x, y), row = Board_PixelToRow(garden->board, x, y);
    if (column == -1 || row == -1 || Board_CanPlantAt(garden->board, column, row, pot->type) != 0) return;
    pot->garden = garden->shown;
    pot->row = row;
    pot->column = column;
    Plant* plant = ZenGarden_CreatePlant(garden, static_cast<int>(pot - garden->app->player->pots));
    Board_PlantingEffects(garden->board, pot->column, pot->row, plant);
}
REPLACE_VOID(0x52FB40, 12, ZenGarden_PlacePottedPlant, s0, s1, s2)
}  // namespace pvzre
