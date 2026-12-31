// pvzre.dll: joins the original game started through Steam and leads its functions to ours (Detours). Loaded by the launcher.
// pvzre.txt next to the DLL, one word a line: `original` replaces nothing, `trace` writes checksums of every update to pvzre.trace
// (replay/trace.h), `play` loads a recording early enough (replay/play_start.h), `fast` hurries it, `count` writes how often each of our functions was called to pvzre.counts, `again` plays back with this computer's own drawing, sounds and clock and notes them as while recording, `made` lets a made-up player play while the original records (replay/made_player.h), `look` writes the plain bytes of the level now and then to pvzre.look, any other word is a function to leave out. What happened is written to pvzre.log.
#include <windows.h>
#include <detours.h>
#include <tlhelp32.h>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "replay/hook.h"
#include "game_build.h"
#include "replace.h"
#include "replay/clock.h"
#include "replay/draws.h"
#include "replay/made_player.h"
#include "replay/play_start.h"
#include "replay/seams.h"
#include "framework/app/start_globals.h"
#include "replay/moves.h"
#include "replay/progress.h"
#include "replay/sounds.h"
#include "replay/trace.h"
#include "replay/turns.h"
#include "replay/world.h"

using pvzre::Replacement;
__declspec(allocate(".repl$a")) extern const Replacement g_first{0, nullptr, nullptr};
__declspec(allocate(".repl$z")) extern const Replacement g_last{0, nullptr, nullptr};
extern "C" __declspec(dllexport) const Replacement* const pvzre_table[2] = {&g_first, &g_last};

extern "C" __declspec(dllexport) void pvzre_build_globals() { pvzre::BuildGlobals(); }  // for tools/check_globals.py
extern "C" __declspec(dllexport) void pvzre_trace(const pvzre::App* app, pvzre::TraceRow* row) { *row = pvzre::TraceNow(app); }  // for tools/trace.py
// for tools/check_playing.py: the main thread's side
extern "C" __declspec(dllexport) bool __fastcall pvzre_next(pvzre::Player* app, void*, bool) { return pvzre::Turns_NextForPlayer(app, reinterpret_cast<pvzre::PrepareCommand>(pvzre::kPrepareAt), reinterpret_cast<pvzre::Wait>(pvzre::kWaitInTest), nullptr); }
extern "C" __declspec(dllexport) void __fastcall pvzre_player(pvzre::Player* app) { pvzre::Turns_Player(app, reinterpret_cast<pvzre::ProcessDemo>(pvzre::kPlayerAt), reinterpret_cast<pvzre::PrepareCommand>(pvzre::kPrepareAt)); }

