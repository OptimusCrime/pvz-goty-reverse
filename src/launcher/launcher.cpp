// launcher: starts the original game the normal way and loads observer.dll into it, or with --ours pvzre.dll, our functions.
//
//   launcher <game folder> [seconds to wait, default 60]
//   launcher --wait [seconds]        start the game yourself (for example from Steam)
//   launcher --pid <process id>
//   launcher --ours ...              the same three ways with pvzre.dll
//   launcher --ours --play --wait    holds the game at its start until the DLL has loaded the recording (pvzre/replay/play_start.h)
//
// PlantsVsZombies.exe is started unchanged and does its own licence check and start-up.
// The launcher only waits for the game process that it creates, recognised by its PE
// header, then loads the observer. If the game does not start, nothing is hooked.
#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include "game_build.h"
#include "pvzre/replay/play_start.h"

static const wchar_t* g_dll = L"observer.dll";
static bool g_hold = false;

static bool IsGame(DWORD pid) {
    HANDLE p = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!p) return false;
    IMAGE_DOS_HEADER dos{}; IMAGE_NT_HEADERS32 nt{};
    auto* base = reinterpret_cast<const char*>(0x400000);
    bool ok = ReadProcessMemory(p, base, &dos, sizeof dos, nullptr) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
              ReadProcessMemory(p, base + dos.e_lfanew, &nt, sizeof nt, nullptr) &&
              nt.FileHeader.TimeDateStamp == kGameTimestamp && nt.OptionalHeader.AddressOfEntryPoint == kGameEntryRva;
    CloseHandle(p);
    return ok;
}

// Only if the place holds what we expect. Whether it was in time, the DLL says.
static bool Hold(DWORD pid) {
    HANDLE p = OpenProcess(PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid); if (!p) return false;
    void* at = reinterpret_cast<void*>(pvzre::kHoldAt); unsigned char there[2]; DWORD old;
    bool ok = ReadProcessMemory(p, at, there, 2, nullptr) && !memcmp(there, pvzre::kHoldPlace, 2) && VirtualProtectEx(p, at, 2, PAGE_EXECUTE_READWRITE, &old);
    if (ok) { ok = WriteProcessMemory(p, at, pvzre::kHold, 2, nullptr); VirtualProtectEx(p, at, 2, old, &old); FlushInstructionCache(p, at, 2); }
    CloseHandle(p); return ok;
}

static int Inject(DWORD pid) {
    wchar_t dll[MAX_PATH]; GetModuleFileNameW(nullptr, dll, MAX_PATH);
    wcscpy_s(wcsrchr(dll, L'\\') + 1, 32, g_dll);
    HANDLE p = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!p) { printf("cannot open process %lu: %lu\n", pid, GetLastError()); return 1; }
    SIZE_T bytes = (wcslen(dll) + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(p, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    DWORD module = 0;
    if (remote && WriteProcessMemory(p, remote, dll, bytes, nullptr)) {
        auto load = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
        if (HANDLE t = CreateRemoteThread(p, nullptr, 0, load, remote, 0, nullptr)) {
            WaitForSingleObject(t, 10000); GetExitCodeThread(t, &module); CloseHandle(t);
        }
    }
    CloseHandle(p);
    printf(module ? "%ls loaded into process %lu\n" : "loading %ls into process %lu failed\n", g_dll, pid);
    return module ? 0 : 1;
}

int wmain(int argc, wchar_t** argv) {
    if (argc > 1 && !wcscmp(argv[1], L"--ours")) { g_dll = L"pvzre.dll"; --argc; ++argv; }
    if (argc > 1 && !wcscmp(argv[1], L"--play")) { g_hold = true; --argc; ++argv; }
    if (argc < 2) { puts("usage: launcher [--ours] <game folder> [seconds] | --wait [seconds] | --pid <id>"); return 2; }
    if (argc > 2 && !wcscmp(argv[1], L"--pid")) return Inject(wcstoul(argv[2], nullptr, 10));
    if (!wcscmp(argv[1], L"--wait")) {
        for (ULONGLONG end = GetTickCount64() + 1000ULL * (argc > 2 ? wcstoul(argv[2], nullptr, 10) : 300); GetTickCount64() < end; Sleep(g_hold ? 1 : 250)) {
            DWORD found = 0;
            HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            PROCESSENTRY32W e{sizeof e};
            for (BOOL more = Process32FirstW(snap, &e); more && !found; more = Process32NextW(snap, &e))
                if ((!g_hold || !_wcsicmp(e.szExeFile, L"popcapgame1.exe")) && IsGame(e.th32ProcessID)) found = e.th32ProcessID;
            CloseHandle(snap);
            if (found) { if (g_hold && !Hold(found)) puts("the game could not be held at its start"); printf("game process %lu\n", found); return Inject(found); }
        }
        puts("the game process did not appear; nothing was hooked");
        return 3;
    }
    std::wstring dir = argv[1], exe = dir + L"\\PlantsVsZombies.exe", command = L"\"" + exe + L"\"";
    STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi)) {
        printf("cannot start the game: %lu\n", GetLastError()); return 1;
    }
    printf("wrapper process %lu\n", pi.dwProcessId);
    std::set<DWORD> ours{pi.dwProcessId};
    for (ULONGLONG end = GetTickCount64() + 1000ULL * (argc > 2 ? wcstoul(argv[2], nullptr, 10) : 60); GetTickCount64() < end; Sleep(250)) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32W e{sizeof e};
        for (BOOL more = Process32FirstW(snap, &e); more; more = Process32NextW(snap, &e))
            if (ours.count(e.th32ParentProcessID)) ours.insert(e.th32ProcessID);
        CloseHandle(snap);
        for (DWORD pid : ours) if (IsGame(pid)) { printf("game process %lu\n", pid); return Inject(pid); }
    }
    puts("the game process did not appear; nothing was hooked");
    return 3;
}
