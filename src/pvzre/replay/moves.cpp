// See moves.h.
#include "replay/moves.h"
#include "game_data.h"
#include "replay/seams.h"

#ifndef PVZRE_OWN_PROGRAM
#include <windows.h>
#endif
#include <cstdint>
#include <cstring>
#include "framework/app/program_record.h"
#include "game/tables.h"

namespace pvzre {
bool WidgetManager_MouseMove(WidgetManager* manager, int x, int y);

namespace {
bool OnlyWrittenMoves(WidgetManager* windows, int x, int y) {
    static int lastX = 0, lastY = 0;  // of the recording: where the last written move went; it begins with 0, 0
    const auto* const program = reinterpret_cast<const Program*>(g_app);
    const int nowX = program->mouseX, nowY = program->mouseY;
    if (nowX == lastX && nowY == lastY) return true;
    lastX = nowX; lastY = nowY;
#ifdef PVZRE_OWN_PROGRAM
    return WidgetManager_MouseMove(windows, x, y);
#else
    return reinterpret_cast<bool(__thiscall*)(WidgetManager*, int, int)>(kMouseMove)(windows, x, y);
#endif
}
#ifndef PVZRE_OWN_PROGRAM
bool __fastcall AsTheOriginalCalls(WidgetManager* windows, int, int x, int y) { return OnlyWrittenMoves(windows, x, y); }
#endif
}  // namespace

bool Moves_Attach() {
    g_moveMouse = [](void* windows, int x, int y) { return OnlyWrittenMoves(static_cast<WidgetManager*>(windows), x, y); };
#ifdef PVZRE_OWN_PROGRAM
    return true;
#else
    constexpr unsigned char kCall = 0xE8;
    auto* call = reinterpret_cast<unsigned char*>(kHandsMoveOn); std::int32_t distance; std::memcpy(&distance, call + 1, 4);
    if (*call != kCall || kHandsMoveOn + 5 + distance != kMouseMove) return false;
    DWORD old;
    if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    distance = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(&AsTheOriginalCalls) - (kHandsMoveOn + 5)); std::memcpy(call + 1, &distance, 4);
    VirtualProtect(call, 5, old, &old); FlushInstructionCache(GetCurrentProcess(), call, 5);
    return true;
#endif
}
}  // namespace pvzre
