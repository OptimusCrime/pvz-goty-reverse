// See clock.h.
#include "replay/clock.h"
#include "framework/misc/windows_calls.h"
#include "replay/seams.h"
#include "system.h"
#include "replay/world.h"

#include <cstdint>
#include <cstdio>
#include "game_data.h"

namespace pvzre {
namespace {
constexpr std::uint64_t kPerUpdate = 100000, kSomeTime = 133800000000000000ull;  // in units of 100 ns
struct Begin { std::uint64_t time; std::uint32_t programStart, unused; };
Begin g_begin{kSomeTime, 1735000000, 0};
std::filesystem::path g_file;
const App* g_clocked = nullptr;
bool g_note = false, g_follow = false;

std::uint64_t Now() {
    return g_begin.time + kPerUpdate * static_cast<std::uint32_t>(g_clocked->updates);
}
struct WindowsTime { std::uint32_t low, high; };
void PVZRE_SYSTEM_CALL TimeByUpdates(WindowsTime* out) {
    const std::uint64_t now = Now();
    *out = {static_cast<std::uint32_t>(now), static_cast<std::uint32_t>(now >> 32)};
}
}  // namespace

void Clock_Note(const std::filesystem::path& file) { g_note = true; g_file = file; }
bool Clock_Follow(const std::filesystem::path& file) {
    g_follow = true; std::FILE* const f = OpenFile(file, "rb");
    if (!f) return false;
    Begin read{}; const bool good = fread(&read, sizeof read, 1, f) == 1; fclose(f);
    if (good) g_begin = read;
    return good;
}
void Clock_BeforeUpdate(App* app) {
    if (g_clocked || (!g_note && !g_follow)) return;
    if (g_follow) app->startedSecond = static_cast<int>(g_begin.programStart);
    else {
        WindowsTime now;
        windows::Call<void>(kTimeSlot, &now);
        g_begin = {std::uint64_t{now.high} << 32 | now.low, static_cast<std::uint32_t>(app->startedSecond), 0};
        if (std::FILE* const f = OpenFile(g_file, "wb")) {
            fwrite(&g_begin, sizeof g_begin, 1, f);
            fclose(f);
        }
    }
    g_clocked = app;
    g_timeOfDay = Now;
    World_Lead(kTimeSlot, reinterpret_cast<void*>(TimeByUpdates));
}
}  // namespace pvzre
