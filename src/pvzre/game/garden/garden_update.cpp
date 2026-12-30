// The garden's step of every update, clicks in it, and leaving it, also for the shop (re/garden_life.md).
#include "game/garden/garden_shared.h"

namespace pvzre {
void Attachment_FreeById(std::uint32_t* attached);
void ZenGarden_ClickDave(Garden* garden);
int ZenGarden_CountWantFood(Garden* garden);
PottedPlant* ZenGarden_InWheelbarrow(Garden* garden);
void ZenGarden_IntoWheelbarrow(Garden* garden, Plant* plant);
void ZenGarden_NewDay(Garden* garden);
void ZenGarden_ToolAnimationDone(Garden* garden, GridItem* tool);
void ZenGarden_UpdatePlant(Garden* garden, Plant* plant);
void ZenGarden_WakeSnail(Garden* garden);

namespace {
enum ItemType { kTool = 9, kSnail = 10 };
enum Held { kEmptyHand = 0, kPlantInHand = 3, kPlantOfWheelbarrow = 5, kGoesToWheelbarrow = 14 };  // Hand::holds
constexpr int kIsBored = 8, kUntilBored = 3000;  // Challenge::state, when nothing was done for so long
constexpr int kLessonWait = 0x18, kLessonShop = 0x19;
constexpr int kLastTool = 13;

void ShowFor(Board* board, const char* name, int style) {
    NamedText text(name);
    Message_Show(board->message, &text, style);
    board->advice = -1;
}
// The wheelbarrow's place among the tools; false if the player has none.
bool WheelbarrowPlace(Board* board, Rect* place) {
    constexpr int kWheelbarrowBought = 19;
    if (board->app->mode != Mode::Garden || board->app->player->bought[kWheelbarrowBought] <= 0) return false;
    Board_HasShovel(board, place);
    Board_FirstTool(place, board, kLastTool);
    return true;
}
bool Contains(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height; }
}  // namespace

void ZenGarden_Update(Garden* garden) {
    constexpr int kFindDialog = 0x124, kShopDialog = 4;
    if (CallVirtual<void*>(garden->app, kFindDialog, kShopDialog)) return;
    CrazyDave_Update(garden->app);
    Challenge& challenge = *garden->board->challenge;
    if (garden->board->hand->holds != kEmptyHand) {
        challenge.state = 0;
        challenge.stateTime = kUntilBored;
    } else if (garden->app->board->lesson == 0) {
        if (challenge.stateTime > 0) --challenge.stateTime;
        if (challenge.state == 0 && challenge.stateTime == 0) {
            challenge.state = kIsBored;
            challenge.stateTime = 50;
        }
    }
    ZenGarden_NewDay(garden);
    for (Plant& p : Each<Plant>(garden->board)) if (p.pot != -1) ZenGarden_UpdatePlant(garden, &p);
    for (GridItem& g : Each<GridItem>(garden->board)) {
        if (g.type == kTool) ZenGarden_ToolAnimationDone(garden, &g);
        if (g.type == kSnail) ZenGarden_UpdateSnail(garden, &g);
    }
    if (garden->board->lesson != kLessonWait || ZenGarden_CountWantFood(garden) <= 0) return;
    constexpr int kUntilShop = 11;
    ShowFor(garden->board, names::gardenGoToShop, kUntilShop);
    garden->board->lesson = kLessonShop;
    garden->board->startButton->disabled = false;
    garden->board->startButton->hidden = false;
}
REPLACE_VOID(0x52F590, 0, ZenGarden_Update, ebx)

bool ZenGarden_Click(Garden* garden, int x, int y, int clicks, Hit* hit) {
    constexpr int kNothing = 0, kSnailHit = 20;
    Challenge& challenge = *garden->board->challenge;
    if (challenge.state == kIsBored) challenge.state = 0;
    challenge.stateTime = kUntilBored;
    Board* board = garden->board;
    const int holds = board->hand->holds;
    Rect place;
    if (hit->kind == kSnailHit && holds == kEmptyHand) {
        ZenGarden_WakeSnail(garden);
    } else if (holds == kGoesToWheelbarrow) {
        if (WheelbarrowPlace(board, &place)) {
            const PottedPlant* pot = ZenGarden_InWheelbarrow(garden);
            if (Contains(place, x, y) && pot) {
                Board_ClearPointer(board);
                garden->board->hand->type = pot->type;
                garden->board->hand->copied = PlantKind::None;
                garden->board->hand->holds = kPlantOfWheelbarrow;
                return true;
            }
        }
    } else if (holds == kPlantInHand) {
        if (WheelbarrowPlace(board, &place)) {
            Plant* plant = garden->board->plants.Find(garden->board->hand->gardenPlant);
            if (plant && Contains(place, x, y) && !ZenGarden_InWheelbarrow(garden)) {
                ZenGarden_IntoWheelbarrow(garden, plant);
                Board_ClearPointer(garden->board);
                return true;
            }
        }
    } else if (hit->kind == kNothing && holds == kEmptyHand && garden->shown == kInAquarium && clicks <= -1) {
        PlaySample(garden->app, g_soundTapGlass);
    }
    if (garden->app->neighbourLine == -1) return false;
    ZenGarden_ClickDave(garden);
    return true;
}
REPLACE(0x5302A0, 16, ZenGarden_Click, s0, s1, s2, s3, ecx)

// Tools on their way do their work at once, the snail's place is kept, coins are counted or lost.
void ZenGarden_LeaveGarden(Garden* garden) {
    for (GridItem& g : Each<GridItem>(garden->board)) {
        if (g.type == kTool) {
            const int y = Whole(g.y), x = Whole(g.x);
            ZenGarden_ToolLands(garden, x, y, g.look);
            GridItem_Remove(&g);
        }
        if (g.type == kSnail) {
            garden->app->player->snailX = Whole(g.x);
            garden->app->player->snailY = Whole(g.y);
            GridItem_Remove(&g);
        }
    }
    for (Coin& c : Each<Coin>(garden->board)) {
        if (c.collected) { Coin_AddWorth(&c); continue; }
        c.gone = true;
        if (c.attachment != 0) Attachment_FreeById(&c.attachment);
    }
}
REPLACE_VOID(0x530ED0, 0, ZenGarden_LeaveGarden, ebx)
}  // namespace pvzre
