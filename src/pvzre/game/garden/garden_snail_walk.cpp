// The garden's snail on its way: where it goes, how it crawls, turns and picks up coins (re/garden.md).
#include <cmath>

#include "framework/library.h"
#include "game/garden/garden_shared.h"

namespace pvzre {
float Curve_BetweenF(CurveKind curve, float start, float end, float now, float from, float to);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
float Reanim_GroundSpeed(Animation* animation);
bool Reanim_ShowsTrack(Animation* animation, const char* track);
bool ZenGarden_SnailAwake(Garden* garden);
void ZenGarden_SnailGoesIn(Garden* garden, GridItem* snail);
bool ZenGarden_SnailHasChocolate(Garden* garden);
void ZenGarden_SnailSleep(Garden* garden, GridItem* snail, int mixing);
void ZenGarden_SnailSpeedUp(Garden* garden, GridItem* snail);
void ZenGarden_SnailTrail(Garden* garden, GridItem* snail, bool chocolate);
void ZenGarden_SnailWakes(Garden* garden, GridItem* snail);

namespace {
enum State { kGoesLeft = 0x13, kTurnsLeft = 0x14, kGoesRight = 0x15, kTurnsRight = 0x16, kSleeps = 0x17, kGoesIn = 0x18, kComesOut = 0x19 };
constexpr int kStays = 3, kAgain = 0, kMixing = 10, kStraight = 1;
constexpr float kPace = 6, kSize = 0.8f;
constexpr double kCoinMiddle = 30;

float Distance(float x, float y, float toX, float toY) {
    const double right = x - static_cast<double>(toX), down = y - static_cast<double>(toY);
    const float square = static_cast<float>(right * right + down * down);
    return static_cast<float>(std::sqrt(static_cast<double>(square)));
}
struct Places { const PotPlace* first; int count; };
Places PlacesOf(const Board& board) {
    if (board.scene == Scene::MushroomGarden) return {g_mushroomPots, 8};
    if (board.scene == Scene::Aquarium) return {g_aquariumPots, 8};
    return {g_greenhousePots, 32};
}
bool IsHeldOut(const Garden& garden) { return garden.board->hand->holds == Holds::Chocolate; }
void TurnRound(Garden* garden, GridItem* snail, State turn) {
    snail->look = turn;
    Reanim_PlayAndStart(&AnimationOf(garden->app, snail->animation), names::partSnailTurns, kStays, kMixing, kPace);
    snail->trailLength = 0;
}
}  // namespace

// The coin that is worth most for the way to it, or a place, rather one with a plant near its height.
void ZenGarden_SnailThink(Garden* garden, GridItem* snail) {
    constexpr int kFirstGoes = 3000, kLastGoes = 6000;
    const float left = Distance(snail->x, snail->y, snail->goalX, snail->goalY);
    const Coin* best = nullptr;
    float least = 0;
    for (Coin& c : Each<Coin>(garden->board)) {
        if (c.collected || c.y != c.rest) continue;
        const float x = c.x, y = static_cast<float>(c.y + kCoinMiddle);
        float cost = Distance(snail->x, snail->y, x, y);
        if (c.type == CoinKind::Gold) cost = static_cast<float>(cost - 40.0);
        else if (c.type == CoinKind::Diamond) cost = static_cast<float>(cost - 80.0);
        if (Distance(snail->goalX, snail->goalY, x, y) < 5) {  // it is already on the way there
            cost = static_cast<float>(cost - 20.0);
            cost = static_cast<float>(static_cast<double>(Curve_WholeNumber(kFirstGoes, kLastGoes, c.lying, 0, -40, kStraight)) + cost);
        }
        if (!best || least > cost) { least = cost; best = &c; }
    }
    if (best) {
        snail->goalX = best->x;
        snail->goalY = static_cast<float>(best->y + kCoinMiddle);
    } else {
        if (left > 10) return;
        const Places places = PlacesOf(*garden->board);
        WeightedSquare choice[32];
        for (int i = 0; i < places.count; ++i) {
            const PotPlace& p = places.first[i];
            const bool taken = TopPlantOrNone(garden->board, p.column, p.row) != nullptr;
            choice[i] = {p.x + 15, p.y + 80, 1};
            if (taken) {
                const float up = static_cast<float>(choice[i].row - static_cast<double>(snail->y)), far = std::fabs(up);
                choice[i].weight = static_cast<int>(2000.0 - far);
            }
        }
        const WeightedSquare* goal = WeightedPick_Grid(choice, places.count);
        snail->goalX = static_cast<float>(goal->column);
        snail->goalY = static_cast<float>(goal->row);
    }
    snail->count = 100;
    if (snail->x > snail->goalX && snail->look == kGoesRight) TurnRound(garden, snail, kTurnsLeft);
    else if (snail->x < snail->goalX && snail->look == kGoesLeft) TurnRound(garden, snail, kTurnsRight);
}
REPLACE_VOID(0x52E730, 8, ZenGarden_SnailThink, s0, s1)

namespace {
// Its steps left or right, and up or down by at most half a point, or a whole with chocolate.
void Crawl(Garden* garden, GridItem* snail, Animation* body, bool chocolate) {
    const float right = static_cast<float>(static_cast<double>(snail->x) - snail->goalX), down = static_cast<float>(static_cast<double>(snail->y) - snail->goalY);
    float rise = 0.5f, step = static_cast<float>(Reanim_GroundSpeed(body) * 15.0);
    if (chocolate) {
        rise = 1;
        if (step <= 0.5f) step = 0.5f;
    } else if (IsHeldOut(*garden)) rise = step = 0;
    const float up = std::fabs(down);
    rise = static_cast<float>(static_cast<double>(Curve_BetweenF(kStraight, 20, 5, up, 1, 0.2f)) * rise);
    if (snail->look == kGoesLeft) {
        snail->x = static_cast<float>(static_cast<double>(snail->x) - step);
        if (snail->goalX > snail->x) snail->x = snail->goalX;
    } else if (snail->look == kGoesRight) {
        snail->x = static_cast<float>(static_cast<double>(snail->x) + step);
        if (snail->goalX < snail->x) snail->x = snail->goalX;
    } else return;
    if (rise > up) snail->y = snail->goalY;
    else snail->y = static_cast<float>(down > 0 ? static_cast<double>(snail->y) - rise : static_cast<double>(snail->y) + rise);
    if ((std::fabs(right) < 5 && up < 5) || snail->count == 0) ZenGarden_SnailThink(garden, snail);
}
void ShowUnlessShown(Animation* body, const char* part) { if (!Reanim_ShowsTrack(body, part)) Reanim_PlayAndStart(body, part, kAgain, kMixing, kPace); }

// It is tired: true if that is all it does now.
bool GoesToSleep(Garden* garden, GridItem* snail, Animation* body) {
    constexpr float kFloor = 461, kOnFloor = 471;
    if (snail->y < kFloor) {
        if (snail->goalY != kFloor) snail->goalY = kOnFloor;
        return false;
    }
    if (snail->look == kGoesLeft) { ZenGarden_SnailGoesIn(garden, snail); return true; }
    if (snail->look != kGoesRight) return false;
    snail->look = kTurnsLeft;
    Reanim_PlayAndStart(body, names::partSnailTurns, kStays, kMixing, kPace);
    snail->goalX = snail->x;
    snail->trailLength = 0;
    snail->goalY = snail->y;
    return true;
}
void CollectNearCoins(Garden* garden, const GridItem* snail) {
    for (Coin& c : Each<Coin>(garden->board)) {
        if (c.collected || Distance(snail->x, snail->y, c.x, static_cast<float>(c.y + kCoinMiddle)) >= 20) continue;
        Coin_PlayPickUpSound(&c);
        Coin_Collect(&c);
    }
}
}  // namespace

void ZenGarden_UpdateSnail(Garden* garden, GridItem* snail) {
    Animation* body = &AnimationOf(garden->app, snail->animation);
    const int now = Library_Seconds(nullptr);
    if (garden->app->player->snailFedAt > now || garden->app->player->bought[wares::kSnail] > now) {  // the clock was set back
        garden->app->player->bought[wares::kSnail] = 2;
        garden->app->player->snailFedAt = 0;
    }
    const bool chocolate = Library_Seconds(nullptr) - garden->app->player->snailFedAt < kHour;
    ZenGarden_SnailTrail(garden, snail, chocolate);
    if (snail->look == kGoesIn) {
        if (body->loops > 0) ZenGarden_SnailSleep(garden, snail, 20);
        return;
    }
    if (snail->look == kSleeps) {
        AnimationTrack& sleep = body->tracks[Reanim_TrackNumber(body, names::partSnailSleep)];
        Animation* letters = Attachment_FirstReanim(&sleep.attached);
        Reanim_SetGroupByPrefix(letters, names::partSleepingLetter, IsHeldOut(*garden) ? -1 : 0);
        if (ZenGarden_SnailAwake(garden)) ZenGarden_SnailWakes(garden, snail);
        return;
    }
    if (snail->look == kComesOut) {
        if (body->loops <= 0) return;
        snail->look = kGoesLeft;
        Reanim_PlayAndStart(body, names::partSnailCrawls, kAgain, kMixing, kPace);
        return ZenGarden_SnailThink(garden, snail);
    }
    if (!ZenGarden_SnailAwake(garden) && GoesToSleep(garden, snail, body)) return;
    if (snail->count > 0) --snail->count;
    CollectNearCoins(garden, snail);
    if (IsOneOf(snail->look, kGoesLeft, kGoesRight))
        ShowUnlessShown(body, IsHeldOut(*garden) && !ZenGarden_SnailHasChocolate(garden) ? names::partSnailLooks : names::partSnailCrawls);
    Crawl(garden, snail, body, chocolate);
    if (IsOneOf(snail->look, kTurnsLeft, kTurnsRight) && body->loops > 0) {
        snail->look = snail->look == kTurnsLeft ? kGoesLeft : kGoesRight;
        Reanim_PlayAndStart(body, names::partSnailCrawls, kAgain, kMixing, kPace);
    }
    ZenGarden_SnailSpeedUp(garden, snail);
    const bool facesRight = IsOneOf(snail->look, kGoesRight, kTurnsLeft);
    body->scaleX = facesRight ? -kSize : kSize;
    body->scaleY = kSize;
    body->moveX = facesRight ? static_cast<float>(snail->x + 69.0) : snail->x;  // turned round at its middle
    body->moveY = snail->y;
    snail->drawOrder = Whole(snail->y - 30.0) + 302000;
}
REPLACE_VOID(0x52EF60, 8, ZenGarden_UpdateSnail, s0, s1)
}  // namespace pvzre
