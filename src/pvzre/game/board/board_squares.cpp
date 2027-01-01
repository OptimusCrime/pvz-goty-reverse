// What stands on a square, and whether a plant may be put there (re/board_life.md, re/rules.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"
#include "game/kinds.h"

namespace pvzre {
bool Board_ShovelLesson(Intro* intro);
bool Board_IsWater(Board* board, int column, int row);
bool Board_HasRoof(Board* board);
GridItem* Board_GridItemAt(Board* board, ItemKind type, int column, int row);
int Board_PixelToColumn(Board* board, int x, int y);
int Board_ColumnToPixelY(Board* board, int column, int row);
int Board_CountPlants(Board* board, PlantKind type);
bool Plant_FloatsOnWater(PlantKind type);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);

namespace {
enum Reason : int {  // why a plant may not be put somewhere
    kMayPlant = 0, kNotHere = 1, kOnlyOnGraves = 2, kOnlyInWater = 3, kOnlyOnGround = 4, kNeedsPot = 5, kNeedsUpgradable = 8, kGraveInTheWay = 9, kCraterInTheWay = 10,
    kNotOnWater = 11, kNeedsPlainGround = 12, kNeedsSleeper = 13
};
constexpr int kCarried = 1, kRepairKit = 29;

bool IsSquare(int column, int row) { return column >= 0 && column <= 8 && row >= 0 && row <= 5; }
Plant* Find(Board* board, int column, int row, PlantKind type) {
    for (Plant& p : Each<Plant>(board)) if (p.column == column && p.row == row && !IsAbsent(p) && p.type == type) return &p;
    return nullptr;
}
}  // namespace

// The plants of a square, each in its place. On the bowling levels the lawn counts as empty until the shovel's lesson is over.
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row) {
    *found = {};
    if (!IsSquare(column, row) || (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro))) return;
    for (Plant& p : Each<Plant>(board)) {
        const PlantKind type = p.type == PlantKind::Imitater && p.copied != PlantKind::None ? p.copied : p.type;
        const int last = type == PlantKind::CobCannon ? p.column + 1 : p.column;  // the cannon takes two squares
        if (column < p.column || column > last || p.row != row || IsAbsent(p)) continue;
        if (type == PlantKind::CoffeeBean) found->over = &p;
        else if (type == PlantKind::FlowerPot || (type == PlantKind::LilyPad && board->app->mode != Mode::Garden)) found->under = &p;
        else if (type == PlantKind::Pumpkin) found->around = &p;
        else found->plant = &p;
    }
}
REPLACE_VOID(0x410830, 8, Board_PlantsAt, ebx, edx, s0, s1)

Plant* Board_PotAt(Board* board, int column, int row) { return Find(board, column, row, PlantKind::FlowerPot); }
REPLACE(0x4107B0, 4, Board_PotAt, edx, s0, ebx)
Plant* Board_IsPumpkinAt(Board* board, int column, int row) { return Find(board, column, row, PlantKind::Pumpkin); }
REPLACE(0x410730, 4, Board_IsPumpkinAt, edx, s0, ebx)

// The umbrella that covers a square, from up to one square away.
Plant* Board_UmbrellaAt(Board* board, int column, int row) {
    for (Plant& p : Each<Plant>(board)) {
        if (p.type != PlantKind::UmbrellaLeaf || IsAbsent(p)) continue;
        if (column >= p.column - 1 && column <= p.column + 1 && row >= p.row - 1 && row <= p.row + 1) return &p;
    }
    return nullptr;
}
REPLACE(0x420F80, 0, Board_UmbrellaAt, edx, ebx, edi)

// Is this the plant the pointer means? Of those on one square the bean comes first, then the cover, the plant, the pot.
bool Board_TopPlantAt(Board* board, Plant* plant, int x, int y) {
    PlantsOn on;
    Board_PlantsAt(&on, board, plant->column, plant->row);
    const Plant* top = on.over ? on.over : on.around ? on.around : on.plant ? on.plant : on.under;
    if (top != plant) return false;
    const int middleX = plant->place.x + 40, middleY = plant->place.y + 40;
    return middleX >= x - 70 && middleX < x + 90 && middleY >= y - 80 && middleY < y + 80;
}
REPLACE(0x411D70, 4, Board_TopPlantAt, edx, s0, ecx, eax)

// How many of a kind have nothing on them yet.
int Board_CountUpgradeable(Board* board, PlantKind type) {
    int count = 0;
    for (Plant& p : Each<Plant>(board)) {
        if (p.type != type) continue;
        PlantsOn on;
        Board_PlantsAt(&on, board, p.column, p.row);
        count += on.plant == nullptr;
    }
    return count;
}
REPLACE(0x4109B0, 4, Board_CountUpgradeable, edx, s0)

