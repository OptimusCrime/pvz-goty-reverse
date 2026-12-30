// The tools of the garden at work, and what grows from them (re/garden.md).
#include "game/garden/garden_shared.h"

namespace pvzre {
bool ZenGarden_AllSprouted(Garden* garden);
void ZenGarden_FeedChocolate(Garden* garden, Plant* plant);
GridItem* ZenGarden_FindSnail(Garden* garden);
void ZenGarden_WakeSnail(Garden* garden);
int ZenGarden_PixelToColumn(Garden* garden, int x, int y);
int ZenGarden_PixelToRow(Garden* garden, int x, int y);
int ZenGarden_PlantNeed(PottedPlant* pot);
void ZenGarden_RemovePlant(Garden* garden, Plant* plant);
void ZenGarden_WaterPlant(Garden* garden, Plant* plant);
void ZenGarden_WishMet(Garden* garden, Plant* plant);

namespace {
enum Tool { kCan = 14, kFood = 15, kSpray = 16, kMusic = 17, kGoldenCan = 18 };  // GridItem::look of the tool on its way
enum Coins { kGold = 2, kDiamond = 3, kFromPlant = 3 };
constexpr int kHoldsPlant = 3;

void ShowUntilClicked(App* app, const char* name) {
    constexpr int kStyle = 9;
    NamedText text(name);
    Board* board = app->board;
    Message_Show(board->message, &text, kStyle);
    board->advice = -1;
}
// As TopPlantOrNone, but what is around a plant comes before the plant.
Plant* PlantForTool(Board* board, int column, int row) {
    if (static_cast<unsigned>(column) > 8 || static_cast<unsigned>(row) > 5) return nullptr;
    if (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro)) return nullptr;
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    return on.over ? on.over : on.around ? on.around : on.plant ? on.plant : on.under;
}
}  // namespace

void ZenGarden_GrowPlant(Garden* garden, Plant* plant) {
    constexpr int kSoundGrows = 0x3F, kSoundCoin = 4;
    PottedPlant& pot = PotOf(garden, plant);
    const std::int64_t now = SecondsNowLong(nullptr);
    ++pot.age;
    pot.grownAt = now;
    pot.wish = pot.waterings = 0;
    if (pot.age == 1) {  // the sprout becomes the plant it is
        ZenGarden_RemovePlant(garden, plant);
        const Plant* grown = ZenGarden_CreatePlant(garden, plant->pot);
        PlaySample(garden->app, g_soundSprout);
        if (garden->board && garden->board->hand && garden->board->hand->holds == kHoldsPlant) {
            Hand& hand = *garden->board->hand;
            hand.type = grown->type;
            hand.copied = grown->copied;
            hand.holds = kHoldsPlant;
            hand.gardenPlant = grown->id;
        }
    } else {
        plant->stateTime = 100;
        PlaySound(garden->app, kSoundGrows);
    }
    PlaySound(garden->app, kSoundCoin);
    const auto pay = [&](int fromLeft, int kind) { Board_AddCoin(garden->board, plant->place.x + fromLeft, plant->place.y, kind, kFromPlant); };
    if (pot.age == 1) pay(40, kGold);
    else if (pot.age == 2) { pay(30, kGold); pay(50, kGold); }
    else if (pot.age == kFullGrown) {
        if (pot.type == PlantKind::Marigold) pay(40, kDiamond);
        else { pay(10, kDiamond); pay(70, kDiamond); }
    }
}
REPLACE_VOID(0x52C950, 0, ZenGarden_GrowPlant, esi, edi)

void ZenGarden_ToolLands(Garden* garden, int x, int y, int tool) {
    if (tool == kGoldenCan) {  // waters all plants around the point
        for (Plant& p : Each<Plant>(garden->board))
            if (Board_TopPlantAt(garden->board, &p, x, y) && ZenGarden_PlantNeed(&PotOf(garden, &p)) == kNeedsWater) ZenGarden_WaterPlant(garden, &p);
        return;
    }
    const int column = ZenGarden_PixelToColumn(garden, x, y), row = ZenGarden_PixelToRow(garden, x, y);
    Plant* plant = PlantForTool(garden->board, column, row);
    if (!plant) return;
    const int need = ZenGarden_PlantNeed(&PotOf(garden, plant));
    if (need == kNeedsWater && tool == kCan) ZenGarden_WaterPlant(garden, plant);
    else if (need == kNeedsFood && tool == kFood) ZenGarden_GrowPlant(garden, plant);
    else if ((need == kNeedsSpray && tool == kSpray) || (need == kNeedsMusic && tool == kMusic)) ZenGarden_WishMet(garden, plant);

    constexpr int kLessonFeed = 0x1A, kLessonOver = 0x1B, kFoodInShop = 14, kNoFood = 1000, kGift = 5;
    if (garden->board->lesson != kLessonFeed || tool != kFood) return;
    if (ZenGarden_AllSprouted(garden)) {
        garden->app->board->lesson = kLessonOver;
        ShowUntilClicked(garden->app, names::gardenLessonOver);
        garden->board->menuButton->disabled = false;
        garden->board->menuButton->hidden = false;
    } else if (garden->app->player->bought[kFoodInShop] == kNoFood) {
        garden->app->player->bought[kFoodInShop] = kNoFood + kGift;
        ShowUntilClicked(garden->app, names::gardenBuyFood);
    }
}
REPLACE_VOID(0x52DD10, 16, ZenGarden_ToolLands, s0, s1, s2, s3)

