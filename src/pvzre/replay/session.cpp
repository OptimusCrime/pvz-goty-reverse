// See session.h.
#include "replay/session.h"
#include "game_data.h"

#include <windows.h>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include "replay/clock.h"
#include "replay/draws.h"
#include "replay/hook.h"
#include "replay/made_player.h"
#include "replay/moves.h"
#include "replay/play_start.h"
#include "replay/progress.h"
#include "replay/seams.h"
#include "replay/sounds.h"
#include "replay/trace.h"
#include "replay/turns.h"
#include "replay/world.h"

namespace pvzre {
namespace {
constexpr DWORD kPatience = 60000;  // ms that one thread waits for the other

SessionPlace g_place;
std::wstring Beside(const wchar_t* name) { return g_place.folder + L"\\" + name; }
FILE* Open(const wchar_t* name, const wchar_t* mode) {
    FILE* file = nullptr;
    return _wfopen_s(&file, Beside(name).c_str(), mode) ? nullptr : file;
}

// ---- Checksums of every update
FILE* g_trace = nullptr;
FILE* g_look = nullptr;
bool g_fast = false, g_made = false;
bool g_follows = false;  // a recording is played back with its notes
void(__thiscall* g_updateFrame)(App*) = reinterpret_cast<void(__thiscall*)(App*)>(0x4577A0);

// The original's own factor for the speed of playing back (its keys + and -), and no waiting for the screen. Only once loading is over.
void HurryUp(unsigned char* app) {
    constexpr int kLoadingDone = 0x56B, kSpeed = 0x4F0, kWaitForScreen = 0x664;
    constexpr double kFactor = 20;
    if (!g_fast || !app[kLoadingDone]) return;
    *reinterpret_cast<double*>(app + kSpeed) = kFactor;
    app[kWaitForScreen] = 0;
}

// The whole record of the level, raw, to see which field differs in two runs.
struct Range {
    unsigned from = 1, to = 0;
    bool Has(unsigned update) const { return update >= from && update <= to; }
};
const Range& WantedRange() {
    static const Range wanted = [] {
        Range range;
        if (FILE* const file = Open(L"pvzre.range", L"r")) {
            if (fscanf_s(file, "%u %u", &range.from, &range.to) != 2) range.to = 0;
            fclose(file);
        }
        return range;
    }();
    return wanted;
}
void WriteBoard(const App* app, unsigned update) {
    constexpr unsigned kModeBytes = 0x100;
    if (!WantedRange().Has(update)) return;
    FILE* const file = Open(L"pvzre.board", L"ab");
    if (!file) return;
    static const char none[kModeBytes] = {};
    fwrite(&update, sizeof update, 1, file);
    fwrite(app->board, sizeof *app->board, 1, file);
    fwrite(app->board->challenge ? static_cast<const void*>(app->board->challenge) : none, kModeBytes, 1, file);
    fclose(file);
}
// Update, the level, its mode's part, then zombies, plants, mowers: number, size of one, all of them. Now and then, and always in the range.
template <class Records> void WritePool(const Records& records) {
    const std::uint32_t head[] = {records.used, sizeof records.block[0]};
    fwrite(head, sizeof head, 1, g_look);
    fwrite(records.block, sizeof records.block[0], records.used, g_look);
}
void WriteLook(const App* app, unsigned update) {
    constexpr unsigned kEvery = 300;
    if (!app->board->challenge || (update % kEvery != 0 && !WantedRange().Has(update))) return;
    fwrite(&update, sizeof update, 1, g_look);
    fwrite(app->board, sizeof(Board), 1, g_look);
    fwrite(app->board->challenge, sizeof(Challenge), 1, g_look);
    WritePool(app->board->zombies);
    WritePool(app->board->plants);
    WritePool(app->board->mowers);
    fflush(g_look);
}

// Direct3D leaves the main thread calculating with 24 binary digits, and so the recordings were made. On a desktop nobody sees there is no Direct3D: the numbers would end differently.
void CalculateAsWithDirect3D() {
    unsigned was;
    _controlfp_s(&was, _PC_24, _MCW_PC);
}

void __fastcall TracedUpdateFrame(App* app) {
    constexpr unsigned kFewUpdates = 500, kLostAtMost = 100;  // a crash loses a second at most
    Clock_BeforeUpdate(app);
    Progress_BeforeUpdate(app);
    Draws_BeforeUpdate(app);
    HurryUp(reinterpret_cast<unsigned char*>(app));
    if (g_follows) CalculateAsWithDirect3D();
    if (g_made) MadePlayer_Update(app);
    g_updateFrame(app);
    const TraceRow row = TraceNow(app);
    fwrite(&row, sizeof row, 1, g_trace);
    if (g_everyFewUpdates && row.update % kFewUpdates == 0) g_everyFewUpdates();
    if (g_look && app->board) {
        WriteBoard(app, row.update);
        WriteLook(app, row.update);
    }
    if (row.update % kLostAtMost == 0) fflush(g_trace);
}

// ---- The recording is loaded once, before the game's start; when the game asks for it itself, only the start of the random numbers is set again.
struct ErrorText { char letters[16] = {}; std::uint32_t head = 0, length = 0, room = 15; };  // room for the game's text record
bool(__thiscall* g_readDemo)(unsigned char*, void*) = reinterpret_cast<bool(__thiscall*)(unsigned char*, void*)>(kReadDemoAt);
bool g_demoLoaded = false;
std::uint32_t g_demoSeed = 0;
std::uint32_t& SeedOf(unsigned char* app) { return *reinterpret_cast<std::uint32_t*>(app + 8); }
bool __fastcall ReadDemoOnce(unsigned char* app, void*, void* error) {
    if (!g_demoLoaded) return g_readDemo(app, error);
    SeedOf(app) = g_demoSeed;
    reinterpret_cast<void(__cdecl*)(std::uint32_t)>(kSeedAt)(g_demoSeed);
    return true;
}

// ---- Main thread and loading thread take turns with the recording (turns.h).
PrepareCommand g_prepare = reinterpret_cast<PrepareCommand>(kPrepareAt);
ProcessDemo g_player = reinterpret_cast<ProcessDemo>(kPlayerAt);
DWORD g_mainThread = 0;
volatile bool g_playing = false;
void __fastcall PlayerInTurn(Player* app) { Turns_Player(app, g_player, g_prepare); }

// Looking at the messages without taking one keeps Windows from calling the game dead.
bool __cdecl WaitForLoading() {
    static const ULONGLONG first = GetTickCount64();
    static bool said = false;
    MSG message;
    PeekMessageW(&message, nullptr, 0, 0, PM_NOREMOVE);
    Sleep(1);
    if (GetTickCount64() - first < kPatience) return true;
    if (!said) g_place.log("play: the loading thread was not through within a minute");
    said = true;
    return false;
}
void __cdecl OrdinaryPriority() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
    g_place.log("play: loading completed");
}
// For finding where the game and its recording part: every entry that is taken by a question of the game, and who asked (tools/crash.py names the places).
bool g_logsEntries = false;
void LogEntry(Player* app) {
    constexpr int kUpdates = 0x4E4, kKind = 0x5F8, kReadAt = 0x5DC, kFrames = 12;
    const auto* const at = reinterpret_cast<const char*>(app);
    const auto number = [at](int place) { return *reinterpret_cast<const int*>(at + place); };
    void* callers[kFrames];
    const int count = RtlCaptureStackBackTrace(1, kFrames, callers, nullptr);
    const auto ours = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(L"pvz_game.dll"));
    char text[16 * kFrames] = {};
    for (int i = 0; i < count; ++i) std::snprintf(text + std::strlen(text), sizeof text - std::strlen(text), " %zX", reinterpret_cast<std::uintptr_t>(callers[i]) - ours);
    g_place.log("entry: update %d, kind %d, bit %d; stack%s", number(kUpdates), number(kKind), number(kReadAt), text);
}
bool __fastcall PrepareInTurn(Player* app, void*, bool required) {
    constexpr int kUpdates = 0x4E4;
    if (!required) return Turns_NextForPlayer(app, g_prepare, WaitForLoading, OrdinaryPriority);
    if (g_demoLoaded && g_playing && GetCurrentThreadId() != g_mainThread) {
        const ULONGLONG from = GetTickCount64();
        while (!Turns_LoadingMayTake(app) && GetTickCount64() - from < kPatience) Sleep(1);
        const bool given = GetTickCount64() - from < kPatience;
        g_place.log("play: update %d, the loading thread reads its entry%s", *reinterpret_cast<int*>(reinterpret_cast<char*>(app) + kUpdates), given ? "" : " without having been offered one");
    }
    if (GetCurrentThreadId() == g_mainThread) Turns_GameAsks(app);
    const bool prepared = g_prepare(app, true);
    if (g_logsEntries) LogEntry(app);
    return prepared;
}

