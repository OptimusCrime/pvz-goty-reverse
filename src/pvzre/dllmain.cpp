// pvzre.dll: joins the original game started through Steam and leads its functions to ours (Detours). Loaded by the launcher.
// pvzre.txt next to the DLL, one word a line: `original` replaces nothing, `trace` writes checksums of every update to pvzre.trace
// (replay/trace.h), `play` loads a recording early enough (replay/play_start.h), any other word is a function to leave out. What happened is written to pvzre.log.
#include <windows.h>
#include <detours.h>
#include <tlhelp32.h>
#include <cstdio>
#include <set>
#include <string>
#include <vector>
#include "game_build.h"
#include "replace.h"
#include "replay/draws.h"
#include "replay/play_start.h"
#include "replay/trace.h"
#include "replay/turns.h"
#include "replay/world.h"

using pvzre::Replacement;
__declspec(allocate(".repl$a")) extern const Replacement g_first{0, nullptr, nullptr};
__declspec(allocate(".repl$z")) extern const Replacement g_last{0, nullptr, nullptr};
extern "C" __declspec(dllexport) const Replacement* const pvzre_table[2] = {&g_first, &g_last};

extern "C" __declspec(dllexport) void pvzre_trace(const pvzre::App* app, pvzre::TraceRow* row) { *row = pvzre::TraceNow(app); }  // for tools/trace.py
// for tools/check_playing.py: the main thread's side
extern "C" __declspec(dllexport) bool __fastcall pvzre_next(pvzre::Player* app, void*, bool) { return pvzre::Turns_NextForPlayer(app, reinterpret_cast<pvzre::PrepareCommand>(pvzre::kPrepareAt), reinterpret_cast<pvzre::Wait>(pvzre::kWaitInTest), nullptr); }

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
void __fastcall TracedUpdateFrame(pvzre::App* app) {
    pvzre::Draws_BeforeUpdate(app);
    g_updateFrame(app);
    const pvzre::TraceRow row = pvzre::TraceNow(app);
    fwrite(&row, sizeof row, 1, g_trace);
    if (row.update % 100 == 0) fflush(g_trace);  // a crash loses a second at most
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
void LoadDemoAndLetGo() {
    auto* start = reinterpret_cast<unsigned char*>(pvzre::kHoldAt); bool here = false;
    if (memcmp(start, pvzre::kHold, sizeof pvzre::kHold)) { Log("play: the launcher does not hold the game"); return; }
    for (int i = 0; i < 1000 && !here; ++i) { const std::vector<HANDLE> threads = OtherThreads(); here = IsHeld(threads); for (HANDLE t : threads) CloseHandle(t); if (!here) Sleep(5); }
    unsigned char* app = *reinterpret_cast<unsigned char**>(pvzre::kAppAt);
    if (!here || !app) Log("play: too late, the game had started already");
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
DWORD WINAPI Install(void*) {
    if (!IsKnownBuild()) { Log("unknown build, nothing replaced"); return 1; }
    std::set<std::string> without;
    if (FILE* f = nullptr; !_wfopen_s(&f, Beside(L"pvzre.txt").c_str(), L"rb") && f) { char name[128]; while (fscanf_s(f, "%127s", name, unsigned(sizeof name)) == 1) without.insert(name); fclose(f); }
    static std::vector<void*> originals; std::vector<const Replacement*> rows;
    for (const Replacement* r = &g_first + 1; r < &g_last; ++r) if (r->address && !without.count("original") && !without.count(r->name)) rows.push_back(r);  // the linker may leave empty room between
    originals.resize(rows.size()); DetourTransactionBegin(); unsigned installed = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        originals[i] = reinterpret_cast<void*>(rows[i]->address);
        if (LONG e = DetourAttach(&originals[i], reinterpret_cast<void*>(rows[i]->entry))) Log("skip %s %ld", rows[i]->name, e); else ++installed;
    }
    if (without.count("trace") && !_wfopen_s(&g_trace, Beside(L"pvzre.trace").c_str(), L"wb") && g_trace) DetourAttach(reinterpret_cast<void**>(&g_updateFrame), reinterpret_cast<void*>(TracedUpdateFrame));
    const bool play = without.count("play") != 0;
    int pictures = 0;
    if (play) pictures = pvzre::Draws_Follow(Beside(L"pvzre.draws"));
    if (play || (g_trace && pvzre::Draws_Note(Beside(L"pvzre.drawn")))) pvzre::Draws_Attach();
    if (play) {
        if (pictures < 0) Log("play: no list of pictures, so one after every update"); else Log("play: %d pictures as recorded", pictures);
        char data[MAX_PATH]; WideCharToMultiByte(CP_ACP, 0, Beside(L"pvzre.play\\").c_str(), -1, data, MAX_PATH, nullptr, nullptr);
        const int files = pvzre::World_Enter(Beside(L"pvzre.cloud"), data);
        if (files < 0) { Log("play: Steam's cloud can not be kept out, so the game is ended"); TerminateProcess(GetCurrentProcess(), 1); }
        Log("play: a cloud of its own with %d files, a data folder of its own", files);
        pvzre::World_Attach();
        DetourAttach(reinterpret_cast<void**>(&g_readDemo), reinterpret_cast<void*>(ReadDemoOnce));
        DetourAttach(reinterpret_cast<void**>(&g_prepare), reinterpret_cast<void*>(PrepareInTurn));
    }
    std::vector<HANDLE> threads = OtherThreads(); HeapLock(GetProcessHeap());  // held first, so that no thread stands still inside the heap
    for (HANDLE t : threads) DetourUpdateThread(t);
    LONG e = DetourTransactionCommit(); HeapUnlock(GetProcessHeap()); for (HANDLE t : threads) CloseHandle(t);
    Log("replaced %u of %u, result %ld", installed, unsigned(rows.size()), e);
    if (play && e) { Log("play: without its own world nothing is played back, so the game is ended"); TerminateProcess(GetCurrentProcess(), 1); }
    if (play) LoadDemoAndLetGo();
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
