// The end of a level or of a round (re/level_end.md).
#include <initializer_list>

#include "framework/tables/sound_tables.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_SurvivalGoalReached(Board* board);
bool Board_SurvivalGoesOn(Board* board);
bool Board_LastStandGoesOn(Board* board);
bool Board_MowersPay(Board* board);
int Board_CountMowers(Board* board);
Mower* Board_BottomLawnMower(Board* board);
void Board_ClearAdvice(int which, Board* board);
void Board_DropPacketBack(Board* board);
void Board_RemoveWalkedOut(Board* board);
void LawnMower_Remove(Mower* mower);
int Coin_MoneyWorth(CoinKind type);
void Coin_AddWorth(Coin* coin);
void Coin_Remove(Coin* coin);
void Coin_CollectAtLevelEnd(Coin* coin);

namespace {
constexpr int kPause = 500, kMostMoney = 99999, kTrophies = 48;
constexpr int kSoundWon = 59, kSoundWonAll = 101;

// The last level before a new part of the house.
bool EndsPart(int level) { return IsOneOf(level, 9, 19, 29, 39, 49); }
void AddMoney(Player& player, int worth) {
    player.money += worth;
    if (player.money > kMostMoney) player.money = kMostMoney;
    else if (player.money < 0) player.money = 0;
}

void Announce(Board& board, const Text& text) {
    Message_Show(board.message, const_cast<Text*>(&text), 12);
    board.advice = -1;
}
// A round of an endless puzzle is done: "... rounds so far".
void AnnounceRounds(Board& board, const char* key) {
    Text text, filled;
    String_FromC(&text, key);
    Text_ReplaceNumber(&filled, &text, g_textNumberMark, board.challenge->rounds + 1);
    String_Free(&text);
    Challenge_SaveRecord(&board);
    Board_ClearAdvice(-1, &board);
    Announce(board, filled);
    String_Free(&filled);
}

// The song at the end, unless there is another round. The very last trophy has its own.
void PlayWon(Board& board) {
    App& app = *board.app;
    if (IsVaseLevel(app) && !VaseBreaker_LastRound(&board)) return;
    if (IsSurvival(app.mode) && !Board_SurvivalGoalReached(&board)) return;
    if ((app.mode == Mode::LastStand && board.challenge->rounds != 4) || app.mode == Mode::ZombiePuzzleLast) return;
    Music_Stop(app.music);
    bool all = app.mode == Mode::Adventure && board.level == 50;
    if (!all) {
        int missing = kTrophies;
        for (int page : {0, 1, 3}) missing -= App_CountTrophies(&app, page);
        all = missing == 1;
    }
    PlayGroup(app, all ? kSoundWonAll : kSoundWon);
}

void EndLevel(Board& board) {
    Board_DropPacketBack(&board);
    *board.app->mowersLeft = Board_CountMowers(&board);
    board.fadeOut = EndsPart(board.level) ? 500 : 600;
    if (Board_MowersPay(&board)) board.mowerPaysIn = 200;
    for (Coin& c : Each<Coin>(&board)) Coin_CollectAtLevelEnd(&c);
}

void EndSurvivalRound(Board& board) {
    board.nextRoundIn = kPause;
    Text text;
    String_FromC(&text, g_textMoreZombies);
    Announce(board, text);
    String_Free(&text);
    Music& music = *board.app->music;
    if (music.tune != -1) music.fadeLeft = music.fadeLength = kPause;
    PlaySample(board.app, g_soundBigWave);
    for (int& time : board.iceTime) if (time > board.nextRoundIn) time = board.nextRoundIn;
}
}  // namespace

void Board_LevelWon(Board* board) {
    App* app = board->app;
    if (app->state != AppState::Playing) {
        Board_DropPacketBack(board);
        *board->app->mowersLeft = 0;
        board->finished = true;
        return;
    }
    PlayWon(*board);
    if (app->mode == Mode::VaseLast) {
        board->won = true;
        board->nextRoundIn = kPause;
        return AnnounceRounds(*board, g_textVasesEndless);
    }
    if (IsVaseLevel(*app) && !VaseBreaker_LastRound(board)) {
        board->nextRoundIn = kPause;
        if (app->mode == Mode::Adventure) return Board_ClearAdvice(-1, board);
        board->won = true;
        return AnnounceRounds(*board, g_textVasesDone);
    }
    if (app->mode == Mode::ZombiePuzzleLast) {
        board->nextRoundIn = kPause;
        return AnnounceRounds(*board, g_textPuzzleEndless);
    }
    if (Board_LastStandGoesOn(board)) {
        board->nextRoundIn = kPause;
        return Survival_NextRound(board->challenge);
    }
    if (Board_SurvivalGoesOn(board)) EndSurvivalRound(*board);
    else EndLevel(*board);
    App_SetCursor(board->app, 0);
}
REPLACE_VOID(0x40F860, 0, Board_LevelWon, ecx)

