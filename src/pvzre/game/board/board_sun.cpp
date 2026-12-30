// Sun to pay with, and how far a survival game has come (re/playing.md, re/levels.md).
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
bool Coin_IsSun(Coin* coin);
int Coin_SunWorth(Coin* coin);
bool Board_NextCoin(Board* board, Coin** at);

// What has been picked up and is still flying to the counter.
int Board_SunOnTheWay(Board* board) {
    int sun = 0;
    for (Coin* c = nullptr; Board_NextCoin(board, &c);) if (c->collected && Coin_IsSun(c)) sun += Coin_SunWorth(c);
    return sun;
}
REPLACE(0x41F540, 0, Board_SunOnTheWay, edx)

bool Board_CanPay(Board* board, int cost) { return cost <= board->sun + Board_SunOnTheWay(board); }
REPLACE(0x41F670, 4, Board_CanPay, edx, s0)

// Takes the sun, or buzzes and lets the counter blink.
bool Board_SpendSun(Board* board, int cost) {
    if (cost <= board->sun + Board_SunOnTheWay(board)) { board->sun -= cost; return true; }
    PlaySample(board->app, g_soundBuzzer);
    board->sunBlinks = 70;
    return false;
}
REPLACE(0x41F620, 0, Board_SpendSun, edi, ebx)

// Five flags in the five easy survival modes, ten in the hard ones; a flag is ten waves.
bool Board_SurvivalGoalReached(Board* board) {
    const Mode mode = board->app->mode;
    const bool easy = mode >= Mode::SurvivalFirst && mode <= Mode::SurvivalNormalLast, hard = mode >= Mode::SurvivalHardFirst && mode <= Mode::SurvivalHardLast;
    if (!easy && !hard) return false;
    const int flags = (board->challenge->rounds + 1) * (easy ? 10 : 20) / 10;
    return flags >= (easy ? 5 : 10);
}
REPLACE(0x416E10, 0, Board_SurvivalGoalReached, edi)

bool Board_SurvivalGoesOn(Board* board) {
    const Mode mode = board->app->mode;
    return mode >= Mode::SurvivalFirst && mode <= Mode::SurvivalLast && !Board_SurvivalGoalReached(board);
}
REPLACE(0x416ED0, 0, Board_SurvivalGoesOn, eax)
}  // namespace pvzre
