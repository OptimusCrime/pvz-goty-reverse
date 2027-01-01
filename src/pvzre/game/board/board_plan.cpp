// The waves of a level are planned at its start and before every round (re/waves.md, re/levels.md, re/level_end.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_HasBelt(Board* board);
bool Board_IsBigWave(Board* board, int wave);
bool Board_CanAddGrave(Board* board, int column, int row);
bool Board_ShovelLesson(Intro* intro);
int Board_FlagsDone(Board* board);
int Board_WavesPerFlagRound(Board* board);
int Board_SeedSlotX(Board* board, int slot);
bool Board_UnlockAchievement(Board* board, int which);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
void Board_DropPacketBack(Board* board);
void Board_ClearWaveList(Board* board, bool hide);
void Board_SetAllowedZombies(Board* board, int level);
void Board_PlaceInWave(Board* board, ZombieKind type, int wave, WavePlan* plan);
void Board_PlaceMissingTypes(Board* board, int wave, WavePlan* plan);
ZombieKind Board_NewZombieOfLevel(Board* board);
ZombieKind Board_PickPlannedZombie(Board* board, int points, int wave, WavePlan* plan);
void WavePlan_Clear(WavePlan* plan);
void WavePlan_ClearCounts(WavePlan* plan);
void SeedBank_Refresh(Bank* bank);
GridItem* GridItemPool_Allocate(Pool<GridItem>* pool);

namespace {
constexpr int kMostInWave = 50;
constexpr ZombieKind kNobody = ZombieKind(-1);

bool HasFinished(const App& app) { return app.player && app.player->finished > 0; }
// The levels of the adventure that hand their plants out on a belt first.
bool IsFirstBelts(const App& app) { return app.board && app.mode == Mode::Adventure && IsOneOf(app.player->level, 10, 20, 30); }

int AdventureWaves(const App& app, int level) {
    if (IsHammerLevel(app)) return 8;
    const int index = level - 1 <= 0 ? 0 : level - 1 < 49 ? level - 1 : 49, waves = g_wavesOfLevel[index];
    if (!HasFinished(app) || IsFirstBelts(app)) return waves;
    return waves < 10 ? 20 : waves + 10;  // the second time there are more
}

int CountWaves(const App& app, int level) {
    const Mode mode = app.mode;
    if (mode == Mode::Adventure) return AdventureWaves(app, level);
    if (IsSurvival(mode)) return mode <= Mode::SurvivalNormalLast ? 10 : 20;
    if (mode == Mode::LastStand) return 10;
    if (IsOneOf(mode, Mode::Garden, Mode::Tree) || (app.board && mode == Mode::HiddenAnimals)) return 0;
    if (mode == Mode::Hammer) return 12;
    if (IsOneOf(mode, Mode::NutBowling, Mode::FogFree, Mode::Graves, Mode::HeavyShots, Mode::Gates, Mode::PlantHeads, Mode::StormyNight)) return 20;
    if (IsStormLevel(app) || IsSmallZombieLevel(app) || IsBungeeLevel(app) || (app.board && mode == Mode::NutsOnly)) return 30;
    return IsOneOf(mode, Mode::Columns, Mode::PlantHeads2, Mode::NutBowling2, Mode::Pogos) ? 30 : 40;
}

int WavePoints(Board& board, int wave) {
    const App& app = *board.app;
    const auto rounds = [&] { return board.challenge->rounds; };  // asked only in the modes that have rounds
    if (app.mode == Mode::LastStand) return ((Board_WavesPerFlagRound(&board) * rounds() + wave) * 2 + 20) / 5 + 1;
    if (IsSurvival(app.mode) && rounds() > 0) return (Board_WavesPerFlagRound(&board) * rounds() + wave) * 2 / 5 + 1;
    if (app.mode == Mode::Adventure && HasFinished(app) && board.level != 5) return wave * 2 / 5 + 1;
    return wave / 3 + 1;
}

int LevelFactor(const App& app) {
    if (app.mode == Mode::Columns) return 6;
    if (IsSmallZombieLevel(app) || IsNutLevel(app)) return 4;
    if (IsFirstBelts(app) || (IsStormLevel(app) && app.mode == Mode::Adventure)) return 3;
    if ((app.board && app.mode == Mode::NutsOnly) || IsBungeeLevel(app) || IsOneOf(app.mode, Mode::Gates, Mode::StormyNight)) return 2;
    return 1;
}

// The kind that is new in this level comes in the middle and at the end.
bool IsWaveOfNewKind(const Board& board, ZombieKind type, int wave, bool last) {
    if (type == ZombieKind::Yeti) return wave == board.waves / 2 && !board.app->yetiMet;
    if (IsOneOf(type, ZombieKind::Balloon, ZombieKind::Digger)) return wave == 6 || last;
    return wave == board.waves / 2 || last;
}

void PlaceMany(Board* board, ZombieKind type, int count, int wave, WavePlan* plan) {
    for (int i = 0; i < count; ++i) Board_PlaceInWave(board, type, wave, plan);
}

void PlanWave(Board* board, int wave, ZombieKind newKind, WavePlan* plan) {
    const App& app = *board->app;
    WavePlan_ClearCounts(plan);
    board->plan[wave][0] = kNobody;
    const bool big = Board_IsBigWave(board, wave), last = wave == board->waves - 1;
    if (big && IsBungeeLevel(app)) {
        PlaceMany(board, ZombieKind::Bungee, 5, wave, plan);
        if (!last) return;
    }
    plan->points = WavePoints(*board, wave);
    if (big) {
        const int before = plan->points < 8 ? plan->points : 8;
        plan->points = Whole(plan->points * 2.5_r);
        if (!IsOneOf(app.mode, Mode::PlantHeads, Mode::PlantHeads2)) {
            PlaceMany(board, ZombieKind::Ordinary, before, wave, plan);
            Board_PlaceInWave(board, ZombieKind::Flag, wave, plan);
        }
    }
    plan->points *= LevelFactor(app);
    if (!IsOneOf(newKind, kNobody, ZombieKind::DuckyTube) && IsWaveOfNewKind(*board, newKind, wave, last)) Board_PlaceInWave(board, newKind, wave, plan);
    if (last && board->level == 50) Board_PlaceInWave(board, ZombieKind::Giant, wave, plan);
    if (last && app.mode == Mode::Adventure) Board_PlaceMissingTypes(board, wave, plan);
    if (app.mode == Mode::Columns) {
        if (wave % 10 == 5) PlaceMany(board, ZombieKind::Ladder, 10, wave, plan);
        if (wave % 10 == 8) PlaceMany(board, ZombieKind::JackInTheBox, 10, wave, plan);
        if (wave == 19) PlaceMany(board, ZombieKind::Giant, 3, wave, plan);
        if (wave == 29) PlaceMany(board, ZombieKind::Giant, 5, wave, plan);
    }
    while (plan->points > 0 && plan->placed < kMostInWave) Board_PlaceInWave(board, Board_PickPlannedZombie(board, plan->points, wave, plan), wave, plan);
}
}  // namespace

