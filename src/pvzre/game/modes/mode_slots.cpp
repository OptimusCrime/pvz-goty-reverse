// The slot machine (mode 18): advice, the pull, what three and two alike bring (re/puzzles.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
void Challenge_PuzzleDone(Challenge* challenge, int column, int row);

namespace {
constexpr PlantKind kSun{0x38}, kDiamond{0x39};  // packets that are no plants
constexpr int kEnoughSun = 2000, kTurns = 4, kReelStyle = 16, kFromPrize = 3, kFirstX = 320, kWidth = 60, kY = 85;

void ShowPrize(Board* board, const char* name) {
    NamedText text(name);
    Message_Show(board->message, &text, kReelStyle);
    board->advice = -1;
}
// So many prizes side by side.
void Drop(Challenge* challenge, int count, CoinKind kind, PlantKind plant) {
    for (int i = 0; i < count; ++i) {
        Coin* coin = Board_AddCoin(challenge->board, kFirstX + i * kWidth / count, kY, kind, kFromPrize);
        if (kind == CoinKind::LyingPacket) coin->plant = plant;
    }
}
void DropOne(Challenge* challenge, CoinKind kind, PlantKind plant) {
    Coin* coin = Board_AddCoin(challenge->board, 360, kY, kind, kFromPrize);
    if (kind == CoinKind::LyingPacket) coin->plant = plant;
}
void GivePrize(Challenge* challenge) {
    constexpr int kSoundPrize = 15;
    const Packet* reels = challenge->board->bank->packets;
    const PlantKind a = reels[0].type, b = reels[1].type, c = reels[2].type;
    if (a != b && b != c && a != c) return;
    PlaySound(challenge->app, kSoundPrize);
    Board* board = challenge->board;
    if (a == b && b == c) {
        if (a == kDiamond) { ShowPrize(board, names::slotsThreeDiamonds); Drop(challenge, 5, CoinKind::Diamond, a); }
        else if (a == kSun) { ShowPrize(board, names::slotsThreeSuns); Drop(challenge, 20, CoinKind::Sun, a); }
        else { ShowPrize(board, names::slotsThreePlants); Drop(challenge, 3, CoinKind::LyingPacket, a); }
        return;
    }
    const PlantKind pair = a == b || a == c ? a : b;
    if (pair == kDiamond) { ShowPrize(board, names::slotsTwoDiamonds); DropOne(challenge, CoinKind::Diamond, pair); }
    else if (pair == kSun) { ShowPrize(board, names::slotsTwoSuns); Drop(challenge, 4, CoinKind::Sun, pair); }
    else { ShowPrize(board, names::slotsTwoPlants); DropOne(challenge, CoinKind::LyingPacket, pair); }
}
}  // namespace

void Challenge_UpdateSlotMachine(Challenge* challenge) {
    constexpr int kAdviceGoal = 0x2C, kAdviceNearlyDone = 0x2F, kAdvicePull = 0x37, kStays = 3;
    const int has = challenge->board->sun, sun = has <= 0 ? 0 : has >= kEnoughSun ? kEnoughSun : has;
    if (sun >= kEnoughSun - 100) ShowAdviceOnce(challenge->board, kAdviceNearlyDone, names::almostThere);
    if (sun >= kEnoughSun) {
        Challenge_PuzzleDone(challenge, 4, 2);
        EndMessage(challenge->board);
    }
    challenge->board->meter = Curve_WholeNumber(0, kEnoughSun, sun, 0, 150, 1);
    if (challenge->board->message->timeLeft == 0) {
        Text goal;
        {
            NamedText text(names::slotsGoal);
            Text_ReplaceNumber(&goal, &text, names::matchGoalPlace, kEnoughSun);
        }
        ShowAdviceOnce(challenge->board, kAdviceGoal, &goal, kReelStyle);
        String_Free(&goal);
    }
    if (challenge->state != kTurns) {
        if (challenge->board->message->timeLeft != 0 || !IsPlaying(*challenge->board)) return;
        NamedText text(names::slotsPull);
        Board_ShowAdviceOnce(kAdvicePull, challenge->board, kReelStyle, &text);
        return;
    }
    if (challenge->board->bank->packets[0].turning > 0) return;
    Reanim_PlayAndStart(&AnimationOf(challenge->app, challenge->animation), names::partPullBack, kStays, 0, 24);
    challenge->state = 0;
    GivePrize(challenge);
}
REPLACE_VOID(0x427370, 4, Challenge_UpdateSlotMachine, s0)
}  // namespace pvzre