// One of the two squares of a cannon: a kernel-pult without a cover, or with free planting an empty place.
bool Board_CannonHalfFits(Board* board, int column, int row) {
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    if (on.around) return false;
    if (on.plant && on.plant->type == PlantKind::KernelPult) return true;
    return board->app->freePlanting && Board_CanPlantAt(board, column, row, PlantKind::KernelPult) == kMayPlant;
}
REPLACE(0x410A70, 0, Board_CannonHalfFits, edx, edi, esi)

// Both squares must stand on pots, or neither.
bool Board_CannonFitsAt(Board* board, int column, int row) {
    if (!Board_CannonHalfFits(board, column, row) || !Board_CannonHalfFits(board, column + 1, row)) return false;
    return (Board_PotAt(board, column, row) != nullptr) == (Board_PotAt(board, column + 1, row) != nullptr);
}
REPLACE(0x410AD0, 8, Board_CannonFitsAt, ecx, s0, s1)

bool Board_HasCannonPlace(Board* board) {
    for (Plant& p : Each<Plant>(board)) if (p.type == PlantKind::KernelPult && Board_CannonFitsAt(board, p.column, p.row)) return true;
    return false;
}
REPLACE(0x410B40, 0, Board_HasCannonPlace, edi)

// Is there anything on the lawn that this upgrade can go on? True for all other plants.
bool SeedPacket_HasPlantToUpgrade(Board* board, PlantKind type) {
    switch (type) {
    case PlantKind::GatlingPea: return Board_CountPlants(board, PlantKind::Repeater) != 0;
    case PlantKind::WinterMelon: return Board_CountPlants(board, PlantKind::MelonPult) != 0;
    case PlantKind::TwinSunflower: return Board_CountPlants(board, PlantKind::Sunflower) != 0;
    case PlantKind::Spikerock: return Board_CountPlants(board, PlantKind::Spikeweed) != 0;
    case PlantKind::CobCannon: return Board_HasCannonPlace(board);
    case PlantKind::GoldMagnet: return Board_CountPlants(board, PlantKind::MagnetShroom) != 0;
    case PlantKind::GloomShroom: return Board_CountPlants(board, PlantKind::FumeShroom) != 0;
    case PlantKind::Cattail: return Board_CountUpgradeable(board, PlantKind::LilyPad) != 0;
    default: return true;
    }
}
REPLACE(0x421390, 0, SeedPacket_HasPlantToUpgrade, edx, eax)

// Low plants are aimed a little higher, flat ones a little lower. The columns of the lawn do not depend on it, those of the garden do.
int Board_PlantingColumn(Board* board, PlantKind type, int x, int y) {
    if (IsOneOf(type, PlantKind::CoffeeBean, PlantKind::GraveBuster)) y += 15;
    if (IsOneOf(type, PlantKind::Spikeweed, PlantKind::Spikerock)) y -= 15;
    if (board->app->mode == Mode::Garden && board->scene == Scene::Greenhouse) y -= 25;
    return Board_PixelToColumn(board, x, y);
}
REPLACE(0x41FE80, 4, Board_PlantingColumn, ecx, eax, s0, edx)

bool Board_IceAt(Board* board, int column, int row) {
    if (board->iceTime[row] == 0 || board->iceFrom[row] > 750) return false;
    const int first = Board_PixelToColumn(board, board->iceFrom[row] + 12, 0);
    return column >= (first > 0 ? first : 0);
}
REPLACE(0x4114C0, 4, Board_IceAt, esi, s0, eax)

// The top of a row at some x: the roof rises up to its ridge.
float Board_GroundHeight(Board* board, int row, float x) {
    if (!Board_HasRoof(board)) return static_cast<float>(Board_ColumnToPixelY(board, 0, row));
    float below = 0;
    if (x < 440.0_r) below = static_cast<float>((440.0_r - x) * 0.25_r);
    return static_cast<float>(Board_ColumnToPixelY(board, 8, row)) + below;
}
REPLACE_VOID(0x420270, 4, Board_GroundHeight, eax, ecx, s0)

