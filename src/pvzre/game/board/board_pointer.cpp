// What is under the pointer, and what the pointer shows (re/playing.md, re/board_life.md).
#include <cmath>
#include <initializer_list>

#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_records.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_CanInteract(Board* board);
bool Board_IsEnding(Board* board);
bool Board_ToolUnlocked(Board* board, int tool);
bool Board_TopPlantAt(Board* board, Plant* plant, int x, int y);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);
int Board_PixelToColumn(Board* board, int x, int y);
int Board_PixelToRow(Board* board, int x, int y);
int Board_PlantingColumn(Board* board, PlantKind type, int x, int y);
int Board_RowUnderTool(Board* board, PlantKind type, int x, int y);
PlantKind Board_PointerSeed(Board* board);
Rect* Board_HasShovel(Board* board, Rect* place);
Rect* Board_FirstTool(Rect* place, Board* board, int tool);
GridItem* Board_GridItemAt(Board* board, ItemKind type, int column, int row);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
bool SeedPacket_CanBeTaken(Packet* packet);
bool SeedPacket_HitTest(Bank* bank, int x, int y, Hit* hit);
bool Coin_HitTest(Coin* coin, int x, int y, Hit* hit);

namespace {
enum Under : int {  // what a hit names
    kNothing = 0, kPlant = 1, kShot = 2, kCoin = 3, kPacket = 4, kShovel = 5, kFirstTool = 6, kTreeFood = 14, kNextGarden = 15, kMenuButton = 16,
    kStartButton = 17, kSlotHandle = 18, kVase = 19, kSnail = 20, kTree = 21
};
enum Cursor : int { kArrow = 0, kPointing = 1, kDragging = 2, kHammering = 11 };
constexpr int kGoldenCan = 13, kSnailAsks = 23, kVaseOpening = 9;
constexpr int kPauseDialog = 17, kOtherDialog = 37;  // numbers of windows

bool Contains(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height; }
bool CanBePressed(const Button* b) { return b && b->pointed && !b->disabled && !b->hidden; }
bool NeighbourTalks(const App& app, const Board& board) { return IsVaseLevel(app) && board.nextRoundIn > 0 && app.neighbour != 0; }
float Distance(float dx, float dy) {
    const float sum = static_cast<float>(static_cast<double>(dx) * dx + static_cast<double>(dy) * dy);
    return static_cast<float>(std::sqrt(static_cast<double>(sum)));
}
Plant* TopOf(const PlantsOn& on) { return on.over ? on.over : on.around ? on.around : on.plant ? on.plant : on.under; }
PlantsOn OnSquare(Board* board, int column, int row) {
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    return on;
}
PlantsOn AtPixel(Board* board, int x, int y) {
    const int column = Board_PixelToColumn(board, x, y);
    return OnSquare(board, column, Board_PixelToRow(board, x, y));
}
}  // namespace

// Covers and coffee beans are meant only near their edge, so that the plant below can be reached.
Plant* Board_FindPlantNearPointer(Board* board, int x, int y) {
    for (Plant& p : Each<Plant>(board)) {
        if (p.type == PlantKind::Pumpkin) {
            const float least = OnSquare(board, p.column, p.row).plant ? 25.0f : 0.0f;
            const float away = Distance(static_cast<float>(p.place.x + 40.0) - static_cast<float>(x), static_cast<float>(p.place.y + 40.0) - static_cast<float>(y));
            if (away >= least && away <= 50 && y > p.place.y + 25.0) return &p;
        }
        if (p.type == PlantKind::CoffeeBean) {
            const float away = Distance(static_cast<float>(p.place.x + 40.0) - static_cast<float>(x), static_cast<float>(p.place.y) - static_cast<float>(y));
            if (away < 15) return &p;
        }
    }
    return nullptr;
}
REPLACE(0x414790, 8, Board_FindPlantNearPointer, edi, s0, s1)

