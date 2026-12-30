// The aquarium of zombies (mode 23): food and new swimmers (re/puzzles.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);

namespace {
constexpr int kFood = 6, kAdviceFeed = 0x32, kMostFood = 3, kFoodCost = 5;
}

Zombie* Zombiquarium_AddZombie(Challenge* challenge) {
    Zombie* zombie = NewZombie(challenge->board, 0, ZombieKind::Snorkel);
    zombie->x = static_cast<float>(RandomFloatBelow(600) + 50.0);
    zombie->y = static_cast<float>(RandomFloatBelow(300) + 100.0);
    return zombie;
}
REPLACE(0x42B7F0, 0, Zombiquarium_AddZombie, eax)

void Zombiquarium_DropFood(Challenge* challenge, int x, int y) {
    EndAdvice(challenge->board, kAdviceFeed);
    GridItem* food = GridItemPool_Allocate(&challenge->board->gridItems);
    food->type = kFood;
    food->drawOrder = 400000;
    food->column = food->row = food->count = 0;
    food->x = static_cast<float>(x - 15.0);
    food->y = static_cast<float>(y - 15.0);
    PlaySample(challenge->app, g_soundTap);
}
REPLACE_VOID(0x42BA10, 8, Zombiquarium_DropFood, edi, s0, s1)

void Zombiquarium_Click(Challenge* challenge, int x, int y) {
    if (x < 80 || x > 720 || y < 90 || y > 430) return;
    int food = 0;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.type == kFood) ++food;
    if (food < kMostFood && Board_SpendSun(challenge->board, kFoodCost)) Zombiquarium_DropFood(challenge, x, y);
}
REPLACE_VOID(0x42BAC0, 12, Zombiquarium_Click, s0, s1, s2)

namespace {
constexpr int kCostOfSwimmer = 100, kCostOfTrophy = 1000, kUntilClicked = 9;
constexpr int kAdviceNearlyDone = 0x2F, kAdviceBuyTrophy = 0x30, kAdviceGoal = 0x31, kAdviceBuySwimmer = 0x33;
constexpr int kLessonBuySwimmer = 0x13, kLessonSwimmerBought = 0x14, kLessonBuyTrophy = 0x15;

void PointAtPacket(Board* board, int number) {
    const Bank& bank = *board->bank;
    const Packet& packet = bank.packets[number];
    const float x = static_cast<float>(packet.place.x + bank.place.x), y = static_cast<float>(packet.place.y + bank.place.y);
    const int down = Whole(y), right = Whole(x);
    Tutorial_ShowArrow(board, right, down);
}
void EndLesson(Board* board, int advice, int next) {
    Board_StopTutorialArrow(board);
    Board_ClearAdvice(advice, board);
    board->lesson = next;
}
}  // namespace

// Advice as the sun grows, and the food sinks.
void Zombiquarium_Update(Challenge* challenge) {
    if (challenge->app->board->zombies.live == 0 && IsPlaying(*challenge->board)) return Board_ZombieGotThrough(challenge->board, nullptr);
    if (challenge->board->message->timeLeft == 0 && !challenge->board->adviceShown[kAdviceGoal]) {
        Text goal;
        {
            NamedText text(names::swimmersGoal);
            Text_ReplaceNumber(&goal, &text, names::matchGoalPlace, kCostOfTrophy);
        }
        ShowAdviceOnce(challenge->board, kAdviceGoal, &goal, kUntilClicked);
        String_Free(&goal);
    }
    const int has = challenge->board->sun, sun = has <= 0 ? 0 : has >= kCostOfTrophy ? kCostOfTrophy : has;
    challenge->board->meter = Curve_WholeNumber(0, kCostOfTrophy, sun, 0, 150, 1);
    if (sun >= 900) ShowAdviceOnce(challenge->board, kAdviceNearlyDone, names::almostThere, kUntilClicked);

    if (sun >= kCostOfSwimmer + 10 && challenge->board->lesson == 0) {
        challenge->board->lesson = kLessonBuySwimmer;
        PointAtPacket(challenge->board, 0);
        ShowAdviceOnce(challenge->board, kAdviceBuySwimmer, names::swimmersBuySnorkel, kUntilClicked);
    } else if (sun < kCostOfSwimmer && challenge->board->lesson == kLessonBuySwimmer) EndLesson(challenge->board, kAdviceBuySwimmer, 0);

    if (sun >= kCostOfTrophy) {
        if (challenge->board->lesson == kLessonSwimmerBought) {
            challenge->board->lesson = kLessonBuyTrophy;
            PointAtPacket(challenge->board, 1);
            ShowAdviceOnce(challenge->board, kAdviceBuyTrophy, names::swimmersBuyTrophy, kUntilClicked);
        }
    } else if (challenge->board->lesson == kLessonBuyTrophy) EndLesson(challenge->board, kAdviceBuyTrophy, kLessonSwimmerBought);

    for (GridItem& g : Each<GridItem>(challenge->board)) {
        if (g.type != kFood) continue;
        constexpr double kSinks = 0.15000000596046448, kGround = 500;
        ++g.count;
        g.y = static_cast<float>(g.y + kSinks);
        if (g.y >= kGround) GridItem_Remove(&g);
    }
}
REPLACE_VOID(0x42BB50, 4, Zombiquarium_Update, s0)
}  // namespace pvzre