void Board_PlanWaves(Board* board) {
    board->waves = CountWaves(*board->app, board->level);
    WavePlan plan;
    WavePlan_Clear(&plan);
    const ZombieKind newKind = Board_NewZombieOfLevel(board);
    for (int wave = 0; wave < board->waves; ++wave) PlanWave(board, wave, newKind, &plan);
}
REPLACE_VOID(0x40C7D0, 0, Board_PlanWaves, edi)

void Board_PrepareWaves(Board* board) {
    App& app = *board->app;
    for (int i = 0; i < 100; ++i) reinterpret_cast<bool*>(board->allowed)[i] = false;  // more than there are kinds
    if (app.mode == Mode::Adventure) Board_SetAllowedZombies(board, board->level);
    else Challenge_SetAllowedZombies(board->challenge);
    Board_PlanWaves(board);
    board->wavesStarted = board->wavesInRound = 0;
    app.yetiMet = false;
    board->nextWaveIn = IsFirstAdventure(app) && board->level == 2 ? 5000 : IsSurvival(app.mode) && board->challenge->rounds > 0 ? 600 : 1800;
    board->waveWait = board->nextWaveIn;
    board->waveHealth = board->waveStartedAt = board->meter = board->bigWaveIn = 0;
    board->won = false;
    board->hurryBelow = -1;
}
REPLACE_VOID(0x40E010, 0, Board_PrepareWaves, eax)