bool Board_PlantAt(Board* board, int x, int y, Hit* hit) {
    const Hand& hand = *board->hand;
    if (hand.holds == Holds::CannonAim || hand.holds == Holds::Hammer) return false;
    Plant* plant = Board_FindPlantNearPointer(board, x, y);
    if (plant) {
        *hit = {plant, kPlant};
        return true;
    }
    if (board->app->mode == Mode::Garden) {
        plant = TopOf(AtPixel(board, x, y));
        Garden* garden = board->app->garden;
        // The can reaches a little further, to one that needs water.
        if (hand.holds == Holds::WateringCan && !(plant && ZenGarden_PlantThirsty(garden, plant))) {
            Plant* other = TopOf(AtPixel(board, x - 30, y - 20));
            if (other && ZenGarden_PlantThirsty(garden, other)) plant = other;
        }
    } else {
        const PlantsOn on = AtPixel(board, x, y);
        plant = on.plant ? on.plant : on.under;
        if (plant && IsOneOf(plant->type, PlantKind::LilyPad, PlantKind::FlowerPot) && on.around) return false;
    }
    if (!plant) return false;
    if (hand.holds == Holds::Chocolate && !ZenGarden_WantsChocolate(board->app->garden, plant)) {
        *hit = {nullptr, kNothing};
        return false;
    }
    *hit = {plant, kPlant};
    return true;
}
REPLACE(0x414980, 12, Board_PlantAt, esi, s0, s1, s2)

namespace {
// Of the coins lying here the one drawn last.
bool FindCoin(Board* board, int x, int y, Hit* hit) {
    const Coin* best = nullptr;
    Hit found;
    for (Coin& c : Each<Coin>(board)) {
        if (!Coin_HitTest(&c, x, y, &found)) continue;
        const Coin* coin = static_cast<Coin*>(found.what);
        if (best && coin->drawOrder < best->drawOrder) continue;
        *hit = found;
        best = coin;
    }
    return best != nullptr;
}

// The snail can be clicked while it asks for something, and with chocolate while it is hungry.
bool IsOnSnail(Board* board, int x, int y) {
    Garden* garden = board->app->garden;
    const Holds holds = board->hand->holds;
    bool reachable = false;
    if (holds == Holds::Chocolate) reachable = !ZenGarden_SnailHasChocolate(garden);
    else if (holds == Holds::Nothing) {
        const GridItem* snail = ZenGarden_FindSnail(garden);
        reachable = snail && snail->look == kSnailAsks;
    }
    const GridItem* snail = ZenGarden_FindSnail(garden);
    if (!reachable || !snail) return false;
    return Contains({Whole(snail->x - 6.0), Whole(snail->y - 10.0), 84, 90}, x, y);
}

int GardenToolAt(Board* board, int x, int y) {
    if (!Board_CanInteract(board)) return kNothing;
    for (int tool = kFirstTool; tool <= kNextGarden; ++tool) {
        if (!Board_ToolUnlocked(board, tool) || (tool == kTreeFood && !TreeOfWisdom_CanFeed(board->challenge))) continue;
        Rect place;
        Board_HasShovel(board, &place);
        if (tool == kNextGarden) place.x = 564;
        else Board_FirstTool(&place, board, tool);
        if (Contains(place, x, y)) return tool;
    }
    return kNothing;
}

GridItem* VaseAt(Board* board, int x, int y) {
    App& app = *board->app;
    if (!IsVaseLevel(app) || board->hand->holds != Holds::Nothing || board->challenge->state == kVaseOpening || app.state != AppState::Playing) return nullptr;
    if (CallVirtual(&app, &ProgramTable::GetDialog, kPauseDialog) != nullptr || CallVirtual(&app, &ProgramTable::GetDialog, kOtherDialog) != nullptr) return nullptr;
    const int column = Board_PixelToColumn(board, x, y);
    return Board_GridItemAt(board, ItemKind::Vase, column, Board_PixelToRow(board, x, y));
}

bool IsOnSlotHandle(Board* board, int x, int y) {
    if (!board->app->board || board->app->mode != Mode::SlotMachine) return false;
    Rect handle;
    Challenge_SlotHandle(&handle, board->challenge);
    return Contains(handle, x, y) && board->challenge->state == 0 && !Board_IsEnding(board);
}
}  // namespace

