// Which enemies come, where and when (re/waves.md, re/board_life.md, re/levels.md, re/level_end.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"
#include "game/kinds.h"

namespace pvzre {
bool Zombie_AllowedInLevel(ZombieKind type, int level);

bool Board_IsPlainNight(Board* board);
bool Board_IsBigWave(Board* board, int wave);
bool Board_IsEnding(Board* board);
bool Board_HasBelt(Board* board);
bool Board_HasPool(Board* board);
bool Board_HasRoof(Board* board);
bool Board_AnyIce(Board* board);
bool Board_RowInUse(Board* board, int row);
bool Board_SurvivalGoalReached(Board* board);
GridItem* Board_FindRake(Board* board);
int Board_FlagsDone(Board* board);
int Board_WavesPerFlagRound(Board* board);
int Board_WaveHealth(Board* board, int wave);
void Board_ClearAdvice(int which, Board* board);
void Board_EndAdvice(Board* board);
void Board_ShowAdviceOnce(int which, Board* board, int style, Text* text);
Zombie* Board_AddZombie(Board* board, ZombieKind type, int row, int wave);

namespace {
constexpr int kKinds = 34, kMostInWave = 50, kPickAny = 10000;
constexpr int kRakeSet = 26, kRakeSprung = 27;
constexpr int kAdviceBigWave = 41, kAchievementYeti = 10;
const ZombieRow& RowOf(ZombieKind type) { return g_zombieRows[static_cast<int>(type)]; }
struct Squares { WeightedSquare list[54]; int count; };  // free places for what comes from above
int RowFor(Board* board, ZombieKind type);
}  // namespace

void WavePlan_ClearCounts(WavePlan* plan) {
    plan->placed = plan->points = 0;
    for (int& n : plan->counts) n = 0;
}
REPLACE_VOID(0x40C5D0, 0, WavePlan_ClearCounts, eax)
void WavePlan_Clear(WavePlan* plan) { *plan = {}; }
REPLACE_VOID(0x40C650, 0, WavePlan_Clear, eax)

void Board_PlaceInWave(Board* board, ZombieKind type, int wave, WavePlan* plan) {
    const int first = wave * kMostInWave;
    ZombieKind* all = board->plan[0];
    all[first + plan->placed] = type;
    ++plan->placed;
    if (plan->placed < kMostInWave) all[first + plan->placed] = ZombieKind(-1);
    plan->points -= RowOf(type).points;
    ++plan->counts[static_cast<int>(type)];
    ++plan->total[static_cast<int>(type)];
}
REPLACE_VOID(0x40C730, 0, Board_PlaceInWave, edi, esi, eax, ecx)

// The last wave of a level brings at least one of every kind the level has.
void Board_PlaceMissingTypes(Board* board, int wave, WavePlan* plan) {
    for (int i = 0; i < kKinds; ++i) {
        const ZombieKind type = static_cast<ZombieKind>(i);
        if (plan->counts[i] > 0 || type == ZombieKind::Yeti || !Zombie_AllowedInLevel(type, board->level)) continue;
        Board_PlaceInWave(board, type, wave, plan);
    }
}
REPLACE_VOID(0x40C780, 8, Board_PlaceMissingTypes, eax, s0, s1)

void Board_SetAllowedZombies(Board* board, int level) {
    const App& app = *board->app;
    // The bowling level of the first adventure is an ordinary one here.
    if (IsHammerLevel(app) || (IsNutLevel(app) && !IsFirstAdventure(app))) return Challenge_SetAllowedZombies(board->challenge);
    for (int i = 0; i < kKinds; ++i) board->allowed[i] = Zombie_AllowedInLevel(static_cast<ZombieKind>(i), level);
}
REPLACE_VOID(0x40DF70, 0, Board_SetAllowedZombies, edi, edx)

// The kind that is met for the first time in this level.
ZombieKind Board_NewZombieOfLevel(Board* board) {
    if (board->app->mode != Mode::Adventure || board->level == 1) return ZombieKind(-1);
    const Player* player = board->app->player;
    for (int i = 0; i < kKinds; ++i) {
        const ZombieKind type = static_cast<ZombieKind>(i);
        if (type == ZombieKind::Yeti) {  // from the second adventure on
            if (!player || player->finished <= 0) continue;
            if (player->finished < 2 && player->level < RowOf(type).firstLevel) continue;
        }
        if (RowOf(type).firstLevel == board->level) return type;
    }
    return ZombieKind(-1);
}
REPLACE(0x410C70, 0, Board_NewZombieOfLevel, eax)

// What climbs out of a grave: ordinary ones, cones, and by night in the front yard only those.
ZombieKind Board_PickGraveZombie(Board* board) {
    Weighted list[3] = {{0, RowOf(ZombieKind::Ordinary).weight}, {2, RowOf(ZombieKind::Cone).weight}, {4, RowOf(ZombieKind::Bucket).weight}};
    const int count = Board_IsPlainNight(board) ? 2 : 3;
    for (int i = 0; i < count; ++i) {
        const ZombieKind type = static_cast<ZombieKind>(list[i].value);
        const ZombieRow& row = RowOf(type);
        const bool tooEarly = IsFirstAdventure(*board->app) && board->level < row.firstLevel;
        const bool notHere = !board->allowed[static_cast<int>(type)] && type != ZombieKind::Ordinary;
        list[i].weight = tooEarly || notHere ? 0 : row.weight;
    }
    return static_cast<ZombieKind>(WeightedPick(list, count)->value);
}
REPLACE(0x410CF0, 0, Board_PickGraveZombie, eax)

namespace {
// Endless survival gets harder with the flags; elsewhere a kind has its first wave and its price.
bool CanPick(Board* board, ZombieKind type, int points, int wave) {
    const Mode mode = board->app->mode;
    if (type == ZombieKind::Bungee && IsEndlessSurvival(mode)) return Board_IsBigWave(board, wave);
    if (IsOneOf(mode, Mode::Pogos, Mode::IceAge, Mode::FogFree)) return true;
    int first = RowOf(type).firstWave;
    if (IsEndlessSurvival(mode)) {
        first -= Curve_WholeNumber(18, 50, Board_FlagsDone(board), 0, 15, 1);
        if (first < 1) first = 1;
    }
    return wave + 1 >= first && points >= RowOf(type).points;
}
// The weight in a survival level after so many flags; -1 when there are enough of this kind.
int SurvivalWeight(Board* board, ZombieKind type, int wave, const WavePlan& plan) {
    const int flags = Board_FlagsDone(board), weight = RowOf(type).weight, kind = static_cast<int>(type);
    if (IsOneOf(type, ZombieKind::Giant, ZombieKind::IceMachine)) return plan.counts[kind] >= Curve_WholeNumber(10, 50, flags, 2, 50, 1) ? -1 : weight;
    if (type == ZombieKind::RedEyedGiant) {
        if (Board_IsBigWave(board, wave)) return plan.counts[kind] >= Curve_WholeNumber(14, 100, flags, 1, 50, 1) ? -1 : weight;
        return plan.total[kind] >= Curve_WholeNumber(10, 110, flags, 1, 50, 1) ? -1 : 1000;
    }
    if (type == ZombieKind::Ordinary) return Curve_WholeNumber(10, 50, flags, weight, weight / 10, 1);
    if (type == ZombieKind::Cone) return Curve_WholeNumber(10, 50, flags, weight, weight / 4, 1);
    return weight;
}
}  // namespace

ZombieKind Board_PickPlannedZombie(Board* board, int points, int wave, WavePlan* plan) {
    Weighted list[kKinds];
    int count = 0;
    for (int i = 0; i < kKinds; ++i) {
        const ZombieKind type = static_cast<ZombieKind>(i);
        if (!board->allowed[i] || !CanPick(board, type, points, wave)) continue;
        const int weight = IsSurvival(board->app->mode) ? SurvivalWeight(board, type, wave, *plan) : RowOf(type).weight;
        if (IsSurvival(board->app->mode) && weight == -1) continue;
        list[count++] = {static_cast<std::uintptr_t>(i), weight};
    }
    return static_cast<ZombieKind>(WeightedPick(list, count)->value);
}
REPLACE(0x410DE0, 16, Board_PickPlannedZombie, s0, s1, s2, s3)

// May this kind come in this row now?
bool Board_RowAllowed(Board* board, int row, ZombieKind type) {
    if (row < 0 || row > 5) return false;
    const Mode mode = board->app->mode;
    const RowKind kind = board->rowKinds[row];
    if (kind == RowKind::Bare && (mode != Mode::Bobsled || row > 4 || board->wavesStarted < 5)) return false;
    if (kind == RowKind::Water && !Zombie_FitsWaterRow(type)) return false;
    if (kind == RowKind::High && IsOneOf(type, ZombieKind::IceMachine, ZombieKind::BobsledTeam)) return false;
    int wave = board->wavesStarted;
    if (mode == Mode::LastStand) wave += board->challenge->rounds * Board_WavesPerFlagRound(board);
    const bool swimmer = IsOneOf(type, ZombieKind::Snorkel, ZombieKind::DolphinRider);
    if (kind == RowKind::Water ? wave < 5 && !swimmer : swimmer) return false;
    if (type == ZombieKind::BobsledTeam && board->iceTime[row] == 0) return false;
    if (row == 0 && !IsEndlessSurvival(mode) && IsOneOf(type, ZombieKind::Giant, ZombieKind::RedEyedGiant)) return false;
    if (type != ZombieKind::Dancer || Board_HasPool(board)) return true;
    return Board_RowInUse(board, row - 1) && Board_RowInUse(board, row + 1);  // its helpers need them
}
REPLACE(0x411000, 8, Board_RowAllowed, esi, s0, s1)

namespace {
// Rows that had an enemy just now are unlikely, except in the last wave.
float RowWeight(Board* board, int row, ZombieKind type) {
    if (!Board_RowAllowed(board, row, type)) return 0;
    const Mode mode = board->app->mode;
    if (mode == Mode::Gates) return Portal_RowWeight(board->challenge, row);
    if (mode == Mode::StormyNight && board->wavesStarted <= 3 && row == 5) return 0;
    if (WavesGoOn(*board->app) && board->wavesStarted == board->waves - 1) return 1;
    const int since = board->wavesStarted - board->rowLast[row];
    return since <= 1 ? 0.01f : since <= 2 ? 0.5f : 1.0f;
}
}  // namespace

int Board_PickRow(Board* board, ZombieKind type) {
    GridItem* rake = Board_FindRake(board);
    if (rake && rake->look == kRakeSet && Board_RowAllowed(board, rake->row, type)) {  // the first one steps on it
        rake->look = kRakeSprung;
        WeightedRow_Taken(board->rowPicks, rake->row);
        return rake->row;
    }
    for (int row = 0; row < 6; ++row) board->rowPicks[row].weight = RowWeight(board, row, type);
    return WeightedRow_Pick(board->rowPicks);
}
REPLACE(0x411130, 4, Board_PickRow, eax, s0)

// A new enemy, unless the pool is as good as full. A bobsled team is four.
Zombie* Board_AddZombie(Board* board, ZombieKind type, int row, int wave) {
    Pool<Zombie>& pool = board->zombies;
    if (pool.live >= pool.capacity - 1) return nullptr;
    if (type == ZombieKind::Yeti && board->app->mode == Mode::Adventure && board->level == 40 && wave >= 0) {
        const int which = kAchievementYeti;
        const bool show = true;
        Achievements_Unlock(&which, board->app, &show);
    }
    const bool otherFace = RandomBelow(5) == 0;
    Zombie* zombie = ZombiePool_Allocate(&pool);
    Zombie_Initialise(zombie, row, type, otherFace, nullptr, wave);
    if (type != ZombieKind::BobsledTeam || IsOnlyShown(*zombie)) return zombie;
    Zombie* team[3];
    for (Zombie*& z : team) z = ZombiePool_Allocate(&pool);
    for (Zombie* z : team) Zombie_Initialise(z, row, ZombieKind::BobsledTeam, false, zombie, wave);
    return zombie;
}
REPLACE(0x411290, 8, Board_AddZombie, eax, s0, s1, ebx)

namespace {
int RowFor(Board* board, ZombieKind type) { return type == ZombieKind::Boss ? 0 : Board_PickRow(board, type); }
Zombie* AddInAnyRow(Board* board, ZombieKind type) {
    const int row = RowFor(board, type);
    return Board_AddZombie(board, type, row, board->wavesStarted);
}
}  // namespace

void Board_SpawnFromWater(Board* board) {
    if (board->poolFrozen > 0) return;
    const int count = IsOneOf(board->level, 21, 22, 31, 32) ? 2 : 3;
    WeightedSquare list[8];
    int n = 0;
    for (int column = 5; column < 9; ++column) for (int row = 2; row <= 3; ++row) list[n++] = {column, row, kPickAny};
    for (int i = 0; i < count; ++i) {
        WeightedSquare* square = WeightedPick_Grid(list, n);
        square->weight = 0;
        Zombie* zombie = Board_AddZombie(board, Board_PickGraveZombie(board), square->row, board->wavesStarted);
        if (!zombie) return;
        Zombie_RiseFromGrave(zombie, square->column, square->row);
    }
}
REPLACE_VOID(0x415E30, 4, Board_SpawnFromWater, s0)

// The squares a bungee can come down on.
void Board_ListSquares(Squares* squares) {
    squares->count = 0;
    for (int column = 4; column < 9; ++column) for (int row = 0; row < 5; ++row) squares->list[squares->count++] = {column, row, kPickAny};
}
REPLACE_VOID(0x415FA0, 0, Board_ListSquares, eax)

// A bungee that sets down another enemy.
void Board_SpawnBungees(Squares* squares, Board* board, ZombieKind type) {
    WeightedSquare* square = WeightedPick_Grid(squares->list, squares->count);
    square->weight = 1;
    const int row = Board_PickRow(board, ZombieKind::Bungee);
    Zombie* bungee = Board_AddZombie(board, ZombieKind::Bungee, row, board->wavesStarted);
    Zombie* carried = AddInAnyRow(board, type);
    Zombie_BungeeCarry(bungee, square->column, square->row, carried);
}
REPLACE_VOID(0x416070, 8, Board_SpawnBungees, eax, s0, s1)

void Board_SpawnFromAir(Board* board) {
    if (board->poolFrozen > 0) return;
    const int count = IsOneOf(board->level, 41, 42) ? 2 : 3;
    Squares squares;
    Board_ListSquares(&squares);
    for (int i = 0; i < count; ++i) Board_SpawnBungees(&squares, board, Board_PickGraveZombie(board));
}
REPLACE_VOID(0x416140, 0, Board_SpawnFromAir, ebx)

// The surprise of the last wave: from the graves, out of the pool or from the air.
void Board_SpawnHidden(Board* board) {
    if (IsOneOf(board->app->mode, Mode::PlantHeads, Mode::PlantHeads2)) return;
    if (Board_HasRoof(board)) Board_SpawnFromAir(board);
    else if (Board_HasPool(board)) return Board_SpawnFromWater(board);
    for (GridItem& grave : Each<GridItem>(board)) {
        if (grave.type != ItemKind::Grave || grave.count < 100) continue;
        if (board->app->mode == Mode::Graves && RandomBelow(board->waves) > board->wavesStarted) continue;
        Zombie* zombie = AddInAnyRow(board, Board_PickGraveZombie(board));
        if (!zombie) return;
        Zombie_RiseFromGrave(zombie, grave.column, grave.row);
    }
}
REPLACE_VOID(0x4161F0, 0, Board_SpawnHidden, edi)

void Board_StartWave(Board* board) {
    Challenge_WaveStarted(board->challenge);
    const bool fromAir = IsBungeeLevel(*board->app);
    Squares squares;
    if (fromAir) Board_ListSquares(&squares);
    for (int i = 0; i < kMostInWave; ++i) {
        const ZombieKind type = board->plan[0][board->wavesStarted * kMostInWave + i];
        if (type == ZombieKind(-1)) break;
        if (fromAir && !IsOneOf(type, ZombieKind::Bungee, ZombieKind::IceMachine)) Board_SpawnBungees(&squares, board, type);
        else if (!fromAir && type == ZombieKind::BobsledTeam && !Board_AnyIce(board)) for (int n = 0; n < 4; ++n) AddInAnyRow(board, ZombieKind::Ordinary);
        else AddInAnyRow(board, type);
    }
    if (board->wavesStarted == board->waves - 1 && !WavesGoOn(*board->app)) board->hiddenIn = 200;
    if (Board_IsBigWave(board, board->wavesStarted)) board->flagRises = 100;
    ++board->wavesInRound;
    ++board->wavesStarted;
}
REPLACE_VOID(0x416400, 0, Board_StartWave, edi)

void Board_WaveSounds(Board* board) {
    App& app = *board->app;
    const bool lastWave = board->wavesStarted + 1 == board->waves;
    if (lastWave && (!IsSurvival(app.mode) || Board_SurvivalGoalReached(board)) && app.mode != Mode::LastStand && !WavesGoOn(app)) {
        App_AddReanim(&app, 0, 30, 800000, 3);
        board->lastWaveSign = 60;
    }
    if (board->wavesStarted == 0) return PlaySample(&app, g_soundFirstWave);
    if (IsHammerLevel(app) ? board->wavesStarted == board->waves - 1 : Board_IsBigWave(board, board->wavesStarted)) PlaySample(&app, g_soundSiren);
}
REPLACE_VOID(0x4170F0, 0, Board_WaveSounds, eax)

namespace {
// The seconds between the words "a huge wave" and the wave. True when the clock of the waves runs on.
bool CountToBigWave(Board& board) {
    const int left = --board.bigWaveIn;
    if (left == 0) {
        Board_ClearAdvice(kAdviceBigWave, &board);
        Board_WaveSounds(&board);
        board.nextWaveIn = 1;
        return true;
    }
    if (left == 725) {
        PlaySample(board.app, g_soundBigWave);
        return true;
    }
    Music* music = board.app->music;  // the drums start with the wave, by tune
    if (IsOneOf(music->tune, 1, 3, 4, 5) ? left == 400 : music->tune == 2 && left == 700) Music_StartBurst(music);
    return false;
}

void AnnounceBigWave(Board& board) {
    Board_EndAdvice(&board);
    Text text;
    String_FromC(&text, g_textBigWave);
    Board_ShowAdviceOnce(kAdviceBigWave, &board, 15, &text);
    String_Free(&text);
    board.bigWaveIn = 750;
}

// How long until the next wave, and how weak this one must be for it to come early.
void SetNextWave(Board& board) {
    const App& app = *board.app;
    board.waveHealth = Board_WaveHealth(&board, board.wavesStarted - 1);
    const bool noPauses = IsNutLevel(app) || app.mode == Mode::LastStand;
    if (board.wavesStarted == board.waves && IsSurvival(app.mode)) {
        board.hurryBelow = 0;
        board.nextWaveIn = 5500;
    } else if (Board_IsBigWave(&board, board.wavesStarted) && !noPauses) {
        board.hurryBelow = 0;
        board.nextWaveIn = 4500;
    } else {
        board.hurryBelow = Whole(static_cast<double>(Random_Between(0.5f, 0.65f)) * board.waveHealth);
        const bool fast = IsSmallZombieLevel(app) || IsOneOf(app.mode, Mode::Columns, Mode::LastStand);
        board.nextWaveIn = fast ? 750 : RandomBelow(600) + 2500;
    }
    board.waveWait = board.nextWaveIn;
}
}  // namespace

void Board_UpdateWaves(Board* board) {
    App& app = *board->app;
    if (IsOneOf(app.mode, Mode::Advert, Mode::Credits)) return;
    if (board->lastWaveSign > 0 && --board->lastWaveSign == 0) PlaySample(&app, g_soundLastWave);
    if (IsOneOf(board->lesson, Lesson::TakePacket, Lesson::PlantIt, Lesson::FirstStands, Lesson::SlotsStart) || Board_IsEnding(board)) return;
    if (board->hiddenIn > 0 && --board->hiddenIn == 0) Board_SpawnHidden(board);
    if (board->bigWaveIn != 0 && !CountToBigWave(*board)) return;
    if (Challenge_HoldsWaves(board->challenge)) return;
    const bool allCame = board->wavesStarted == board->waves, survival = IsSurvival(app.mode);
    if (allCame && (Board_SurvivalGoalReached(board) || app.mode == Mode::LastStand || (!survival && !WavesGoOn(app)))) return;
    --board->nextWaveIn;
    if (allCame && survival) {
        if (board->nextWaveIn == 0) Board_LevelWon(board);
        return;
    }
    const int passed = board->waveWait - board->nextWaveIn;
    if (board->nextWaveIn > 200 && passed > 400 && Board_WaveHealth(board, board->wavesStarted - 1) <= board->hurryBelow) board->nextWaveIn = 200;
    if (board->nextWaveIn == 5) {
        if (Board_IsBigWave(board, board->wavesStarted)) return AnnounceBigWave(*board);
        Board_WaveSounds(board);
    }
    if (board->nextWaveIn != 0) return;
    Board_StartWave(board);
    SetNextWave(*board);
}
REPLACE_VOID(0x4171F0, 0, Board_UpdateWaves, ecx)

// By day a sun falls every now and then, more and more seldom.
void Board_UpdateFallingSun(Board* board) {
    const App& app = *board->app;
    if (IsOneOf(board->scene, Scene::Night, Scene::Fog, Scene::RoofNight, Scene::MushroomGarden, Scene::Aquarium) || Board_IsEnding(board)) return;
    if (IsOneOf(app.mode, Mode::Rain, Mode::Unfinished, Mode::Advert, Mode::Credits, Mode::Aquarium, Mode::Garden, Mode::Tree, Mode::LastStand)) return;
    if (IsZombiePuzzle(app) || IsVaseLevel(app) || (app.board && app.mode == Mode::HiddenAnimals) || Board_HasBelt(board)) return;
    if (board->lesson == Lesson::SlotsStart || (IsOneOf(board->lesson, Lesson::TakePacket, Lesson::PlantIt) && board->plants.live == 0)) return;
    if (--board->sunIn != 0) return;
    const int x = RandomBelow(550) + 100;
    ++board->sunsFallen;
    const int wait = board->sunsFallen * 10 + 425;
    board->sunIn = RandomBelow(275) + (wait > 950 ? 950 : wait);
    Board_AddCoin(board, x, 60, app.mode == Mode::BigSun ? CoinKind::LargeSun : CoinKind::Sun, 0);
}
REPLACE_VOID(0x416F60, 0, Board_UpdateFallingSun, esi)
}  // namespace pvzre
