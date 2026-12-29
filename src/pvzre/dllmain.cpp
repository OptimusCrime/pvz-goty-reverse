// pvzre.dll: joins the original game started through Steam and leads its functions to ours (Detours). Loaded by the launcher.
// pvzre.txt next to the DLL, one word a line: `original` replaces nothing, `trace` writes checksums of every update to pvzre.trace
// (replay/trace.h), any other word is a function to leave out. What happened is written to pvzre.log.
#include <windows.h>
#include <detours.h>
#include <tlhelp32.h>
#include <cstdio>
#include <set>
#include <string>
#include <vector>
#include "game_build.h"
#include "replace.h"
#include "replay/trace.h"

using pvzre::Replacement;
__declspec(allocate(".repl$a")) extern const Replacement g_first{0, nullptr, nullptr};
__declspec(allocate(".repl$z")) extern const Replacement g_last{0, nullptr, nullptr};
extern "C" __declspec(dllexport) const Replacement* const pvzre_table[2] = {&g_first, &g_last};

extern "C" __declspec(dllexport) void pvzre_trace(const pvzre::App* app, pvzre::TraceRow* row) { *row = pvzre::TraceNow(app); }  // for tools/trace.py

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
    g_updateFrame(app);
    const pvzre::TraceRow row = pvzre::TraceNow(app);
    fwrite(&row, sizeof row, 1, g_trace);
    if (row.update % 100 == 0) fflush(g_trace);  // a crash loses a second at most
}
bool IsKnownBuild() {
    auto* base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    return nt->FileHeader.TimeDateStamp == kGameTimestamp;
}
std::vector<HANDLE> OtherThreads() {
    std::vector<HANDLE> threads; HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 e{sizeof e};
    for (BOOL more = Thread32First(snap, &e); more; more = Thread32Next(snap, &e))
        if (e.th32OwnerProcessID == GetCurrentProcessId() && e.th32ThreadID != GetCurrentThreadId())
            if (HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, e.th32ThreadID)) threads.push_back(t);
    CloseHandle(snap); return threads;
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
    std::vector<HANDLE> threads = OtherThreads(); HeapLock(GetProcessHeap());  // held first, so that no thread stands still inside the heap
    for (HANDLE t : threads) DetourUpdateThread(t);
    LONG e = DetourTransactionCommit(); HeapUnlock(GetProcessHeap()); for (HANDLE t : threads) CloseHandle(t);
    Log("replaced %u of %u, result %ld", installed, unsigned(rows.size()), e);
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