namespace {
wchar_t g_folder[MAX_PATH];
std::wstring Beside(const wchar_t* name) { return std::wstring(g_folder) + L"\\" + name; }
void Log(const char* format, ...) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, Beside(L"pvzre.log").c_str(), L"ab") || !f) return;
    va_list args; va_start(args, format); vfprintf(f, format, args); va_end(args); fputc('\n', f); fclose(f);
}
// One update of the whole game (App_UpdateFrame), passed on to the original and then noted.
void(__thiscall* g_updateFrame)(pvzre::App*) = reinterpret_cast<void(__thiscall*)(pvzre::App*)>(0x4577A0);
FILE* g_trace = nullptr;
FILE* g_look = nullptr;  // to find out why a checksum differs: update, the level, its mode's part, then zombies, plants, mowers: number, size of one, all of them
// The original's own factor for the speed of playing back (its keys + and -), and no waiting for the screen. Only once loading is over.
bool g_fast = false, g_made = false;
void HurryUp(unsigned char* app) {
    constexpr int kLoadingDone = 0x56B, kSpeed = 0x4F0, kWaitForScreen = 0x664;
    if (!g_fast || !app[kLoadingDone]) return;
    *reinterpret_cast<double*>(app + kSpeed) = 20; app[kWaitForScreen] = 0;
}
// Counting calls, at the first instruction of each of our functions: they call each other without the bridge, so counting there would miss most.
struct Counted { const Replacement* row; void* body; };  // body: what the function's first instructions were moved to
std::vector<Counted> g_counted; volatile long* g_counts = nullptr;
// The function behind the bridge (replace.h): pushad, mov ebp, esp, one push per argument, call. 0 if it is not of that shape.
void* BodyOf(const Replacement* r) {
    const auto* at = reinterpret_cast<const unsigned char*>(r->entry) + 3;
    while (*at == 0xFF) at += at[1] == 0x75 ? 3 : 6;
    std::int32_t way; memcpy(&way, at + 1, 4); return *at == 0xE8 ? const_cast<unsigned char*>(at) + 5 + way : nullptr;
}
void Count(const std::vector<const Replacement*>& rows) {
    auto* code = static_cast<unsigned char*>(VirtualAlloc(nullptr, rows.size() * 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE)); g_counts = new long[rows.size()](); g_counted.reserve(rows.size());
    unsigned left = 0;
    for (const Replacement* r : rows) {
        const size_t i = g_counted.size(); unsigned char* at = code + 16 * i; g_counted.push_back({r, BodyOf(r)});
        const auto count = reinterpret_cast<std::uint32_t>(&g_counts[i]), next = reinterpret_cast<std::uint32_t>(&g_counted[i].body);
        const unsigned char add[] = {0xF0, 0xFF, 0x05}, jump[] = {0xFF, 0x25}; memcpy(at, add, 3); memcpy(at + 3, &count, 4); memcpy(at + 7, jump, 2); memcpy(at + 9, &next, 4);  // lock inc [count]; jmp [next]
        if (!g_counted[i].body || DetourAttach(&g_counted[i].body, at)) ++left;
    }
    Log("counting %u functions, %u can not be counted", unsigned(rows.size()) - left, left);
}
void WriteCounts() {
    FILE* f = nullptr;
    if (_wfopen_s(&f, Beside(L"pvzre.counts").c_str(), L"wb") || !f) return;
    for (size_t i = 0; i < g_counted.size(); ++i) if (g_counts[i]) fprintf(f, "%s %ld\n", g_counted[i].row->name, g_counts[i]);
    fclose(f);
}
void __fastcall TracedUpdateFrame(pvzre::App* app) {
    pvzre::Clock_BeforeUpdate(app); pvzre::Progress_BeforeUpdate(app); pvzre::Draws_BeforeUpdate(app); HurryUp(reinterpret_cast<unsigned char*>(app));
    if (g_made) pvzre::MadePlayer_Update(app);
    g_updateFrame(app);
    const pvzre::TraceRow row = pvzre::TraceNow(app);
    fwrite(&row, sizeof row, 1, g_trace);
    if (!g_counted.empty() && row.update % 500 == 0) WriteCounts();
    if (g_look && app->board) {  // the whole level record, raw, for the updates named in pvzre.range ("from to"): to see which field differs in two runs
        static unsigned from = 1, to = 0; static bool asked = false; FILE* f = nullptr;
        if (!asked) { asked = true; if (!_wfopen_s(&f, Beside(L"pvzre.range").c_str(), L"r") && f) { if (fscanf_s(f, "%u %u", &from, &to) != 2) to = 0; fclose(f); f = nullptr; } }
        if (row.update >= from && row.update <= to && !_wfopen_s(&f, Beside(L"pvzre.board").c_str(), L"ab") && f) {
            constexpr unsigned kChallenge = 0x100;
            fwrite(&row.update, 4, 1, f); fwrite(app->board, sizeof *app->board, 1, f); static const char none[kChallenge] = {}; fwrite(app->board->challenge ? static_cast<const void*>(app->board->challenge) : none, kChallenge, 1, f); fclose(f);
        }
    }
    if (g_look && app->board && app->board->challenge && row.update % 300 == 0) {
        fwrite(&row.update, 4, 1, g_look); fwrite(app->board, sizeof(pvzre::Board), 1, g_look); fwrite(app->board->challenge, sizeof(pvzre::Challenge), 1, g_look);
        auto pool = [](const auto& p) { const std::uint32_t head[2] = {p.used, sizeof p.block[0]}; fwrite(head, 8, 1, g_look); fwrite(p.block, sizeof p.block[0], p.used, g_look); };
        pool(app->board->zombies); pool(app->board->plants); pool(app->board->mowers); fflush(g_look);
    }
    if (row.update % 100 == 0) fflush(g_trace);  // a crash loses a second at most
}
// The game does not clear the memory of its records (a level for one), so what it does can depend on what lay there before. Recording and playing back both get it cleared.
void*(__cdecl* g_allocate)(std::size_t) = reinterpret_cast<void*(__cdecl*)(std::size_t)>(0x69FD92);  // new of the library; its other name (0x68ead7) goes on here
void* __cdecl AllocateCleared(std::size_t size) {
    void* p = g_allocate(size); if (p) memset(p, 0, size); return p;
}
std::vector<HANDLE> OtherThreads() {
    std::vector<HANDLE> threads; HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 e{sizeof e};
    for (BOOL more = Thread32First(snap, &e); more; more = Thread32Next(snap, &e))
        if (e.th32OwnerProcessID == GetCurrentProcessId() && e.th32ThreadID != GetCurrentThreadId())
            if (HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, e.th32ThreadID)) threads.push_back(t);
    CloseHandle(snap); return threads;
}
// The recording is loaded once, before the game's start; when the game asks for it itself, only the start of the random numbers is set again.
struct GameText { char letters[16] = {}; std::uint32_t head = 0, length = 0, room = 15; };  // room for the original's text record
bool(__thiscall* g_readDemo)(unsigned char*, void*) = reinterpret_cast<bool(__thiscall*)(unsigned char*, void*)>(pvzre::kReadDemoAt);
bool g_demoLoaded = false; std::uint32_t g_demoSeed = 0;
std::uint32_t& SeedOf(unsigned char* app) { return *reinterpret_cast<std::uint32_t*>(app + 8); }
bool __fastcall ReadDemoOnce(unsigned char* app, void*, void* error) {
    if (!g_demoLoaded) return g_readDemo(app, error);
    SeedOf(app) = g_demoSeed;
    reinterpret_cast<void(__cdecl*)(std::uint32_t)>(pvzre::kSeedAt)(g_demoSeed);
    return true;
}
// Main thread and loading thread take turns with the recording (replay/turns.h).
pvzre::PrepareCommand g_prepare = reinterpret_cast<pvzre::PrepareCommand>(pvzre::kPrepareAt);
pvzre::ProcessDemo g_player = reinterpret_cast<pvzre::ProcessDemo>(pvzre::kPlayerAt);
void __fastcall PlayerInTurn(pvzre::Player* app) { pvzre::Turns_Player(app, g_player, g_prepare); }
DWORD g_mainThread = 0; volatile bool g_playing = false;
// Looking at the messages without taking one keeps Windows from calling the game dead. A minute at most.
bool __cdecl WaitForLoading() {
    static ULONGLONG first = GetTickCount64(); static bool said = false; MSG m;
    PeekMessageW(&m, nullptr, 0, 0, PM_NOREMOVE); Sleep(1);
    if (GetTickCount64() - first < 60000) return true;
    if (!said) Log("play: the loading thread was not through within a minute"); said = true;
    return false;
}
void __cdecl OrdinaryPriority() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL); Log("play: loading completed"); }
bool __fastcall PrepareInTurn(pvzre::Player* app, void*, bool required) {
    if (!required) return pvzre::Turns_NextForPlayer(app, g_prepare, WaitForLoading, OrdinaryPriority);
    if (g_demoLoaded && g_playing && GetCurrentThreadId() != g_mainThread) {
        const ULONGLONG from = GetTickCount64();
        while (!pvzre::Turns_LoadingMayTake(app) && GetTickCount64() - from < 60000) Sleep(1);
        const bool given = GetTickCount64() - from < 60000;
        Log("play: update %d, the loading thread reads its entry%s", *reinterpret_cast<int*>(reinterpret_cast<char*>(app) + 0x4E4), given ? "" : " without having been offered one");
    }
    if (GetCurrentThreadId() == g_mainThread) pvzre::Turns_GameAsks(app);
    return g_prepare(app, true);
}
bool IsHeld(const std::vector<HANDLE>& threads) {
    for (HANDLE t : threads) {
        CONTEXT c{}; c.ContextFlags = CONTEXT_CONTROL;
        if (SuspendThread(t) == DWORD(-1)) continue;
        const bool here = GetThreadContext(t, &c) && c.Eip == pvzre::kHoldAt; ResumeThread(t);
        if (here) { g_mainThread = GetThreadId(t); return true; }
    }
    return false;
}
// The game's own start waits here for the recording when it is ours.
HANDLE g_startReached = CreateEventW(nullptr, TRUE, FALSE, nullptr), g_mayStart = CreateEventW(nullptr, TRUE, FALSE, nullptr);
void WaitAtStart() { g_mainThread = GetCurrentThreadId(); SetEvent(g_startReached); WaitForSingleObject(g_mayStart, INFINITE); }
struct LetsGo { ~LetsGo() { SetEvent(g_mayStart); } };
void LoadDemoAndLetGo() {
    const LetsGo atTheEnd;
    auto* start = reinterpret_cast<unsigned char*>(pvzre::kHoldAt); bool here = false;
    if (memcmp(start, pvzre::kHold, sizeof pvzre::kHold)) { Log("play: the launcher does not hold the game"); return; }
    for (int i = 0; i < 1000 && !here; ++i) { const std::vector<HANDLE> threads = OtherThreads(); here = WaitForSingleObject(g_startReached, 0) == WAIT_OBJECT_0 || IsHeld(threads); for (HANDLE t : threads) CloseHandle(t); if (!here) Sleep(5); }
    unsigned char* app = *reinterpret_cast<unsigned char**>(pvzre::kAppAt);
    if (g_made) Log(here ? "made: the game starts" : "made: too late, the game had started already");
    else if (!here || !app) Log("play: too late, the game had started already");
    else if (!app[0x581]) Log("play: the game was not started with -play");
    else { static GameText error; g_demoLoaded = g_readDemo(app, &error); g_demoSeed = SeedOf(app); g_playing = true; Log("play: recording %s", g_demoLoaded ? "loaded" : "not accepted by the game"); }
    DWORD old; VirtualProtect(start, 2, PAGE_EXECUTE_READWRITE, &old);
    *reinterpret_cast<volatile std::uint16_t*>(start) = static_cast<std::uint16_t>(pvzre::kHoldPlace[0] | pvzre::kHoldPlace[1] << 8);  // both bytes at once
    VirtualProtect(start, 2, old, &old); FlushInstructionCache(GetCurrentProcess(), start, 2);
}
bool IsKnownBuild() {
    auto* base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    return nt->FileHeader.TimeDateStamp == kGameTimestamp;
}
struct Hooked { void* ours; void* hook; };
std::map<std::uintptr_t, Hooked> g_hooks;  // the functions that are ours, with the hook that stands before one (replay/hook.h)
}  // namespace
void pvzre::Hook(void** original, void* hook) {
    const auto found = g_hooks.find(reinterpret_cast<std::uintptr_t>(*original));
    if (found == g_hooks.end()) { DetourAttach(original, hook); return; }
    if (found->second.hook) { Log("two hooks at %p", *original); TerminateProcess(GetCurrentProcess(), 1); }
    found->second.hook = hook; *original = found->second.ours;
}
namespace {
DWORD WINAPI Install(void*) {
    if (!IsKnownBuild()) { Log("unknown build, nothing replaced"); return 1; }
    std::set<std::string> without;
    if (FILE* f = nullptr; !_wfopen_s(&f, Beside(L"pvzre.txt").c_str(), L"rb") && f) { char name[128]; while (fscanf_s(f, "%127s", name, unsigned(sizeof name)) == 1) without.insert(name); fclose(f); }
    static std::vector<void*> originals; std::vector<const Replacement*> rows;
    for (const Replacement* r = &g_first + 1; r < &g_last; ++r) if (r->address && !without.count("original") && !without.count(r->name)) rows.push_back(r);  // the linker may leave empty room between
    originals.resize(rows.size()); DetourTransactionBegin(); unsigned installed = 0;
    for (const Replacement* row : rows) g_hooks[row->address] = {reinterpret_cast<void*>(row->entry), nullptr};
    if (without.count("count")) Count(rows);
    if (without.count("trace") && !_wfopen_s(&g_trace, Beside(L"pvzre.trace").c_str(), L"wb") && g_trace) pvzre::Hook(reinterpret_cast<void**>(&g_updateFrame), reinterpret_cast<void*>(TracedUpdateFrame));
    if (without.count("look")) _wfopen_s(&g_look, Beside(L"pvzre.look").c_str(), L"wb");
    const bool play = without.count("play") != 0;
    if (play || g_trace) pvzre::Hook(reinterpret_cast<void**>(&g_allocate), reinterpret_cast<void*>(AllocateCleared));
    int pictures = 0;
    g_made = !play && without.count("made");
    if (play || g_made) pvzre::g_atStart = WaitAtStart;
    g_fast = (play || g_made) && without.count("fast");
    if (g_made && !pvzre::MadePlayer_Read(Beside(L"pvzre.made"))) { Log("made: what shall be played?"); TerminateProcess(GetCurrentProcess(), 1); }
    if (g_made && !pvzre::MadePlayer_Registry()) { Log("made: the registry can not be kept out, so the game is ended"); TerminateProcess(GetCurrentProcess(), 1); }
    const bool follow = play && !without.count("again");
    if (follow) pictures = pvzre::Draws_Follow(Beside(L"pvzre.draws"));
    if (follow || (g_trace && pvzre::Draws_Note(Beside(L"pvzre.drawn")))) pvzre::Draws_Attach();
    const bool clock = follow && pvzre::Clock_Follow(Beside(L"pvzre.clock"));
    if (!follow && g_trace) pvzre::Clock_Note(Beside(L"pvzre.began"));
    if (!play && g_trace && !pvzre::Moves_Attach()) Log("mouse moves are handed on as always");
    if (follow) pvzre::Progress_Follow(Beside(L"pvzre.progress"));
    if (follow || (g_trace && pvzre::Progress_Note(Beside(L"pvzre.loading")))) pvzre::Progress_Attach();
    const int ends = follow ? pvzre::Sounds_Follow(Beside(L"pvzre.sounds")) : 0;
    if (follow || (g_trace && pvzre::Sounds_Note(Beside(L"pvzre.heard")))) pvzre::Sounds_Attach();
    if (play) {
        if (!follow) Log("play: noted anew");
        Log(clock ? "play: the recorded time of day" : "play: no time of day recorded, so some fixed one");
        if (ends < 0) Log("play: no list of sounds, so each ends after a fixed time"); else Log("play: %d ends of sounds as recorded", ends);
        if (pictures < 0) Log("play: no list of pictures, so one after every update"); else Log("play: %d pictures as recorded", pictures);
    }
    if (play || g_made) {
        char data[MAX_PATH]; WideCharToMultiByte(CP_ACP, 0, Beside(L"pvzre.play\\").c_str(), -1, data, MAX_PATH, nullptr, nullptr);
        const int files = pvzre::World_Enter(Beside(L"pvzre.cloud"), data);
        if (files < 0) { Log("play: Steam's cloud can not be kept out, so the game is ended"); TerminateProcess(GetCurrentProcess(), 1); }
        Log("play: a cloud of its own with %d files, a data folder of its own", files);
        pvzre::World_Attach();
    }
    if (play) {
        pvzre::Hook(reinterpret_cast<void**>(&g_readDemo), reinterpret_cast<void*>(ReadDemoOnce));
        pvzre::Hook(reinterpret_cast<void**>(&g_prepare), reinterpret_cast<void*>(PrepareInTurn));
        pvzre::Hook(reinterpret_cast<void**>(&g_player), reinterpret_cast<void*>(PlayerInTurn));
    }
    for (size_t i = 0; i < rows.size(); ++i) {
        originals[i] = reinterpret_cast<void*>(rows[i]->address);
        const Hooked& at = g_hooks[rows[i]->address];
        if (LONG e = DetourAttach(&originals[i], at.hook ? at.hook : at.ours)) Log("skip %s %ld", rows[i]->name, e); else ++installed;
    }
    std::vector<HANDLE> threads = OtherThreads(); HeapLock(GetProcessHeap());  // held first, so that no thread stands still inside the heap
    for (HANDLE t : threads) DetourUpdateThread(t);
    LONG e = DetourTransactionCommit(); HeapUnlock(GetProcessHeap()); for (HANDLE t : threads) CloseHandle(t);
    Log("replaced %u of %u, result %ld", installed, unsigned(rows.size()), e);
    if ((play || g_made) && e) { Log("play: without its own world nothing is played back, so the game is ended"); TerminateProcess(GetCurrentProcess(), 1); }
    if (play || g_made) LoadDemoAndLetGo();
    return 0;
}
}  // namespace

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, void*) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module); GetModuleFileNameW(module, g_folder, MAX_PATH); *wcsrchr(g_folder, L'\\') = 0;
        if (HANDLE t = CreateThread(nullptr, 0, Install, nullptr, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