// What a click here would mean. Where only the kind is known, the rest of the answer stays as it was.
bool Board_HitTest(Board* board, int x, int y, Hit* hit) {
    const auto is = [&](int kind) { hit->kind = kind; return true; };
    const App& app = *board->app;
    const Hand& hand = *board->hand;
    if (board->fadeOut >= 0 || NeighbourTalks(app, *board)) {
        *hit = {nullptr, kNothing};
        return false;
    }
    if (CanBePressed(board->menuButton) && Board_CanInteract(board)) return is(kMenuButton);
    if (CanBePressed(board->startButton) && Board_CanInteract(board)) return is(kStartButton);
    Rect shovel;
    Board_HasShovel(board, &shovel);
    if (SeedPacket_HitTest(board->bank, x, y, hit) && IsOneOf(hand.holds, Holds::Nothing, Holds::CannonAim, Holds::Hammer)) return true;
    if (board->shovelShown && Contains(shovel, x, y) && Board_CanInteract(board)) return is(kShovel);
    if (IsOneOf(hand.holds, Holds::Nothing, Holds::Hammer) && FindCoin(board, x, y, hit)) return true;
    if (app.mode == Mode::Garden && IsOnSnail(board, x, y)) return is(kSnail);
    if (app.mode == Mode::Tree && hand.holds == Holds::TreeFood && TreeOfWisdom_HitTest(board->challenge, x, y, hit)) return true;
    if (app.mode == Mode::Garden || app.mode == Mode::Tree) {
        if (const int tool = GardenToolAt(board, x, y)) return is(tool);
    }
    if (Board_PlantAt(board, x, y, hit)) return true;
    if (GridItem* vase = VaseAt(board, x, y)) {
        *hit = {vase, kVase};
        return true;
    }
    if (IsOnSlotHandle(board, x, y)) return is(kSlotHandle);
    *hit = {nullptr, kNothing};
    return false;
}
REPLACE(0x414C40, 16, Board_HitTest, s0, s1, s2, s3)

namespace {
int CursorHere(Board* board, int x, int y) {
    if (board->paused || board->fadeOut >= 0 || board->frozenFor > 0 || board->app->state == AppState::Lost) return kArrow;
    Hit hit;
    Board_HitTest(board, x, y, &hit);
    const Holds holds = board->hand->holds;
    bool points = false, drags = false;
    if (hit.kind == kPacket) points = SeedPacket_CanBeTaken(static_cast<Packet*>(hit.what));
    else if (hit.kind == kPlant) {
        drags = IsMatchThree(board->app->mode) && !Board_IsEnding(board);
        points = static_cast<Plant*>(hit.what)->state == PlantState::CannonReady && holds == Holds::Nothing;  // a cannon
    } else points = (hit.kind >= kShot && hit.kind <= kTree && hit.kind != kVase) || (hit.kind == kVase && holds == Holds::Nothing);
    if (board->challenge->dragging || drags) return kDragging;
    if (points) return kPointing;
    return holds == Holds::Hammer && IsOneOf(hit.kind, kNothing, kVase) ? kHammering : kArrow;
}
}  // namespace

// The shape of the pointer. The choice of the plants and open windows have their own.
void Board_UpdatePointer(Board* board) {
    App& app = *board->app;
    const int x = app.windows->mouseX - board->place.x, y = app.windows->mouseY - board->place.y;
    if (app.seedChooser && CallVirtual(app.seedChooser, &WidgetTable::Contains, board->place.x + x, board->place.y + y)) return;
    if (CallVirtual(&app, &ProgramTable::GetDialogCount) > 0) return;
    App_SetCursor(&app, CursorHere(board, x, y));
}
REPLACE_VOID(0x411A30, 0, Board_UpdatePointer, edi)

