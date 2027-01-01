// See clock.h.
#include "replay/clock.h"
#include "replay/seams.h"

#include <windows.h>
#include <cstdint>
#include <cstdio>
#include "game_data.h"

namespace pvzre {
namespace {
constexpr std::uint64_t kPerUpdate = 100000, kSomeTime = 133800000000000000ull;  // in units of 100 ns
struct Begin { std::uint64_t time; std::uint32_t programStart, unused; };
Begin g_begin{kSomeTime, 1735000000, 0};
std::wstring g_file;
const App* g_app = nullptr;
bool g_note = false, g_follow = false;

std::uint64_t Now() {
    return g_begin.time + kPerUpdate * static_cast<std::uint32_t>(g_app->updates);
}
void WINAPI TimeByUpdates(FILETIME* out) {
    const std::uint64_t now = Now();
    out->dwLowDateTime = static_cast<DWORD>(now); out->dwHighDateTime = static_cast<DWORD>(now >> 32);
}
}  // namespace

void Clock_Note(const std::wstring& file) { g_note = true; g_file = file; }
bool Clock_Follow(const std::wstring& file) {
    g_follow = true; FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f) return false;
    Begin read{}; const bool good = fread(&read, sizeof read, 1, f) == 1; fclose(f);
    if (good) g_begin = read;
    return good;
}
void Clock_BeforeUpdate(App* app) {
    if (g_app || (!g_note && !g_follow)) return;
    if (g_follow) app->startedSecond = static_cast<int>(g_begin.programStart);
    else {
        FILETIME now; GetSystemTimeAsFileTime(&now); g_begin = {(std::uint64_t{now.dwHighDateTime} << 32) | now.dwLowDateTime, static_cast<std::uint32_t>(app->startedSecond), 0};
        if (FILE* f = nullptr; !_wfopen_s(&f, g_file.c_str(), L"wb") && f) { fwrite(&g_begin, sizeof g_begin, 1, f); fclose(f); }
    }
    g_app = app; g_timeOfDay = Now; auto* slot = static_cast<void**>(WindowsFunction(kTimeSlot)); DWORD before;
    if (VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &before)) { *slot = reinterpret_cast<void*>(TimeByUpdates); VirtualProtect(slot, sizeof *slot, before, &before); }
}
}  // namespace pvzre
