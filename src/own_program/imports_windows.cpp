// See imports.h: the functions of Windows itself.
#include "own_program/imports.h"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <string>

#include "own_program/player_copy.h"
#include "own_program/silent_music.h"
#include "pvzre/game_data.h"

namespace own_program {
namespace {
std::string g_programPath;

// The game asks Windows about "itself"; its own file and its pictures for the pointer are meant.
HMODULE WINAPI ModuleOf(const char* name) { return name ? GetModuleHandleA(name) : reinterpret_cast<HMODULE>(pvzre::InPlayerCopy(kWhole.from)); }
DWORD WINAPI PathOfModule(HMODULE module, char* room, DWORD size) {
    if (module && module != ModuleOf(nullptr)) return GetModuleFileNameA(module, room, size);
    if (size == 0) return 0;
    const DWORD letters = std::min(static_cast<DWORD>(g_programPath.size()), size - 1);
    std::memcpy(room, g_programPath.data(), letters);
    room[letters] = 0;
    return letters;
}
#ifndef _M_IX86
// In 64 bits kernel32 does not hand these out, the compiler writes them itself.
LONG WINAPI CountUp(volatile LONG* number) { return InterlockedIncrement(number); }
LONG WINAPI CountDown(volatile LONG* number) { return InterlockedDecrement(number); }
LONG WINAPI Exchange(volatile LONG* number, LONG value) { return InterlockedExchange(number, value); }
LONG WINAPI ExchangeIfSame(volatile LONG* number, LONG value, LONG expected) { return InterlockedCompareExchange(number, value, expected); }
#endif
struct StandIn { const char* name; void* ours; };
const StandIn kStandIns[] = {
    {"GetModuleHandleA", reinterpret_cast<void*>(ModuleOf)},
    {"GetModuleFileNameA", reinterpret_cast<void*>(PathOfModule)},
#ifndef _M_IX86
    {"InterlockedIncrement", reinterpret_cast<void*>(CountUp)},
    {"InterlockedDecrement", reinterpret_cast<void*>(CountDown)},
    {"InterlockedExchange", reinterpret_cast<void*>(Exchange)},
    {"InterlockedCompareExchange", reinterpret_cast<void*>(ExchangeIfSame)},
    {"GetWindowLongA", reinterpret_cast<void*>(GetWindowLongPtrA)},  // the window keeps the address of the program
    {"SetWindowLongA", reinterpret_cast<void*>(SetWindowLongPtrA)},
    {"LoadLibraryA", reinterpret_cast<void*>(LoadLibraryOrSilentMusic)},
    {"FreeLibrary", reinterpret_cast<void*>(FreeLibraryOrSilentMusic)},
    {"GetProcAddress", reinterpret_cast<void*>(FunctionOrSilentMusic)},
#endif
};
}  // namespace

void* FindImport(const std::filesystem::path& gameFolder, const char* library, const Import& wanted) {
#ifndef _M_IX86
    if (_stricmp(library, "steam_api.dll") == 0) return SteamFunctionWithoutAnswers(wanted.name);
#endif
    const std::filesystem::path beside = gameFolder / library;
    std::error_code ignored;
    const HMODULE loaded = std::filesystem::exists(beside, ignored) ? LoadLibraryExW(beside.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH) : LoadLibraryA(library);
    if (!loaded) throw NoCopy(std::string(library) + " is missing.");
    if (!wanted.name) return reinterpret_cast<void*>(GetProcAddress(loaded, MAKEINTRESOURCEA(wanted.number)));
    for (const StandIn& standIn : kStandIns)
        if (std::strcmp(standIn.name, wanted.name) == 0) return standIn.ours;
    return reinterpret_cast<void*>(GetProcAddress(loaded, wanted.name));
}
void KeepProgramPath(const std::filesystem::path& program) { g_programPath = program.string(); }
bool FindsPictures() {
    constexpr int kGamesPointer = 104;
    const HINSTANCE game = ModuleOf(nullptr);
    return LoadIconA(game, "IDI_MAIN_ICON") && LoadCursorA(game, MAKEINTRESOURCEA(kGamesPointer));
}
}  // namespace own_program
