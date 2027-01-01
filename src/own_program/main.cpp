// pvz.exe: keeps the addresses of the original program free before Windows puts anything there, then hands over to pvz_game.dll.
//
//   pvz.exe                        play
//   pvz.exe --prepare <folder>     only read the player's copy and say whether it can be used (tools/check_own_program.py)
#include <windows.h>
#include <shellapi.h>
#include <cstdint>
#include <cwchar>

// This program lies at 0x300000 (CMakeLists.txt); this room behind it covers 0x400000 to 0x81E000, whatever the size of the program itself.
#pragma bss_seg(".game")
static std::uint8_t g_room[0x600000];
#pragma bss_seg()

namespace {
constexpr std::uintptr_t kFrom = 0x400000, kTo = 0x81E000;

bool IsRoomRight() {
    const auto start = reinterpret_cast<std::uintptr_t>(g_room);
    return start <= kFrom && start + sizeof g_room >= kTo;
}
}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, wchar_t*, int) {
    constexpr int kNoRoom = 2, kNoGame = 3;
    if (!IsRoomRight()) return kNoRoom;
    const HMODULE game = LoadLibraryW(L"pvz_game.dll");
    if (!game) {
        MessageBoxW(nullptr, L"pvz_game.dll must lie beside this program.", L"Plants vs. Zombies", MB_ICONERROR);
        return kNoGame;
    }
    int count = 0;
    wchar_t** const words = CommandLineToArgvW(GetCommandLineW(), &count);
    if (words && count == 3 && std::wcscmp(words[1], L"--prepare") == 0) {
        const auto prepare = reinterpret_cast<int(__cdecl*)(const wchar_t*)>(reinterpret_cast<void*>(GetProcAddress(game, "pvz_prepare")));
        return prepare ? prepare(words[2]) : kNoGame;
    }
    const auto play = reinterpret_cast<int(__cdecl*)()>(reinterpret_cast<void*>(GetProcAddress(game, "pvz_play")));
    return play ? play() : kNoGame;
}
