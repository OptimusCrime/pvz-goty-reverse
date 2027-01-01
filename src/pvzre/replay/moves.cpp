// See moves.h.
#include "replay/moves.h"
#include "game_data.h"
#include "replay/seams.h"

#include <windows.h>
#include <cstdint>
#include <cstring>

namespace pvzre {
namespace {
constexpr unsigned kApp = 0x731C50, kWrittenX = 0x5E8, kWrittenY = 0x5EC, kMouseMove = 0x54FB90;
using MouseMove = bool(__thiscall*)(void* windows, int x, int y);

bool __fastcall OnlyWrittenMoves(void* windows, int, int x, int y) {
    static int lastX = 0, lastY = 0;  // of the recording: where the last written move went; it begins with 0, 0
    const char* app = GameVariable<const char* const>(kApp);
    const int nowX = *reinterpret_cast<const int*>(app + kWrittenX), nowY = *reinterpret_cast<const int*>(app + kWrittenY);
    if (nowX == lastX && nowY == lastY) return true;
    lastX = nowX; lastY = nowY;
    return reinterpret_cast<MouseMove>(kMouseMove)(windows, x, y);
}
}  // namespace

bool Moves_Attach() {
    g_moveMouse = [](void* windows, int x, int y) { return OnlyWrittenMoves(windows, 0, x, y); };
#ifdef PVZRE_OWN_PROGRAM
    return true;
#else
    constexpr unsigned char kCall = 0xE8;
    auto* call = reinterpret_cast<unsigned char*>(kHandsMoveOn); std::int32_t distance; std::memcpy(&distance, call + 1, 4);
    if (*call != kCall || kHandsMoveOn + 5 + distance != kMouseMove) return false;
    DWORD old;
    if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    distance = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(&OnlyWrittenMoves) - (kHandsMoveOn + 5)); std::memcpy(call + 1, &distance, 4);
    VirtualProtect(call, 5, old, &old); FlushInstructionCache(GetCurrentProcess(), call, 5);
    return true;
#endif
}
}  // namespace pvzre
