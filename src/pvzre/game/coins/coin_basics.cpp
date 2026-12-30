// Coins: what they are worth, how they lie, sound and fade (re/pickups.md, re/objects_life.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"
#include "game/coins/coin_kinds.h"

namespace pvzre {
bool Coin_IsMoney(Coin* coin);
bool Coin_IsSun(Coin* coin);
bool Coin_UnlocksMode(Coin* coin);
int Coin_SunWorth(Coin* coin);
int Coin_MoneyWorth(CoinKind type);
void Coin_Remove(Coin* coin);
void Coin_Collect(Coin* coin);

namespace {
constexpr int kMostMoney = 99999, kMostSun = 9990, kManySun = 8000;
constexpr int kAchievementCoins = 11, kAchievementSun = 12;
}

// The level's prizes, which grow in the middle of the screen when they are taken.
bool Coin_IsShownInMiddle(Coin* coin) {
    return (coin->type >= CoinKind::PrizePacket && coin->type <= CoinKind::PrizeNote) || (coin->type >= CoinKind::PrizeMoneyBag && coin->type <= CoinKind::PrizeGoldFlower) || coin->type == CoinKind::PrizeChocolate;
}
REPLACE(0x436CD0, 0, Coin_IsShownInMiddle, eax)

// Prizes point themselves out, and so does the very first money.
bool Coin_GetsMarker(Coin* coin) {
    if (Coin_IsShownInMiddle(coin) || Coin_UnlocksMode(coin)) return true;
    return IsOneOf(coin->type, CoinKind::Silver, CoinKind::Gold) && IsFirstAdventure(*coin->app) && coin->board && coin->board->level == 11 && !coin->board->moneyDropped;
}
REPLACE(0x436D30, 0, Coin_GetsMarker, ecx)

// How long it lies before it fades.
int Coin_LyingTime(Coin* coin) {
    const App& app = *coin->app;
    if (app.mode == Mode::Garden) return 6000;
    if (IsOneOf(coin->type, CoinKind::Diamond, CoinKind::Present, CoinKind::Chocolate) || coin->marked) return 1500;
    if ((IsVaseLevel(app) || (app.board && app.mode == Mode::SlotMachine)) && coin->type == CoinKind::LyingPacket) return 1500;
    return 750;
}
REPLACE(0x436DA0, 0, Coin_LyingTime, ecx)

// The plant won with a level of the first adventure, or none.
PlantKind Coin_AwardPlant(Coin* coin) {
    if (!IsFirstAdventure(*coin->app) || !coin->board || coin->board->level > 50) return PlantKind::None;
    return static_cast<PlantKind>(Level_AwardPlant(coin->board->level));
}
REPLACE(0x435520, 0, Coin_AwardPlant, ecx)

void Coin_PlayAppearSound(Coin* coin) {
    if (IsOneOf(coin->type, CoinKind::Diamond, CoinKind::Chocolate, CoinKind::PrizeChocolate, CoinKind::Present, CoinKind::PrizePresent) || Coin_UnlocksMode(coin)) PlayGroup(*coin->app, 94);
}
REPLACE_VOID(0x436750, 0, Coin_PlayAppearSound, ecx)
void Coin_PlayLandSound(Coin* coin) { if (coin->type == CoinKind::Gold) PlayGroup(*coin->app, 87); }
REPLACE_VOID(0x4367E0, 0, Coin_PlayLandSound, eax)

void Coin_PlayPickUpSound(Coin* coin) {
    if (coin->type == CoinKind::LyingPacket) PlaySample(coin->app, g_soundPacketTaken);
    else if (coin->type == CoinKind::Diamond) PlaySample(coin->app, g_soundDiamond);
    else if (IsOneOf(coin->type, CoinKind::Silver, CoinKind::Gold)) PlayGroup(*coin->app, 31);
    else if (Coin_IsSun(coin)) App_PlaySoundGroup(coin->app, 0);
    else if (IsOneOf(coin->type, CoinKind::Chocolate, CoinKind::Present, CoinKind::PrizePresent, CoinKind::PrizeChocolate) || Coin_UnlocksMode(coin)) App_PlaySoundGroup(coin->app, 71);
}
REPLACE_VOID(0x436850, 0, Coin_PlayPickUpSound, edx)

bool Board_UnlockAchievement(Board* board, int which) {
    App* app = board->app;
    if (!app->player || app->player->achievements[which]) return false;
    const bool show = true;
    Achievements_Unlock(&which, app, &show);
    return true;
}
REPLACE(0x421830, 4, Board_UnlockAchievement, eax, s0)

void Board_AddSun(Board* board, int amount) {
    board->sun += amount;
    if (board->sun > kMostSun) board->sun = kMostSun;
    if (board->sun >= kManySun) Board_UnlockAchievement(board, kAchievementSun);
}
REPLACE_VOID(0x41F4D0, 0, Board_AddSun, eax, ecx)

// It has reached its counter.
void Coin_AddWorth(Coin* coin) {
    Board* board = coin->board;
    Coin_Remove(coin);
    if (Coin_IsSun(coin)) Board_AddSun(board, Coin_SunWorth(coin));
    else if (Coin_IsMoney(coin)) {
        Player& player = *coin->app->player;
        const int worth = Coin_MoneyWorth(coin->type);
        player.money += worth;
        if (player.money > kMostMoney) player.money = kMostMoney;
        else if (player.money < 0) player.money = 0;
        if (board) board->coinsCollected += worth;
        if (coin->type != CoinKind::Diamond && ++board->coinsInARow == 30) Board_UnlockAchievement(board, kAchievementCoins);
    }
    if (coin->type == CoinKind::Diamond && board) ++board->diamondsEarned;
}
REPLACE_VOID(0x4346F0, 0, Coin_AddWorth, eax)

// A prize does not fade before it is taken care of, except the note and in the endless puzzles.
void Coin_UpdateFade(Coin* coin) {
    const bool endless = IsOneOf(coin->app->mode, Mode::VaseLast, Mode::ZombiePuzzleLast);
    if (!endless && coin->type != CoinKind::PrizeNote && Coin_IsShownInMiddle(coin)) return;
    if (--coin->fading != 0) return;
    if (IsOneOf(coin->type, CoinKind::Silver, CoinKind::Gold)) coin->board->coinsInARow = 0;
    Coin_Remove(coin);
}
REPLACE_VOID(0x434800, 0, Coin_UpdateFade, eax)

// When the level is won. Money that is just flying apart is taken by itself.
void Coin_CollectAtLevelEnd(Coin* coin) {
    const bool take = Coin_IsMoney(coin) ? coin->way != kFansOut : Coin_IsSun(coin) || IsOneOf(coin->type, CoinKind::Present, CoinKind::Chocolate) || Coin_UnlocksMode(coin);
    if (!take) return;
    Coin_PlayPickUpSound(coin);
    Coin_Collect(coin);
}
REPLACE_VOID(0x435D60, 0, Coin_CollectAtLevelEnd, esi)

// Worth of the money already on its way to the counter.
int Board_CoinValueLying41f5b0(Board* board) {
    int worth = 0;
    for (Coin& c : Each<Coin>(board)) if (c.collected && Coin_IsMoney(&c)) worth += Coin_MoneyWorth(c.type);
    return worth;
}
REPLACE(0x41F5B0, 0, Board_CoinValueLying41f5b0, edx)

// Is it under the pointer? Some are easier to hit than their picture, above all where the hammer is in hand.
bool Coin_HitTest(Coin* coin, int x, int y, Hit* hit) {
    *hit = {};
    const App& app = *coin->app;
    const bool hammer = IsHammerLevel(app);
    if (coin->gone || coin->collected) return false;
    if (coin->type == CoinKind::LyingPacket && coin->board && coin->board->hand->holds != Holds::Nothing && !hammer) return false;
    const int higher = IsOneOf(coin->type, CoinKind::Present, CoinKind::PrizePresent) || Coin_UnlocksMode(coin) ? -20 : 0;
    const int wider = hammer || coin->type == CoinKind::Sun ? 15 : 0, lower = hammer ? 30 : 0;
    const Rect& p = coin->place;
    if (x < static_cast<double>(coin->x) - wider || x >= static_cast<double>(p.width) + coin->x + wider) return false;
    if (y < static_cast<double>(higher) + coin->y - wider || y >= static_cast<double>(p.height) + coin->y + higher + wider + lower) return false;
    *hit = {coin, 3};
    return true;
}
REPLACE(0x436B70, 12, Coin_HitTest, edx, s0, s1, s2)
}  // namespace pvzre
