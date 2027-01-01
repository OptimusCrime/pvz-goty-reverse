// pvzre.dll: joins the original game started through Steam and leads its functions to ours (Detours). Loaded by the launcher.
// pvzre.txt next to the DLL, one word a line: `original` replaces nothing, `count` writes how often each of our functions was called to pvzre.counts,
// the words of replay/session.h record a session or play one back, any other word is a function to leave out. What happened is written to pvzre.log.
#include <windows.h>
#include <detours.h>
#include <tlhelp32.h>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "replay/hook.h"
#include "game_build.h"
#include "replace.h"
#include "framework/app/start_globals.h"
#include "replay/play_start.h"
#include "replay/seams.h"
#include "replay/session.h"
#include "replay/trace.h"
#include "replay/turns.h"

using pvzre::Replacement;
__declspec(allocate(".repl$a")) extern const Replacement g_first{0, nullptr, nullptr};
__declspec(allocate(".repl$z")) extern const Replacement g_last{0, nullptr, nullptr};
extern "C" __declspec(dllexport) const Replacement* const pvzre_table[2] = {&g_first, &g_last};

extern "C" __declspec(dllexport) void pvzre_build_globals() { pvzre::BuildGlobals(); }  // for tools/check_globals.py
extern "C" __declspec(dllexport) void pvzre_trace(const pvzre::App* app, pvzre::TraceRow* row) { *row = pvzre::TraceNow(app); }  // for tools/trace.py
// for tools/check_playing.py: the main thread's side
namespace {
bool PrepareOfTheOriginal(pvzre::Program* program, bool required) { return reinterpret_cast<bool(__thiscall*)(pvzre::Program*, bool)>(pvzre::kPrepareAt)(program, required); }
void PlayerOfTheOriginal(pvzre::Program* program) { reinterpret_cast<void(__thiscall*)(pvzre::Program*)>(pvzre::kPlayerAt)(program); }
}  // namespace
extern "C" __declspec(dllexport) bool __fastcall pvzre_next(pvzre::Program* app, void*, bool) { return pvzre::Turns_NextForPlayer(app, PrepareOfTheOriginal, reinterpret_cast<pvzre::Wait>(pvzre::kWaitInTest), nullptr); }
extern "C" __declspec(dllexport) void __fastcall pvzre_player(pvzre::Program* app) { pvzre::Turns_Player(app, PlayerOfTheOriginal, PrepareOfTheOriginal); }

namespace {
wchar_t g_folder[MAX_PATH];
std::wstring Beside(const wchar_t* name) { return std::wstring(g_folder) + L"\\" + name; }
void Log(const char* format, ...) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, Beside(L"pvzre.log").c_str(), L"ab") || !f) return;
    va_list args; va_start(args, format); vfprintf(f, format, args); va_end(args); fputc('\n', f); fclose(f);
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
void*(__cdecl* g_allocate)(std::size_t) = reinterpret_cast<void*(__cdecl*)(std::size_t)>(0x69FD92);  // new of the library; its other name (0x68ead7) goes on here
void* __cdecl AllocateCleared(std::size_t size) {
    void* const block = g_allocate(size);
    if (block) memset(block, 0, size);
    return block;
}
std::vector<HANDLE> OtherThreads() {
    std::vector<HANDLE> threads; HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 e{sizeof e};
    for (BOOL more = Thread32First(snap, &e); more; more = Thread32Next(snap, &e))
        if (e.th32OwnerProcessID == GetCurrentProcessId() && e.th32ThreadID != GetCurrentThreadId())
            if (HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, e.th32ThreadID)) threads.push_back(t);
    CloseHandle(snap); return threads;
}
DWORD g_mainThread = 0;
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
void StartSession() {
    const LetsGo atTheEnd;
    auto* start = reinterpret_cast<unsigned char*>(pvzre::kHoldAt); bool here = false;
    if (memcmp(start, pvzre::kHold, sizeof pvzre::kHold)) { Log("play: the launcher does not hold the game"); return; }
    for (int i = 0; i < 1000 && !here; ++i) { const std::vector<HANDLE> threads = OtherThreads(); here = WaitForSingleObject(g_startReached, 0) == WAIT_OBJECT_0 || IsHeld(threads); for (HANDLE t : threads) CloseHandle(t); if (!here) Sleep(5); }
    pvzre::Session_AtStart(g_mainThread, here);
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
void pvzre::ClearNewMemory() { Hook(reinterpret_cast<void**>(&g_allocate), reinterpret_cast<void*>(AllocateCleared)); }
namespace {
DWORD WINAPI Install(void*) {
    if (!IsKnownBuild()) { Log("unknown build, nothing replaced"); return 1; }
    const pvzre::Words words = pvzre::Session_ReadWords(Beside(L"pvzre.txt"));
    static std::vector<void*> originals; std::vector<const Replacement*> rows;
    for (const Replacement* r = &g_first + 1; r < &g_last; ++r) if (r->address && !words.count("original") && !words.count(r->name)) rows.push_back(r);  // the linker may leave empty room between
    originals.resize(rows.size()); DetourTransactionBegin(); unsigned installed = 0;
    for (const Replacement* row : rows) g_hooks[row->address] = {reinterpret_cast<void*>(row->entry), nullptr};
    if (words.count("count")) { Count(rows); pvzre::g_everyFewUpdates = WriteCounts; }
    if (!pvzre::Session_Begin({g_folder, Log}, words)) TerminateProcess(GetCurrentProcess(), 1);
    if (pvzre::Session_NeedsStart()) pvzre::g_atStart = WaitAtStart;
    for (size_t i = 0; i < rows.size(); ++i) {
        originals[i] = reinterpret_cast<void*>(rows[i]->address);
        const Hooked& at = g_hooks[rows[i]->address];
        if (LONG e = DetourAttach(&originals[i], at.hook ? at.hook : at.ours)) Log("skip %s %ld", rows[i]->name, e); else ++installed;
    }
    std::vector<HANDLE> threads = OtherThreads(); HeapLock(GetProcessHeap());  // held first, so that no thread stands still inside the heap
    for (HANDLE t : threads) DetourUpdateThread(t);
    LONG e = DetourTransactionCommit(); HeapUnlock(GetProcessHeap()); for (HANDLE t : threads) CloseHandle(t);
    Log("replaced %u of %u, result %ld", installed, unsigned(rows.size()), e);
    if (pvzre::Session_NeedsStart() && e) { Log("play: without its own world nothing is played back, so the game is ended"); TerminateProcess(GetCurrentProcess(), 1); }
    if (pvzre::Session_NeedsStart()) StartSession();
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