void FollowNotes() {
    const int pictures = Draws_Follow(Beside(L"pvzre.draws"));
    const bool clock = Clock_Follow(Beside(L"pvzre.clock"));
    Progress_Follow(Beside(L"pvzre.progress"));
    const int ends = Sounds_Follow(Beside(L"pvzre.sounds"));
    g_place.log(clock ? "play: the recorded time of day" : "play: no time of day recorded, so some fixed one");
    if (ends < 0) g_place.log("play: no list of sounds, so each ends after a fixed time");
    else g_place.log("play: %d ends of sounds as recorded", ends);
    if (pictures < 0) g_place.log("play: no list of pictures, so one after every update");
    else g_place.log("play: %d pictures as recorded", pictures);
}
// A cloud and a data folder of its own: nobody's saves are read or changed.
bool EnterOwnWorld() {
    char data[MAX_PATH];
    WideCharToMultiByte(CP_ACP, 0, Beside(L"pvzre.play\\").c_str(), -1, data, MAX_PATH, nullptr, nullptr);
    const int files = World_Enter(Beside(L"pvzre.cloud"), data);
    if (files < 0) {
        g_place.log("play: Steam's cloud can not be kept out, so the game is ended");
        return false;
    }
    g_place.log("play: a cloud of its own with %d files, a data folder of its own", files);
    World_Attach();
    return true;
}
bool BeginMadePlayer() {
    if (!MadePlayer_Read(Beside(L"pvzre.made"))) {
        g_place.log("made: what shall be played?");
        return false;
    }
    if (!MadePlayer_Registry()) {
        g_place.log("made: the registry can not be kept out, so the game is ended");
        return false;
    }
    return true;
}
template <class Function, class Ours> void HookIn(Function*& original, Ours* ours) { Hook(reinterpret_cast<void**>(&original), reinterpret_cast<void*>(ours)); }
}  // namespace