// Survival: new enemies, and the plants are chosen again.
void Board_NextRound(Board* board) {
    Board_DropPacketBack(board);
    Sound_PauseAll(board->app->sounds, true);
    Board_ClearWaveList(board, true);
    board->finished = false;
    Board_PrepareWaves(board);
    board->app->state = AppState::Intro;
    GameApp_ShowSeedChooser(board->app);
    Intro_Start(board->intro);
    SeedBank_Refresh(board->bank);
    for (int i = 0; i < 10; ++i) {
        Packet& packet = board->bank->packets[i];
        packet.place.x = Board_SeedSlotX(board, i);
        packet.type = PlantKind::None;
    }
    const App& app = *board->app;
    if (!IsStormLevel(app) && app.mode != Mode::StormyNight && board->scene == Scene::Fog) board->fogBlownFor = 2000;
    for (int& wave : board->rowLast) wave = -100;
}
REPLACE_VOID(0x40E1C0, 4, Board_NextRound, s0)

// Does the player choose the plants of this level?
bool Board_PlantsAreChosen(Board* board) {
    const App& app = *board->app;
    if (IsOneOf(app.mode, Mode::Rain, Mode::Advert, Mode::Credits, Mode::Garden, Mode::Tree, Mode::Unfinished, Mode::Beghouled, Mode::BeghouledTwist, Mode::Aquarium)) return false;
    if (IsHammerLevel(app) || IsVaseLevel(app) || Board_HasBelt(board) || IsZombiePuzzle(app)) return false;
    if (app.board && IsOneOf(app.mode, Mode::HiddenAnimals, Mode::SlotMachine)) return false;
    return !IsFirstAdventure(app) || board->level > 7;
}
REPLACE(0x40F180, 0, Board_PlantsAreChosen, edi)

void Board_BeginPlay(Board* board) {
    App* app = board->app;
    board->moneyShown = 0;
    *app->mowersLeft = 0;
    Challenge_InitLevel(board->challenge);
    app = board->app;
    if (IsEndlessSurvival(app->mode) && Board_FlagsDone(board) >= 20) Board_UnlockAchievement(board, 17);
    app = board->app;
    if (IsSurvival(app->mode) && board->challenge->rounds > 0) {
        Text name;  // the level saved before is over
        App_SavedLevelName(&name, app->player->number, app->mode);
        App_EraseFile(board->app, &name);
        String_Free(&name);
        Board_ClearWaveList(board, false);
        Sound_PauseAll(board->app->sounds, false);
    }
    app = board->app;
    if (IsOneOf(app->mode, Mode::Unfinished, Mode::Garden, Mode::Tree, Mode::Advert, Mode::Credits) || IsBossLevel(*app)) return;  // these start theirs later
    Music_PlayForLevel(app->music);
}
REPLACE_VOID(0x40F250, 0, Board_BeginPlay, eax)

// So many graves in the right part of the lawn; plants there are lost, but free squares are taken first.
void Board_ScatterGraves(Challenge* challenge, int count) {
    WeightedSquare squares[54];
    int found = 0;
    for (int column = 3; column < 9; ++column) {
        for (int row = 0; row < 6; ++row) {
            Board* board = challenge->board;
            if (!Board_CanAddGrave(board, column, row)) continue;
            bool taken = false;
            if (!IsNutLevel(*board->app) || Board_ShovelLesson(board->intro)) {
                PlantsOn on;
                Board_PlantsAt(&on, board, column, row);
                taken = on.under || on.around || on.over || on.plant;
            }
            squares[found++] = {column, row, taken ? 1 : 100000};
        }
    }
    if (count > found) count = found;
    for (; count > 0; --count) {
        WeightedSquare* square = WeightedPick_Grid(squares, found);
        for (Plant& p : Each<Plant>(challenge->board)) if (p.column == square->column && p.row == square->row) Plant_Remove(&p);
        GridItem* grave = GridItemPool_Allocate(&challenge->board->gridItems);
        grave->type = ItemKind::Grave;
        grave->count = -RandomBelow(50);
        grave->drawOrder = square->row * 10000 + 301003;
        grave->column = square->column;
        grave->row = square->row;
        square->weight = 0;
    }
}
REPLACE_VOID(0x429920, 8, Board_ScatterGraves, s0, s1)
}  // namespace pvzre
