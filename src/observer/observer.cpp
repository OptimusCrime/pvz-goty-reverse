// observer.dll: counts calls of chosen functions in the running original game.
//
// It changes no game behaviour. For each address in the list file (one hex address
// per line) Detours redirects the entry to a small stub that saves the flags,
// increments a counter and continues in the original code. Counts are written to
// the log every two seconds.
#include <windows.h>
#include <detours.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "game_build.h"

namespace {
struct Probe { unsigned long address; volatile long calls; void* original; unsigned char* stub; };
std::vector<Probe> g_probes;  // never resized after installation: stubs hold addresses into it
wchar_t g_list[MAX_PATH], g_log[MAX_PATH];

void Log(const char* format, ...) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_log, L"ab") || !f) return;
    va_list args; va_start(args, format); vfprintf(f, format, args); va_end(args);
    fputc('\n', f); fclose(f);
}

bool IsKnownBuild() {
    auto* base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    return nt->FileHeader.TimeDateStamp == kGameTimestamp || GetEnvironmentVariableW(L"OBSERVER_SELFTEST", nullptr, 0);
}

// pushfd; lock inc [calls]; popfd; jmp [original]
void WriteStub(Probe& p) {
    unsigned char* c = p.stub;
    void* calls = const_cast<long*>(&p.calls); void* slot = &p.original;
    *c++ = 0x9C; *c++ = 0xF0; *c++ = 0xFF; *c++ = 0x05; memcpy(c, &calls, 4); c += 4;
    *c++ = 0x9D; *c++ = 0xFF; *c++ = 0x25; memcpy(c, &slot, 4);
}

std::vector<HANDLE> OtherThreads() {
    std::vector<HANDLE> threads;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 e{sizeof e};
    for (BOOL more = Thread32First(snap, &e); more; more = Thread32Next(snap, &e))
        if (e.th32OwnerProcessID == GetCurrentProcessId() && e.th32ThreadID != GetCurrentThreadId())
            if (HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, e.th32ThreadID)) threads.push_back(t);
    CloseHandle(snap);
    return threads;
}

DWORD WINAPI Run(void*) {
    if (!IsKnownBuild()) { Log("error unknown build, nothing hooked"); return 1; }
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_list, L"rb") || !f) { Log("error cannot read the list"); return 1; }
    char line[128];
    while (fgets(line, sizeof line, f))
        if (unsigned long a = strtoul(line, nullptr, 16)) g_probes.push_back({a, 0, reinterpret_cast<void*>(a), nullptr});
    fclose(f);
    auto* stubs = static_cast<unsigned char*>(VirtualAlloc(nullptr, g_probes.size() * 16 + 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!stubs) { Log("error no memory"); return 1; }
    DetourTransactionBegin();
    size_t installed = 0;
    for (size_t i = 0; i < g_probes.size(); ++i) {
        Probe& p = g_probes[i]; p.stub = stubs + i * 16; WriteStub(p);
        if (LONG e = DetourAttach(&p.original, p.stub)) Log("skip %08lx %ld", p.address, e); else ++installed;
    }
    // The game keeps running: its threads stand still while the entries are changed. Holding the heap
    // first means that none of them can be stopped inside it, which would block the commit.
    std::vector<HANDLE> threads = OtherThreads();
    HeapLock(GetProcessHeap());
    for (HANDLE t : threads) DetourUpdateThread(t);
    LONG e = DetourTransactionCommit();
    HeapUnlock(GetProcessHeap());
    for (HANDLE t : threads) CloseHandle(t);
    Log("installed %u of %u, result %ld", unsigned(installed), unsigned(g_probes.size()), e);
    for (std::vector<long> last(g_probes.size());;) {
        Sleep(2000);
        for (size_t i = 0; i < g_probes.size(); ++i)
            if (long n = g_probes[i].calls; n != last[i]) { Log("calls %08lx %ld", g_probes[i].address, n); last[i] = n; }
    }
}
}  // namespace

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, void*) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        GetModuleFileNameW(module, g_list, MAX_PATH);
        *wcsrchr(g_list, L'\\') = 0; wcscpy_s(g_log, g_list);
        wcscat_s(g_list, L"\\probes.txt"); wcscat_s(g_log, L"\\observer.log");
        if (HANDLE t = CreateThread(nullptr, 0, Run, nullptr, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