Words Session_ReadWords(const std::wstring& path) {
    Words words;
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"rb") || !file) return words;
    char word[128];
    while (fscanf_s(file, "%127s", word, static_cast<unsigned>(sizeof word)) == 1) words.insert(word);
    fclose(file);
    return words;
}

bool Session_Begin(const SessionPlace& place, const Words& words) {
    g_place = place;
    const bool play = words.count("play") != 0;
    g_made = !play && words.count("made") != 0;
    g_fast = (play || g_made) && words.count("fast") != 0;
    if (words.count("trace")) g_trace = Open(L"pvzre.trace", L"wb");
    if (words.count("look")) g_look = Open(L"pvzre.look", L"wb");
    if (g_trace) HookIn(g_updateFrame, TracedUpdateFrame);
    g_logsEntries = play && words.count("entries") != 0;
    if (play || g_trace) ClearNewMemory();
    if (g_made && !BeginMadePlayer()) return false;

    const bool follow = play && !words.count("again");
    g_follows = follow;
    if (follow) FollowNotes();
    else if (play) g_place.log("play: noted anew");
    if (!follow && g_trace) Clock_Note(Beside(L"pvzre.began"));
    if (follow || (g_trace && Draws_Note(Beside(L"pvzre.drawn")))) Draws_Attach();
    if (!play && g_trace && !Moves_Attach()) g_place.log("mouse moves are handed on as always");
    if (follow || (g_trace && Progress_Note(Beside(L"pvzre.loading")))) Progress_Attach();
    if (follow || (g_trace && Sounds_Note(Beside(L"pvzre.heard")))) Sounds_Attach();
    const bool aside = words.count("aside") != 0;
    if (aside && !MadePlayer_Registry()) return false;
    if ((play || g_made || aside) && !EnterOwnWorld()) return false;
    if (play) {
        HookIn(g_readDemo, ReadDemoOnce);
        HookIn(g_prepare, PrepareInTurn);
        HookIn(g_player, PlayerInTurn);
    }
    g_playing = play;
    return true;
}
bool Session_NeedsStart() { return g_playing || g_made; }

void Session_AtStart(std::uint32_t mainThread, bool inTime) {
    constexpr int kPlaysBack = 0x581;
    g_mainThread = mainThread;
    auto* const app = GameVariable<unsigned char*>(kAppAt);
    if (g_made) {
        g_place.log(inTime ? "made: the game starts" : "made: too late, the game had started already");
    } else if (!inTime || !app) {
        g_place.log("play: too late, the game had started already");
    } else if (!app[kPlaysBack]) {
        g_place.log("play: the game was not started with -play");
    } else {
        static ErrorText error;
        g_demoLoaded = g_readDemo(app, &error);
        g_demoSeed = SeedOf(app);
        g_place.log("play: recording %s", g_demoLoaded ? "loaded" : "not accepted by the game");
    }
}
}  // namespace pvzre
