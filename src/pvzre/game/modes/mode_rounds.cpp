// Ends and rounds of the puzzles and special modes (re/puzzle_rules.md, re/minigames.md, re/level_end.md).
#include "framework/tables/game_tables.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
bool VaseBreaker_LastRound(Board* board);
bool ZenGarden_CanDropChocolate(Garden* garden);
bool ZenGarden_IsFull(Garden* garden, bool withPlantsLyingAbout);

namespace {
constexpr int kHalfSquare = 40, kCoinFromPrize = 3, kParticlesWholeField = 0x51, kSoundCoin = 4;
enum Won { kLevelWon = 1 };

void WholeFieldEffect(App* app) { AddParticles(app, 400, 300, 400000, kParticlesWholeField); }
void KeepIfBetter(Board* board, int rounds) {
    int& best = board->app->player->best[static_cast<int>(board->app->mode)];
    if (rounds <= best) return;
    best = rounds;
    if (board->app->player) Player_Save(board->app->player);
}
bool HasRounds(Mode mode) { return mode == Mode::VaseLast || mode == Mode::ZombiePuzzleLast; }  // the two endless puzzles
}  // namespace

// Every third round of the zombie puzzle without end and every tenth of the vases brings a present, every round of the others.
bool Challenge_PresentIsDue(Challenge* challenge) {
    const Mode mode = challenge->app->mode;
    if (mode == Mode::Adventure) return false;
    const int every = mode == Mode::ZombiePuzzleLast ? 3 : mode == Mode::VaseLast ? 10 : 1;
    return (challenge->rounds + 1) % every == 0;
}
REPLACE(0x42D520, 0, Challenge_PresentIsDue, edx)

void Challenge_RoundPresent(Challenge* challenge, int column, int row) {
    if (!Challenge_PresentIsDue(challenge)) { Board_LevelWon(challenge->board); return; }
    const int drawn = RandomBelow(100);
    CoinKind kind = CoinKind::PrizeDiamond;
    if (drawn < 15) {
        Garden* garden = challenge->app->garden;
        const Player* player = garden->app->player;
        kind = player && player->finished > 0 && !ZenGarden_IsFull(garden->app->garden, true) ? CoinKind::PrizePresent : CoinKind::PrizeMoneyBag;
    } else if (drawn < 30) kind = ZenGarden_CanDropChocolate(challenge->app->garden) ? CoinKind::PrizeChocolate : CoinKind::PrizeMoneyBag;
    Board* board = challenge->board;
    const int x = Board_ColumnToPixelX(board, column, row), y = Board_ColumnToPixelY(board, column, row);
    Board_AddCoin(board, x + kHalfSquare, y + kHalfSquare, kind, kCoinFromPrize);
}
REPLACE_VOID(0x42D570, 4, Challenge_RoundPresent, ecx, eax, s0)

// A puzzle is solved: its prize falls here and all zombies die.
void Challenge_PuzzleDone(Challenge* challenge, int column, int row) {
    Board* board = challenge->board;
    if (!IsPlaying(*board)) return;
    App* app = challenge->app;
    const int x = Board_ColumnToPixelX(board, column, row) + kHalfSquare, y = Board_ColumnToPixelY(board, column, row) + kHalfSquare;
    CoinKind prize = CoinKind::PrizeMoneyBag;
    if (IsFirstAdventure(*app)) prize = CoinKind::PrizePacket;
    else if (app->mode != Mode::Adventure && !App_ModeWon(app, app->mode)) {
        constexpr int kTrophies = 48;
        const int missing = kTrophies - App_CountTrophies(app, 0) - App_CountTrophies(app, 1) - App_CountTrophies(app, 3);
        prize = missing == 1 ? CoinKind::PrizeGoldFlower : CoinKind::PrizeTrophy;
    }
    board->won = true;
    challenge->app->levelEnded = kLevelWon;
    PlaySound(challenge->app, kSoundCoin);
    Coin* coin = Board_AddCoin(challenge->board, x, y, prize, kCoinFromPrize);
    WholeFieldEffect(challenge->app);
    if (challenge->app->mode == Mode::Aquarium) { Coin_Collect(coin); return; }
    if (IsZombiePuzzle(*challenge->app)) return;
    for (Zombie& z : Each<Zombie>(challenge->board)) if (!z.gone && !IsDying(z)) Zombie_TakeDamage(&z, 0, 1800);
}
REPLACE_VOID(0x4285B0, 4, Challenge_PuzzleDone, s0, ecx, eax)