namespace {
// Half eaten nuts and covers can be planted anew by who has bought the kit.
Reason Repair(const App& app, const Plant& old, PlantKind type) {
    if (app.player->bought[wares::kRepairKit] == 0 || old.health >= old.fullHealth * 2 / 3 || old.type != type || old.carried == kCarried) return kNotHere;
    return kMayPlant;
}
Reason OnGardenSquare(const App& app, const PlantsOn& on, PlantKind type) {
    if (on.under || on.plant || on.over || on.around) return kNotHere;
    return app.garden->shown == 3 && !Plant_FloatsOnWater(type) ? kNotOnWater : kMayPlant;
}
bool Upgrades(Plant* old, PlantKind type) { return Plant_IsUpgradeOver(old, type) && old->carried != kCarried; }
}  // namespace

int Board_CanPlantAt(Board* board, int column, int row, PlantKind type) {
    if (!IsSquare(column, row)) return kNotHere;
    if (const int reason = Challenge_MayPlant(board->challenge, column, row, type)) return reason;
    if (type >= static_cast<PlantKind>(60) && type <= static_cast<PlantKind>(74)) return kMayPlant;  // the player's zombies
    App& app = *board->app;
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    if (app.mode == Mode::Garden) return OnGardenSquare(app, on, type);

    const bool grave = Board_GridItemAt(board, ItemKind::Grave, column, row) != nullptr;
    if (type == PlantKind::GraveBuster) return on.plant ? kNotHere : grave ? kMayPlant : kOnlyOnGraves;
    if (type == PlantKind::CoffeeBean) {
        if (on.over) return kNotHere;
        return on.plant && on.plant->asleep && on.plant->wakeTime <= 0 && on.plant->carried != kCarried ? kMayPlant : kNeedsSleeper;
    }
    if (grave) return kGraveInTheWay;
    const bool onLeaf = on.under && on.under->type == PlantKind::LilyPad && on.under->carried != kCarried;
    const bool onPot = on.under && on.under->type == PlantKind::FlowerPot && on.under->carried != kCarried;
    if (Board_GridItemAt(board, ItemKind::Crater, column, row)) return kCraterInTheWay;
    if (Board_GridItemAt(board, ItemKind::Vase, column, row) || Board_IceAt(board, column, row)) return kNotHere;
    const SquareKind ground = board->squares[column][row];
    if (IsOneOf(ground, SquareKind::Bare, SquareKind::None)) return kNotHere;
    if (IsOneOf(type, PlantKind::LilyPad, PlantKind::TangleKelp, PlantKind::SeaShroom)) {
        if (!Board_IsWater(board, column, row)) return kOnlyInWater;
        return on.plant || on.under ? kNotHere : kMayPlant;
    }
    if (IsOneOf(type, PlantKind::Spikeweed, PlantKind::Spikerock) && (ground == SquareKind::Water || Board_HasRoof(board) || on.under)) return kNeedsPlainGround;
    if (ground == SquareKind::Water && !onLeaf && type != PlantKind::Cattail) {
        const bool coversCattail = on.plant && on.plant->type == PlantKind::Cattail && type == PlantKind::Pumpkin;
        if (!coversCattail) return kNotOnWater;
    }
    if (type == PlantKind::FlowerPot) return on.plant || on.under || on.around ? kNotHere : kMayPlant;
    if (Board_HasRoof(board) && !onPot) return kNeedsPot;
    if (type == PlantKind::Pumpkin) {
        if (on.plant && on.plant->type == PlantKind::CobCannon) return kNotHere;
        return on.around ? Repair(app, *on.around, type) : kMayPlant;
    }
    if (onLeaf && type == PlantKind::PotatoMine) return kOnlyOnGround;
    if (on.under && type == PlantKind::Cattail) {
        if (on.plant) return kNotHere;
        return Upgrades(on.under, type) ? kMayPlant : kNeedsUpgradable;
    }
    if (on.under && on.under->type == PlantKind::Imitater) return kNotHere;
    if (on.plant) {
        if (Upgrades(on.plant, type)) return kMayPlant;
        if (IsUpgrade(type)) return kNeedsUpgradable;
        return IsOneOf(type, PlantKind::WallNut, PlantKind::TallNut) ? Repair(app, *on.plant, type) : kNotHere;
    }
    if (!app.freePlanting) return IsUpgrade(type) ? kNeedsUpgradable : kMayPlant;
    if (type == PlantKind::CobCannon) return Board_CannonFitsAt(board, column, row) ? kMayPlant : kNeedsUpgradable;
    if (type == PlantKind::Cattail) return Board_IsWater(board, column, row) ? kMayPlant : kNotHere;
    return kMayPlant;
}
REPLACE(0x411520, 12, Board_CanPlantAt, s0, s1, eax, s2)
}  // namespace pvzre