// Leaving at once: what is on its way counts, the mowers pay without being shown.
void Board_CollectAndCount(Board* board) {
    if (Board_MowersPay(board)) {
        for (Mower& m : Each<Mower>(board)) {
            if (IsOneOf(m.state, 2, 3)) continue;
            const int worth = Coin_MoneyWorth(CoinKind::Gold);
            AddMoney(*board->app->player, worth);
            board->coinsCollected += worth;
        }
    }
    for (Coin& c : Each<Coin>(board)) c.collected ? Coin_AddWorth(&c) : Coin_Remove(&c);
    App_AfterLevelDone(board->app);
}
REPLACE_VOID(0x40F740, 4, Board_CollectAndCount, s0)

namespace {
// Counts down to the next round. True when that was all for this update.
bool WaitForNextRound(Board& board) {
    App* app = board.app;
    Challenge* challenge = board.challenge;
    const bool vases = IsVaseLevel(*app);
    if (!vases || app->neighbour == 0) {
        --board.nextRoundIn;
        if (app->mode == Mode::Adventure && vases && board.nextRoundIn == 300) {
            CrazyDave_Enter(app);  // the neighbour brings the next vases
            CrazyDave_Say(app, challenge->rounds == 0 ? 2700 : 2800);
            Challenge_ClearForNextRound(challenge);
            board.nextRoundIn = 100;
        }
    }
    if (board.nextRoundIn == 1 && IsSurvival(app->mode)) Board_TrySave(&board);
    if (board.nextRoundIn != 0) return false;
    if (vases && app->mode == Mode::Adventure) return true;
    if (vases && !VaseBreaker_LastRound(&board)) {
        Challenge_ClearForNextRound(challenge);
        Challenge_PlaceVases(challenge);
    } else if (app->mode == Mode::ZombiePuzzleLast) {
        Challenge_ClearForNextRound(challenge);
        Challenge_PlacePuzzlePlants(challenge);
    } else if (app->mode == Mode::LastStand) Board_ClearAdvice(-1, &board);
    else {
        board.finished = true;
        Board_RemoveWalkedOut(&board);
    }
    return true;
}

// One mower after the other turns into a coin, each with a higher sound.
void PayMower(Board& board) {
    board.mowerPaysIn = 40;
    Mower* mower = Board_BottomLawnMower(&board);
    if (!mower) return;
    const int y = Whole(mower->y + 40.0_r), x = Whole(mower->x + 40.0_r);
    Board_AddCoin(&board, x, y, CoinKind::Gold, 4);
    if (void* sound = CallVirtual<void*>(board.app->soundOutput, &SoundManagerTable::GetSoundInstance, g_soundMowerPays)) {
        CallVirtual(sound, &VoiceTable::Play, false, true);
        const float paid = static_cast<float>(6.0 - Board_CountMowers(&board));
        CallVirtual(sound, &VoiceTable::AdjustPitch, static_cast<Real>(paid <= 0 ? 0.0f : paid >= 6 ? 6.0f : paid));  // half tones
    }
    LawnMower_Remove(mower);
}
}  // namespace

void Board_UpdateFinish(Board* board) {
    if (board->nextRoundIn > 0 && WaitForNextRound(*board)) return;
    if (board->fadeOut < 0) return;
    if (--board->fadeOut == 0) {
        board->finished = true;
        return;
    }
    if (board->fadeOut == 300 && !Board_SurvivalGoesOn(board) && !EndsPart(board->level)) PlaySample(board->app, g_soundLevelOver);
    if (board->mowerPaysIn > 0 && --board->mowerPaysIn != 0) return;
    if (Board_MowersPay(board) && !Board_SurvivalGoesOn(board)) PayMower(*board);
}
REPLACE_VOID(0x40F3F0, 4, Board_UpdateFinish, s0)
}  // namespace pvzre