namespace {
// The picture of a tool at work.
Animation* ToolPicture(Garden* garden, GridItem* tool, int kind, float x, float y, int look) {
    Animation* picture = App_AddReanim(garden->app, x, y, 0, kind);
    tool->animation = picture->id;
    tool->look = look;
    return picture;
}
// Chocolate for the snail, which wakes, and for the plant.
void GiveChocolate(Garden* garden, Plant* plant) {
    constexpr int kSoundEats = 0x53, kCrumbs = 0x46;
    GridItem* snail = ZenGarden_FindSnail(garden);
    if (snail && snail->lit) {
        ZenGarden_WakeSnail(garden);
        AddParticles(garden->app, static_cast<float>(snail->x + 40.0), static_cast<float>(snail->y + 40.0), snail->drawOrder + 1, kCrumbs);
        const int now = SecondsNow(nullptr);
        garden->app->player->snailFedAt = now;
        --garden->app->player->chocolate;
        PlaySound(garden->app, kSoundEats);
        PlaySample(garden->app, g_soundChocolate);
    }
    if (plant) {
        --garden->app->player->chocolate;
        ZenGarden_FeedChocolate(garden, plant);
        PlaySound(garden->app, kSoundEats);
    }
}
}  // namespace

// The tool in the hand is used on the plant that lights up under it.
void ZenGarden_UseTool(Garden* garden, int x, int y, int tool) {
    enum Held { kHoldsCan = 9, kHoldsFood = 10, kHoldsSpray = 11, kHoldsMusic = 12, kHoldsChocolate = 13 };
    enum Animations { kAnimationCan = 0x69, kAnimationFood = 0x6A, kAnimationSpray = 0x6B, kAnimationMusic = 0x6C };
    enum Sounds { kSoundCan = 0x4D, kSoundFood = 0x51, kSoundSpray = 0x54, kSoundMusic = 0x63 };
    constexpr int kToolOnItsWay = 9, kGoldenCanBought = 13, kFoodBought = 14, kSprayBought = 15, kStays = 3;
    Plant* plant = nullptr;
    for (Plant& p : Each<Plant>(garden->board)) if (p.highlighted && p.pot != -1) { plant = &p; break; }
    if (tool == kHoldsChocolate) GiveChocolate(garden, plant);
    if (plant) {
        GridItem* item = GridItemPool_Allocate(&garden->board->gridItems);
        const Rect& at = plant->place;
        item->type = kToolOnItsWay;
        item->column = plant->column;
        item->row = plant->row;
        item->x = static_cast<float>(at.x + 40);
        item->y = static_cast<float>(at.y + 40);
        item->drawOrder = 800000;
        const float left = static_cast<float>(at.x), top = static_cast<float>(at.y);
        if (tool == kHoldsCan) {
            if (garden->app->player->bought[kGoldenCanBought] != 0) {  // works where the mouse is
                item->x = static_cast<float>(x);
                item->y = static_cast<float>(y);
                Reanim_PlayAndStart(ToolPicture(garden, item, kAnimationCan, item->x, item->y, kGoldenCan), names::partGoldenCan, kStays, 0, 8);
            } else {
                Reanim_PlayAndStart(ToolPicture(garden, item, kAnimationCan, static_cast<float>(at.x + 32), top, kCan), names::partCan, kStays, 0, 0);
            }
            PlaySound(garden->app, kSoundCan);
        } else if (tool == kHoldsFood) {
            ToolPicture(garden, item, kAnimationFood, left, top, kFood)->loop = kStays;
            PlaySound(garden->app, kSoundFood);
            --garden->app->player->bought[kFoodBought];
        } else if (tool == kHoldsSpray) {
            ToolPicture(garden, item, kAnimationSpray, static_cast<float>(at.x + 54), top, kSpray)->loop = kStays;
            PlaySound(garden->app, kSoundSpray);
            --garden->app->player->bought[kSprayBought];
        } else if (tool == kHoldsMusic) {
            Animation* picture = ToolPicture(garden, item, kAnimationMusic, static_cast<float>(at.x + 20), static_cast<float>(at.y + 34), kMusic);
            picture->rate = 20;
            picture->loop = 0;
            PlaySound(garden->app, kSoundMusic);
        }
    }
    Board_ClearPointer(garden->board);
}
REPLACE_VOID(0x52D5E0, 16, ZenGarden_UseTool, s0, s1, s2, s3)
}  // namespace pvzre