// The one that stands lowest.
Zombie* Board_ZombieUnderMouse(Board* board, int x, int y) {
    Zombie* best = nullptr;
    for (Zombie& z : Each<Zombie>(board)) {
        if (z.gone || IsDying(z)) continue;
        if (board->app->state == AppState::Intro && z.type >= ZombieKind::PeaHead && z.type <= ZombieKind::TallNutHead) continue;
        Rect body;
        Zombie_HitBox(&body, &z);
        if (Contains(body, x, y) && (!best || z.place.y > best->place.y)) best = &z;
    }
    return best;
}
REPLACE(0x411C70, 12, Board_ZombieUnderMouse, s0, s1, s2)

namespace {
void HighlightWithPot(Board* board, Plant* plant) {
    plant->highlighted = true;
    if (Plant* under = OnSquare(board, plant->column, plant->row).under) under->highlighted = true;
}
}  // namespace

// The plant the tool in the hand would be used on; the golden can waters all around the pointer.
void Board_HighlightPlant(Board* board, int x, int y) {
    const App& app = *board->app;
    if (board->hand->holds == Holds::WateringCan && app.player->bought[wares::kGoldenCan] != 0) {
        for (Plant& p : Each<Plant>(board)) if (Board_TopPlantAt(board, &p, x, y)) HighlightWithPot(board, &p);
        return;
    }
    Hit hit;
    Board_HitTest(board, x, y, &hit);
    if (hit.kind != kPlant) return;
    Plant* plant = static_cast<Plant*>(hit.what);
    if (app.mode == Mode::Garden) HighlightWithPot(board, plant);
    else if (plant->type != PlantKind::GraveBuster) plant->highlighted = true;
}
REPLACE_VOID(0x411E30, 8, Board_HighlightPlant, edi, s0, s1)

namespace {
bool IsForPlants(const Board& board) {
    const Holds holds = board.hand->holds;
    return holds == Holds::Shovel || (holds >= Holds::WateringCan && holds < Holds::Wheelbarrow) || (holds == Holds::Wheelbarrow && !ZenGarden_InWheelbarrow(board.app->garden));
}
// A nut or a cover repairs one of its kind, coffee wakes who sleeps.
void HighlightRepaired(Board* board, PlantKind seed) {
    if (!IsOneOf(seed, PlantKind::CoffeeBean, PlantKind::WallNut, PlantKind::TallNut, PlantKind::Pumpkin)) return;
    const WidgetManager& keys = *board->app->windows;
    const int column = Board_PlantingColumn(board, seed, keys.mouseX, keys.mouseY), row = Board_RowUnderTool(board, seed, keys.mouseX, keys.mouseY);
    const PlantsOn on = OnSquare(board, column, row);
    Plant* plant = seed == PlantKind::Pumpkin ? on.around : on.plant;
    if (!plant || (seed == PlantKind::CoffeeBean ? !plant->asleep : plant->type != seed)) return;
    if (Board_CanPlantAt(board, column, row, seed) == 0) plant->highlighted = true;
}
}  // namespace

void Board_UpdateMouse(Board* board) {
    Board_UpdatePointer(board);
    Board_UpdateToolTip(board);
    for (Plant& p : Each<Plant>(board)) p.highlighted = false;
    const PlantKind seed = Board_PointerSeed(board);
    const App& app = *board->app;
    const int x = app.windows->mouseX - board->place.x, y = app.windows->mouseY - board->place.y;
    Hit hit;
    if (IsVaseLevel(app)) {
        for (GridItem& item : Each<GridItem>(board)) if (item.type == ItemKind::Vase) item.lit = false;
        Board_HitTest(board, x, y, &hit);
        if (hit.kind == kVase) {
            static_cast<GridItem*>(hit.what)->lit = true;
            return;
        }
    }
    if (app.mode == Mode::Garden) {
        if (GridItem* snail = ZenGarden_FindSnail(app.garden)) {
            Board_HitTest(board, x, y, &hit);
            snail->lit = hit.kind == kSnail;
        }
    }
    if (IsForPlants(*board)) Board_HighlightPlant(board, x, y);
    else HighlightRepaired(board, seed);
}
REPLACE_VOID(0x411FA0, 0, Board_UpdateMouse, eax)
}  // namespace pvzre
