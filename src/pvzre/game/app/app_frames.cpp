// One update of the program, a level begun or loaded, what is loaded for a player, the makers' jump to a level (re/app_life.md, re/board.md, re/screens.md).
#include "game/app/app_originals.h"

namespace pvzre {
void Board_FreeFinished(Board* board);
void Effects_FreeFinished(Effects* effects);
void Music_Update(Music* music);
void Music_Stop(Music* music);
void App_CheckLevelDone(App* app);
void Achievements_TakeFromService(Player* player);
void GameApp_ShowBoard(App* app);
bool Board_TryLoad(Board* board, const Text* name);
void App_RemoveBoard(App* app);
void GameApp_ShowContinueDialog(App* app);
Text* App_SavedLevelName(Text* result, int player, Mode mode);
int App_CountPreload(App* app);
bool App_HasSeed(App* app, PlantKind plant);
bool App_AdventureDone(App* app);
void Plant_PreloadReanim(PlantKind type);
void Zombie_PreloadReanim(ZombieKind type);
ORIGINAL(0x498620, void, Cloud_Read, (const Text* name, void* cloud), STACK(1) REG(edi, 0))
ORIGINAL(0x63BE00, void, Program_UpdateFrames, (App* app), REG(ecx, 0))
ORIGINAL(0x6A0B5D, int, Crt_ReadOne, (const char* letters, const char* pattern, int* number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0B5D, int, Crt_ReadTwo, (const char* letters, const char* pattern, int* first, int* second), STACK(3) STACK(2) STACK(1) STACK(0))

namespace {
inline bool& g_playsSlowly = *reinterpret_cast<bool*>(0x731C3A);  // the makers' keys: every fourth update, or twenty at once
inline bool& g_playsFast = *reinterpret_cast<bool*>(0x731C3B);
inline int& g_slowCount = *reinterpret_cast<int*>(0x731C54);
inline void* const g_clock = reinterpret_cast<void*>(0x6D508C);
inline void* (*&g_statisticsService)() = *reinterpret_cast<void* (**)()>(0x6D5480);
inline void* (*&g_storageService)() = *reinterpret_cast<void* (**)()>(0x6D548C);
inline void (*&g_runServiceCalls)() = *reinterpret_cast<void (**)()>(0x6D5488);
inline const char* const g_jumpWrong = reinterpret_cast<const char*>(0x6EDB58);
inline const char* const g_jumpHeading = reinterpret_cast<const char*>(0x6EDBA8);
inline const char* const g_jumpOk = reinterpret_cast<const char*>(0x6EDB54);
constexpr int kSlowEvery = 4, kFastRounds = 20, kProgress = 0x57C, kPieceOfProgress = 68, kLastMode = 72, kLevelsPerArea = 10;
constexpr int kJumpWrong = 36, kOkOnly = 4, kServiceAsked = 0x9E8;
constexpr PlantKind kMarigold = static_cast<PlantKind>(40);
constexpr int kPlantsLoaded = 53;

void DrawingCountsAnew(Board* board) {
    const int now = CallLibrary<int>(g_clock, 0);
    board->drawStarted = board->drawMeasured = now;
    board->drawCount = board->drawnTillThen = 1;
}
int RoundsNow() {
    if (g_playsSlowly) {
        if (++g_slowCount < kSlowEvery) return 0;
        g_slowCount = 0;
        return 1;
    }
    return g_playsFast ? kFastRounds : 1;
}
// Steam's achievements are asked for once, as soon as somebody is there to answer.
void AskService(App* app) {
    bool& asked = FieldAt<bool>(app, kServiceAsked);
    if (!asked) {
        void* const statistics = g_statisticsService();
        void* const achievements = g_achievementService();
        if (!statistics || !achievements) { asked = true; return; }
        if (!CallVirtual<bool>(statistics, 4)) return;
        asked = CallVirtual<bool>(achievements, 0);
    }
    g_runServiceCalls();
}
bool TitleGoesOn(App* app) { return app->title && FieldAt<int>(app->title, 0xC0) != 0; }  // a key was pressed there
bool Closes(App* app) { return FieldAt<bool>(app, 0x365) || FieldAt<bool>(app, 0x954); }
int& ProgressOf(App* app) { return FieldAt<int>(app, kProgress); }
void Early(App* app, std::initializer_list<int> kinds, int pieces) {
    for (const int kind : kinds) Reanim_EnsureLoaded(kind, 1);
    ProgressOf(app) += pieces * kPieceOfProgress;
}
}  // namespace

void App_UpdateFrame(App* app) {
    if (!FieldAt<bool>(app, 0x53E) || FieldAt<bool>(app, 0x53F)) {
        if (app->board) DrawingCountsAnew(app->board);
    }
    for (int round = RoundsNow(); round > 0; --round) {
        Board* const board = app->board;
        ++app->counter;
        if (board) Board_FreeFinished(board);
        Program_UpdateFrames(app);
        Music_Update(app->music);
        if (FieldAt<bool>(app, 0x56A) && app->effects) Effects_FreeFinished(app->effects);
        App_CheckLevelDone(app);
    }
    if (g_serviceRuns) AskService(app);
    Player* const player = app->player;
    if (player && !FieldAt<bool>(player, 0x6480)) Achievements_TakeFromService(player);
}
REPLACE_VOID(0x4577A0, 0, App_UpdateFrame, ecx)

// Goes on with the saved level if there is one, which is gone after that. From Steam's storage it is written to the disk first.
bool App_StartLevelOrLoad(App* app) {
    const int player = FieldAt<int>(app->player, 0x20);
    MadeText path;
    App_SavedLevelName(&path, player, app->mode);
    Music_Stop(app->music);
    MadeText name;
    Text_FormatNumbers(&name, "game%d_%d.dat", FieldAt<int>(app->player, 0x20), static_cast<int>(app->mode));
    App* const program = g_newRecordsApp;
    bool loaded;
    if (g_storageService() && CallVirtual<int>(g_storageService(), 0x10) > 0 && !FieldAt<bool>(program, 0xA14)) {
        Cloud_Read(&name, &FieldAt<char>(app, kServiceAsked));
        GameApp_ShowBoard(app);
        loaded = Board_TryLoad(app->board, &path);
        App_EraseFile(app, &path);
    } else {
        if (!App_FileExists(app, &path)) return false;
        GameApp_ShowBoard(app);
        loaded = Board_TryLoad(app->board, &path);
    }
    if (!loaded) { App_RemoveBoard(app); return false; }
    FieldAt<bool>(app, 0x921) = false;
    GameApp_ShowContinueDialog(app);
    return true;
}
REPLACE(0x454400, 4, App_StartLevelOrLoad, s0)

// The animations a player will need, while the title waits. A key there breaks it off, and the bar is full at once.
void App_PreloadForPlayer(App* app) {
    const int whole = App_CountPreload(app) + ProgressOf(app);
    if (TitleGoesOn(app)) { ProgressOf(app) = whole; return; }
    Early(app, {67, 94, 9}, 1);
    Early(app, {3, 22, 96}, 1);
    Early(app, {21}, 1);
    Early(app, {30}, 1);
    Early(app, {101}, 5);
    Early(app, {110}, 1);
    const auto counted = [&] {  // false: no more
        int& progress = ProgressOf(app);
        if (progress < whole) progress += kPieceOfProgress;
        if (TitleGoesOn(app)) { ProgressOf(app) = whole; return false; }
        return !Closes(app);
    };
    if (app->player) {
        for (int i = 0; i < kPlantsLoaded; ++i) {
            const PlantKind plant = static_cast<PlantKind>(i);
            const bool has = plant == kMarigold ? FieldAt<int>(app->player, 0x1EC) > 0 : App_HasSeed(app, plant);
            if (!has && !App_AdventureDone(app)) continue;
            Plant_PreloadReanim(plant);
            if (!counted()) return;
        }
        int number = 0;
        for (const ZombieRow& row : g_zombieRows) {
            const int kind = number++;
            if (!App_AdventureDone(app) && app->player->level < row.firstLevel) continue;
            if (kind == 25 || kind == 22 || kind == 23 || kind == 17 || kind == 12) continue;  // the last boss and others are loaded when they come
            Zombie_PreloadReanim(static_cast<ZombieKind>(kind));
            if (!counted()) return;
        }
    }
    if (ProgressOf(app) != whole) ProgressOf(app) = whole;
}
REPLACE_VOID(0x45AFE0, 0, App_PreloadForPlayer, ebx)

// "c" and a mode, or a level: 3-4 or 24, with "f" before it for the second time through.
bool App_FinishJumpDialog(void* dialog) {
    App*& app = FieldAt<App*>(dialog, 0x190);
    const char* const letters = Letters(&FieldAt<Text>(FieldAt<void*>(dialog, 0x194), 0xA4));
    int second;
    if (Crt_ReadOne(letters, "c%d", &second) == 1 || Crt_ReadOne(letters, "C%d", &second) == 1) {
        app->mode = static_cast<Mode>(second <= 0 ? 0 : second < kLastMode ? second : kLastMode);
        return true;
    }
    int area, level = -1;
    int finished = 0;
    const auto inArea = [&] { return level = area * kLevelsPerArea + second - kLevelsPerArea; };
    if (Crt_ReadTwo(letters, "f%d-%d", &area, &second) == 2 || Crt_ReadTwo(letters, "F%d-%d", &area, &second) == 2) { inArea(); finished = 1; }
    else if (Crt_ReadOne(letters, "f%d", &level) == 1 || Crt_ReadOne(letters, "F%d", &level) == 1) finished = 1;
    else if (Crt_ReadTwo(letters, "%d-%d", &area, &second) == 2) inArea();
    else Crt_ReadOne(letters, "%d", &level);
    if (level <= 0) {
        const OwnText foot(g_jumpOk), words(g_jumpWrong), heading(g_jumpHeading);
        CallVirtual<void*>(app, 0x120, kJumpWrong, 1, static_cast<const Text*>(&heading), static_cast<const Text*>(&words), static_cast<const Text*>(&foot), kOkOnly);
        return false;
    }
    app->mode = static_cast<Mode>(0);
    app->player->level = level;
    app->player->finished = finished;
    if (app->player) Player_Save(app->player);
    return true;
}
REPLACE(0x433990, 4, App_FinishJumpDialog, s0)
}  // namespace pvzre
