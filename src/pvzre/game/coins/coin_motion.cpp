// How a coin falls, lies and flies to its counter once taken (re/pickups.md, re/objects_life.md).
#include <cmath>

#include "framework/tables/program_table.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"
#include "game/coins/coin_kinds.h"

namespace pvzre {
bool Coin_IsMoney(Coin* coin);
bool Coin_IsSun(Coin* coin);
bool Coin_UnlocksMode(Coin* coin);
bool Coin_IsShownInMiddle(Coin* coin);
int Coin_LyingTime(Coin* coin);
void Coin_AddWorth(Coin* coin);
void Coin_Collect(Coin* coin);
void Coin_PlayLandSound(Coin* coin);
void Coin_Remove(Coin* coin);
void Coin_UpdateFade(Coin* coin);
void Coin_UpdateFall(Coin* coin);
void Coin_UpdateCollected(Coin* coin);
Colour* Coin_Colour(Colour* colour, Coin* coin);

namespace {
constexpr int kAdviceMoreModes = 64;
float SizeOf(const Coin& coin) { return coin.type == CoinKind::SmallSun ? 0.5f : coin.type == CoinKind::LargeSun ? 2.0f : 1.0f; }

// The glow or arrow that hangs on what the player should notice, once it has landed.
void HangMarker(Coin& coin) {
    float x = static_cast<float>(coin.place.width / 2), y = static_cast<float>(coin.place.height / 2 - 60);
    if (coin.type == CoinKind::PrizeTrophy) x = static_cast<float>(x + 2.0);
    else if (IsOneOf(coin.type, CoinKind::PrizeMoneyBag, CoinKind::PrizeDiamond)) { x = static_cast<float>(x + 2.0); y = static_cast<float>(y - 2.0); }
    else if (coin.type == CoinKind::PrizePresent || Coin_UnlocksMode(&coin)) y = static_cast<float>(y - 20.0);
    else if (IsOneOf(coin.type, CoinKind::PrizeSilverFlower, CoinKind::PrizeGoldFlower)) { x = static_cast<float>(x - 6.0); y = static_cast<float>(y - 40.0); }
    else if (Coin_IsMoney(&coin)) { x = static_cast<float>(x + 12.0); y = static_cast<float>(y + 21.0); }
    const int kind = coin.type == CoinKind::PrizePacket ? 28 : Coin_IsMoney(&coin) ? 69 : 92;
    Particles* marker = App_AddParticles(coin.app, coin.x + x, coin.y + y, 0, kind);
    Attachment_AddParticles(&coin.attachment, marker, x, y);
    coin.marked = true;
}

void Rest(Coin& coin) {
    if (coin.getsMarker && !coin.marked) HangMarker(coin);
    if (!coin.landed) {
        coin.landed = true;
        Coin_PlayLandSound(&coin);
    }
    coin.y = static_cast<float>(coin.rest);
    coin.x = static_cast<float>(Whole(coin.x > 0 ? coin.x + 0.5 : coin.x - 0.5));
    if (coin.app->mode == Mode::LastStand && coin.board && coin.board->challenge->state != 10) return;  // the player builds
    if (Coin_IsShownInMiddle(&coin) || Coin_UnlocksMode(&coin)) return;
    if (++coin.lying >= Coin_LyingTime(&coin)) coin.fading = 15;
}

void Fall(Coin& coin, double y) {
    coin.y = static_cast<float>(y);
    if (coin.way == kFromPlant) coin.speedY = static_cast<float>(coin.speedY + static_cast<double>(0.09f));
    else if (IsOneOf(coin.way, kJumpsOut, kFromTheRight)) coin.speedY = static_cast<float>(coin.speedY + static_cast<double>(0.15f));
    coin.x = coin.speedX + coin.x;
    const float right = static_cast<float>(800 - coin.place.width);
    if (coin.x > right && coin.way != kFromTheRight) {
        coin.x = right;
        coin.speedX = static_cast<float>(-static_cast<double>(0.4f) - RandomFloatBelow(0.4f));
    } else if (coin.x < 0) {
        coin.x = 0;
        coin.speedX = static_cast<float>(RandomFloatBelow(0.4f) + static_cast<double>(0.4f));
    }
}
}  // namespace

void Coin_UpdateFall(Coin* coin) {
    if (coin->way == kFansOut) {
        coin->x = coin->speedX + coin->x;
        coin->y = coin->speedY + coin->y;
        coin->speedX = static_cast<float>(coin->speedX * static_cast<double>(0.95f));
        coin->speedY = static_cast<float>(coin->speedY * static_cast<double>(0.95f));
        if (coin->age >= 80) Coin_Collect(coin);
    } else {
        const double y = static_cast<double>(coin->speedY) + coin->y;
        if (y < coin->rest) Fall(*coin, y);
        else Rest(*coin);
    }
    if (coin->way == kFromPlant) {  // it grows as it comes out
        const float size = SizeOf(*coin);
        coin->scale = size > coin->scale ? static_cast<float>(coin->scale + static_cast<double>(0.02f)) : size;
    }
}
REPLACE_VOID(0x434850, 0, Coin_UpdateFall, edi)

namespace {
struct Goal { int x, y; };

// The counter of money lies elsewhere in the shop, in the garden and beside the neighbour.
Goal MoneyCounter(App* app) {
    if (CallVirtual<void*>(app, &ProgramTable::GetDialog, 4)) return {662, 546};
    return {app->mode == Mode::Garden || app->neighbour != 0 ? 442 : 39, 558};
}

// 0 before the start, 1 after the end, in between fast at first and slowing down.
float Between(float from, float to, float time) {
    if (time <= 0) return from;
    if (time >= 1) return to;
    const float share = static_cast<float>(time * 2.0 - static_cast<double>(time) * time);
    return static_cast<float>((static_cast<double>(to) - from) * share + from);
}

// Prizes go to the middle of the screen and grow to twice their size there.
void GrowInTheMiddle(Coin& coin, Goal goal) {
    const float time = static_cast<float>(coin.lying), part = static_cast<float>(time / 400.0);
    float scale;
    if (part <= 0) scale = 1.01f;
    else if (part >= 1) scale = 2;
    else scale = static_cast<float>(Curve_SCurve(Curve_SCurve(part)) * static_cast<double>(0.99f) + static_cast<double>(1.01f));
    coin.scale = scale;
    const float way = static_cast<float>(time / 350.0);
    coin.x = Between(coin.fromX, static_cast<float>(goal.x), way);
    coin.y = Between(coin.fromY, static_cast<float>(goal.y), way);
}

float Nearer(float at, float goal, float left) {
    if (at > goal) return static_cast<float>(at - left / 21.0);
    if (at < goal) return static_cast<float>(left / 21.0 + at);
    return at;
}

void ShowOnce(Board& board, const char* key, int style, int advice) {
    Text text;
    String_FromC(&text, key);
    if (!board.adviceShown[advice]) {
        board.adviceShown[advice] = true;
        Message_Show(board.message, &text, style);
        board.advice = advice;
    }
    String_Free(&text);
}

// The trophies for new modes stay until their message has been read.
void ArriveWithNews(Coin& coin) {
    if (coin.distance >= 15.0) return;
    Board& board = *coin.board;
    if (!board.adviceShown[kAdviceMoreModes]) ShowOnce(board, coin.type == CoinKind::MoreGames ? g_textMoreGames : coin.type == CoinKind::MorePuzzles ? g_textMorePuzzles : g_textMoreSurvival, 10, kAdviceMoreModes);
    else if (board.advice != kAdviceMoreModes || board.message->timeLeft == 0) Coin_Remove(&coin);
}

void FlyToCounter(Coin& coin, Goal goal) {
    const float goalX = static_cast<float>(goal.x), goalY = static_cast<float>(goal.y);
    const float leftX = std::fabs(static_cast<float>(static_cast<double>(coin.x) - goalX)), leftY = std::fabs(static_cast<float>(static_cast<double>(coin.y) - goalY));
    coin.x = Nearer(coin.x, goalX, leftX);
    coin.y = Nearer(coin.y, goalY, leftY);
    const float square = static_cast<float>(static_cast<double>(leftY) * leftY + static_cast<double>(leftX) * leftX);
    coin.distance = static_cast<float>(std::sqrt(static_cast<double>(square)));
    if (Coin_UnlocksMode(&coin)) return ArriveWithNews(coin);
    if (coin.distance < (Coin_IsMoney(&coin) ? 12.0f : 8.0f)) Coin_AddWorth(&coin);
    float scale = static_cast<float>(coin.distance * static_cast<double>(0.05f));
    if (scale <= 0.5f) scale = 0.5f;
    else if (scale >= 1) scale = 1;
    coin.scale = SizeOf(coin) * scale;
}
}  // namespace

void Coin_UpdateCollected(Coin* coin) {
    Goal goal{};
    if (Coin_IsSun(coin)) goal = {15, 0};
    else if (Coin_IsMoney(coin)) goal = MoneyCounter(coin->app);
    else if (Coin_UnlocksMode(coin)) goal = {35, 487};
    else if (IsOneOf(coin->type, CoinKind::Present, CoinKind::PrizePresent)) {
        if (++coin->lying >= 200) coin->fading = 15;
        return;
    } else if (Coin_IsShownInMiddle(coin)) {
        ++coin->lying;
        return GrowInTheMiddle(*coin, {400 - coin->place.width / 2, 200 - coin->place.height / 2});
    } else {
        if (coin->type == CoinKind::LyingPacket) ++coin->lying;
        return;
    }
    FlyToCounter(*coin, goal);
}
REPLACE_VOID(0x434BD0, 0, Coin_UpdateCollected, ecx)

// Sun and money get clear near their counter; everything does while it fades.
Colour* Coin_Colour(Colour* colour, Coin* coin) {
    *colour = g_white;
    if ((Coin_IsSun(coin) || Coin_IsMoney(coin)) && coin->collected) {
        float part = static_cast<float>(coin->distance * static_cast<double>(0.035f));
        if (part <= 0.35f) part = 0.35f;
        else if (part >= 1) part = 1;
        *colour = {255, 255, 255, Whole(part * 255.0)};
    } else if (coin->fading > 0) *colour = {255, 255, 255, Curve_WholeNumber(15, 0, coin->fading, 255, 0, 1)};
    return colour;
}
REPLACE(0x435450, 0, Coin_Colour, esi, ecx)

namespace {
const int* Parts(const Colour& colour) { return reinterpret_cast<const int*>(&colour); }  // red, green, blue, alpha
}

void Coin_Update(Coin* coin) {
    ++coin->age;
    if (!IsOneOf(coin->app->state, AppState::Playing, AppState::Award) && coin->board) {
        const Intro& intro = *coin->board->intro;
        if (!IsOneOf(intro.app->mode, Mode::Advert, Mode::Credits) || intro.done) return;
    }
    if (coin->fading != 0) Coin_UpdateFade(coin);
    else if (!coin->collected) Coin_UpdateFall(coin);
    else Coin_UpdateCollected(coin);
    if (!coin->attachment) return;
    // The glow and the shine go with it.
    float x = 0, y = 0;
    if (coin->type == CoinKind::Diamond) {
        x = static_cast<float>(18.0 - coin->scale * 18.0);
        y = static_cast<float>(13.0 - coin->scale * 13.0);
    }
    Attachment_UpdateAtPlace(&coin->attachment, coin->x + x, coin->y + y);
    Colour colour;
    Coin_Colour(&colour, coin);
    if (Attachment* a = g_effects->attachments->Find(coin->attachment)) Attachment_SetColour(a, Parts(colour));
    if (Attachment* a = g_effects->attachments->Find(coin->attachment)) Attachment_SetScale(a, coin->scale);
    if (coin->landed && !coin->collected) return;
    if (!IsOneOf(coin->type, CoinKind::Silver, CoinKind::Gold)) return;
    const Colour unseen{};  // no shine while it moves
    if (Attachment* a = g_effects->attachments->Find(coin->attachment)) Attachment_SetColour(a, Parts(unseen));
}
REPLACE_VOID(0x435290, 0, Coin_Update, eax)

// It breaks up into others, which fly apart in a half circle and are taken by themselves.
void Coin_FanOut(Coin* coin, CoinKind type, int amount) {
    for (int i = 0; i < amount; ++i) {
        const float parts = static_cast<float>(amount + 1);
        const float angle = static_cast<float>((i + 1) * static_cast<double>(3.14159274f) / parts + static_cast<double>(1.57079637f));
        const int y = Whole(coin->y), x = Whole(static_cast<float>(coin->x + 20.0));
        Coin* part = Board_AddCoin(coin->board, x, y, type, kFansOut);
        part->speedX = static_cast<float>(static_cast<float>(std::sin(static_cast<double>(angle))) * 5.0);
        part->speedY = static_cast<float>(static_cast<float>(std::cos(static_cast<double>(angle))) * 5.0);
    }
}
REPLACE_VOID(0x435C90, 8, Coin_FanOut, edi, s0, s1)
}  // namespace pvzre