// Between two rounds: money and sun are collected, everything else but presents and prizes goes.
void Challenge_ClearForNextRound(Challenge* challenge) {
    PlaySample(challenge->app, g_soundBigWave);
    challenge->board->nextRoundIn = 0;
    challenge->board->meter = 0;
    for (Zombie& z : Each<Zombie>(challenge->board)) if (!IsOnlyShown(z)) Zombie_Remove(&z);
    for (Plant& p : Each<Plant>(challenge->board)) if (p.onBoard) Plant_Remove(&p);
    Board_DropPacketBack(challenge->board);
    for (Coin& c : Each<Coin>(challenge->board)) {
        constexpr int kToTheMiddle = 5;
        if (c.type == CoinKind::LyingPacket) { Coin_Remove(&c); continue; }
        const bool money = IsOneOf(c.type, CoinKind::Silver, CoinKind::Gold, CoinKind::Diamond) && c.way != kToTheMiddle;
        if (!money && !IsOneOf(c.type, CoinKind::Sun, CoinKind::SmallSun, CoinKind::LargeSun, CoinKind::Present, CoinKind::Chocolate, CoinKind::MoreGames, CoinKind::MorePuzzles, CoinKind::MoreSurvival)) continue;
        Coin_PlayPickUpSound(&c);
        Coin_Collect(&c);
    }
    for (GridItem& g : Each<GridItem>(challenge->board)) GridItem_Remove(&g);
    ++challenge->rounds;
    Board_EndAdvice(challenge->board);
    challenge->board->won = false;
    WholeFieldEffect(challenge->app);
}
REPLACE_VOID(0x42DA40, 0, Challenge_ClearForNextRound, edi)

// The round under way counts for the record of the two puzzles without end.
void Challenge_SaveRecord(Board* board) {
    if (HasRounds(board->app->mode)) KeepIfBetter(board, board->challenge->rounds + 1);
}
REPLACE_VOID(0x416880, 0, Challenge_SaveRecord, edx)

void Survival_SaveRecord(Board* board) {
    if (IsSurvival(board->app->mode)) KeepIfBetter(board, Board_FlagsDone(board));
}
REPLACE_VOID(0x416820, 0, Survival_SaveRecord, eax)

// Modes without ordinary waves, or where they do not run now.
bool Challenge_HoldsWaves(Challenge* challenge) {
    const App& app = *challenge->app;
    if (IsHammerLevel(app)) { Challenge_UpdateHammerZombies(challenge); return true; }
    if (IsBossLevel(app) || IsOneOf(app.mode, Mode::Unfinished, Mode::Garden, Mode::Tree, Mode::Aquarium)) return true;
    if (IsZombiePuzzle(app) || (app.board && app.mode == Mode::HiddenAnimals) || IsVaseLevel(app)) return true;
    constexpr int kFighting = 10;
    return app.mode == Mode::LastStand && challenge->state != kFighting;
}
REPLACE(0x42A0D0, 0, Challenge_HoldsWaves, esi)

// Last stand: the button that starts a round comes back when the player may build, and the clock of the fight.
void LastStand_UpdateButton(Challenge* challenge) {
    constexpr int kFighting = 10;
    if (challenge->board->nextRoundIn == 0 && challenge->state == 0 && challenge->board->startButton->hidden) {
        Button* button = challenge->board->startButton;
        button->hidden = false;
        button->disabled = false;
        const bool first = challenge->rounds == 0;
        {
            NamedText label(first ? names::standStart : names::standGoOn);
            CallVirtual(button, &StoneButtonTable::SetLabel, &label);
        }
        button = challenge->board->startButton;
        if (first) CallVirtual(button, &StoneButtonTable::Resize, 300, 559, 210, 46);
        else CallVirtual(button, &StoneButtonTable::Resize, 270, 559, 257, 46);
    }
    if (challenge->state == kFighting && challenge->app->state == AppState::Playing) ++challenge->stateTime;
}
REPLACE_VOID(0x430320, 0, LastStand_UpdateButton, esi)

// On to the next round of an endless level: packets are ready, things that take long come soon.
void Survival_NextRound(Challenge* challenge) {
    constexpr int kSoon = 200, kUntilChosen = 13;
    PlaySample(challenge->app, g_soundBigWave);
    challenge->state = 0;
    SeedBank_RefreshAll(challenge->board->bank);
    for (Plant& p : Each<Plant>(challenge->board))
        if (IsOneOf(p.state, PlantState::ChomperChews, PlantState::CannonEmpty, PlantState::MagnetPulls, PlantState::MagnetRests) && p.stateTime > kSoon) p.stateTime = kSoon;
    Text count, whole;
    Text_FormatCount(&count, Board_FlagsDone(challenge->board), names::flagsOne, names::flagsSeveral);
    {
        NamedText text(names::roundsDone);
        Text_ReplaceName(&whole, &text, names::flagsPlace, &count);
    }
    Message_Show(challenge->board->message, &whole, kUntilChosen);
    challenge->board->advice = -1;
    ++challenge->rounds;
    challenge->board->finished = false;
    Board_PrepareWaves(challenge->board);
    String_Free(&whole);
    String_Free(&count);
}
REPLACE_VOID(0x430460, 4, Survival_NextRound, s0)
}  // namespace pvzre
