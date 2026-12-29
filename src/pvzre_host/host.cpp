// A program of our own that stands in for the game, to check that pvzre.dll joins a process rightly (tools/check_pvzre.py).
// It has memory where the game has its code. Every function that the DLL replaces is there a short one of ours that answers -1.
// Nothing of the game is in it. The check gives it the time stamp by which the DLL knows the game.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "game_build.h"
#include "replace.h"
#include "replay/play_start.h"

// The program itself lies at 0x300000, this behind it, over all of the game's place.
#pragma section(".game", read)  // the linker makes it writable and executable
__declspec(allocate(".game")) unsigned char g_space[0x600000] = {1};

static int CallWithEax(std::uint32_t address, int eax, int* ebxKept) {
    int result, kept;
    __asm { push ebx __asm mov ebx, 1234 __asm mov eax, eax __asm mov eax, [eax] __asm call address __asm mov result, eax __asm mov kept, ebx __asm pop ebx }
    *ebxKept = kept == 1234;
    return result;
}

// Playing back: a start, a loader and a seed of our own at the game's places, then the head by which the launcher knows the game.
// The loader counts its calls in the app and notes 77 as the seed; the seed goes to 0x7E0000.
static int Play(int early) {
    static unsigned char app[0xA18]; auto* count = reinterpret_cast<int*>(app + 0x604); auto* seed = reinterpret_cast<int*>(app + 8);
    // as in the game: "-play" is noted by the first step only, then comes the place where it is held; gives the number of calls so far
    unsigned char start[pvzre::kHoldAt - pvzre::kInitAt + 14]; memset(start, 0x90, sizeof start);
    const unsigned char first[] = {0x55, 0x8B, 0xE9, 0xC6, 0x81, 0x81, 0x05, 0, 0, 1}, then[] = {0x38, 0x9D, 0x15, 0x09, 0, 0, 0x8B, 0x85, 0x04, 0x06, 0, 0, 0x5D, 0xC3};
    memcpy(start, first, sizeof first); memcpy(start + sizeof start - sizeof then, then, sizeof then);
    const unsigned char load[] = {0xFF, 0x81, 0x04, 0x06, 0, 0, 0xC7, 0x41, 0x08, 77, 0, 0, 0, 0xB0, 0x01, 0xC2, 0x04, 0x00};
    const unsigned char sow[] = {0x8B, 0x44, 0x24, 0x04, 0xA3, 0, 0, 0x7E, 0, 0xC3};
    memcpy(reinterpret_cast<void*>(pvzre::kInitAt), start, sizeof start); memcpy(reinterpret_cast<void*>(pvzre::kReadDemoAt), load, sizeof load); memcpy(reinterpret_cast<void*>(pvzre::kSeedAt), sow, sizeof sow);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(0x400000); auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(0x400100);
    nt->FileHeader.TimeDateStamp = kGameTimestamp; nt->OptionalHeader.AddressOfEntryPoint = kGameEntryRva; dos->e_lfanew = 0x100; dos->e_magic = IMAGE_DOS_SIGNATURE;
    Sleep(early); *reinterpret_cast<void* volatile*>(pvzre::kAppAt) = app;
    const int before = reinterpret_cast<int(__thiscall*)(void*)>(pvzre::kInitAt)(app);
    *seed = 5; char error[28]; const bool good = reinterpret_cast<bool(__thiscall*)(void*, void*)>(pvzre::kReadDemoAt)(app, error);
    printf("loaded %d before the start, %d in all, answer %d, seed %d %d\n", before, *count, good, *seed, *reinterpret_cast<int*>(0x7E0000));
    return 0;
}

int wmain(int argc, wchar_t** argv) {
    constexpr std::uintptr_t kFrom = 0x401000, kTo = 0x7F0000; constexpr std::uint32_t kUpdateFrame = 0x4577A0, kMoneyWorth = 0x436730;
    if (argc < 2 || reinterpret_cast<std::uintptr_t>(g_space) > kFrom || reinterpret_cast<std::uintptr_t>(g_space) + sizeof g_space < kTo) { puts("no memory at the game's place"); return 3; }
    if (argc > 2) return Play(_wtoi(argv[2]));
    HMODULE table = LoadLibraryExW(argv[1], nullptr, DONT_RESOLVE_DLL_REFERENCES);  // only to read the list; its start does not run
    auto** ends = reinterpret_cast<const pvzre::Replacement**>(GetProcAddress(table, "pvzre_table"));
    static std::uint32_t places[8192]; int count = 0;
    for (const pvzre::Replacement* r = ends[0] + 1; r < ends[1]; ++r) if (r->address) places[count++] = r->address;
    FreeLibrary(table);
    const unsigned char answer[] = {0xB8, 0xFF, 0xFF, 0xFF, 0xFF, 0xC3, 0x90, 0x90};
    for (int i = 0; i < count; ++i) memcpy(reinterpret_cast<void*>(places[i]), answer, sizeof answer);
    memcpy(reinterpret_cast<void*>(kUpdateFrame), answer, sizeof answer);
    if (!LoadLibraryW(argv[1])) { puts("the DLL does not load"); return 4; }
    int replaced = 0;
    for (int tries = 0; tries < 100 && replaced < count; ++tries) { Sleep(50); replaced = 0; for (int i = 0; i < count; ++i) replaced += *reinterpret_cast<unsigned char*>(places[i]) == 0xE9; }
    Sleep(100);
    int three = 3, kept = 0, worth = CallWithEax(kMoneyWorth, reinterpret_cast<int>(&three), &kept);
    static unsigned char app[0xA18]; *reinterpret_cast<int*>(app + 0x918) = 7;
    for (int i = 1; i <= 100; ++i) { *reinterpret_cast<int*>(app + 0x4E4) = i; reinterpret_cast<void(__thiscall*)(void*)>(kUpdateFrame)(app); }
    printf("%d of %d replaced, worth %d, register kept %d\n", replaced, count, worth, kept);
    return 0;
}
