// A program of our own that stands in for the game, to check that pvzre.dll joins a process rightly (tools/check_pvzre.py).
// It has memory where the game has its code. Every function that the DLL replaces is there a short one of ours that answers -1.
// Nothing of the game is in it. The check gives it the time stamp by which the DLL knows the game.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "replace.h"

// The program itself lies at 0x300000, this behind it, over all of the game's place.
#pragma section(".game", read)  // the linker makes it writable and executable
__declspec(allocate(".game")) unsigned char g_space[0x600000] = {1};

static int CallWithEax(std::uint32_t address, int eax, int* ebxKept) {
    int result, kept;
    __asm { push ebx __asm mov ebx, 1234 __asm mov eax, eax __asm mov eax, [eax] __asm call address __asm mov result, eax __asm mov kept, ebx __asm pop ebx }
    *ebxKept = kept == 1234;
    return result;
}

int wmain(int argc, wchar_t** argv) {
    constexpr std::uintptr_t kFrom = 0x401000, kTo = 0x7F0000; constexpr std::uint32_t kUpdateFrame = 0x4577A0, kMoneyWorth = 0x436730;
    if (argc < 2 || reinterpret_cast<std::uintptr_t>(g_space) > kFrom || reinterpret_cast<std::uintptr_t>(g_space) + sizeof g_space < kTo) { puts("no memory at the game's place"); return 3; }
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
