// See clock.h.
#include "replay/clock.h"
#include "replay/seams.h"

#include <windows.h>
#include <cstdint>
#include <cstdio>

namespace pvzre {
namespace {
constexpr std::uint64_t kPerUpdate = 100000, kSomeTime = 133800000000000000ull;  // in units of 100 ns
struct Begin { std::uint64_t time; std::uint32_t programStart, unused; };
Begin g_begin{kSomeTime, 1735000000, 0};
std::wstring g_file;
const unsigned char* g_app = nullptr;
bool g_note = false, g_follow = false;

std::uint64_t Now() {
    constexpr unsigned kUpdates = 0x4E4;
    return g_begin.time + kPerUpdate * *reinterpret_cast<const std::uint32_t*>(g_app + kUpdates);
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
void Clock_BeforeUpdate(void* any) {
    if (g_app || (!g_note && !g_follow)) return;
    auto* app = static_cast<unsigned char*>(any); auto& start = *reinterpret_cast<std::uint32_t*>(app + kStartTimeOf);
    if (g_follow) start = g_begin.programStart;
    else {
        FILETIME now; GetSystemTimeAsFileTime(&now); g_begin = {(std::uint64_t{now.dwHighDateTime} << 32) | now.dwLowDateTime, start, 0};
        if (FILE* f = nullptr; !_wfopen_s(&f, g_file.c_str(), L"wb") && f) { fwrite(&g_begin, sizeof g_begin, 1, f); fclose(f); }
    }
    g_app = app; g_timeOfDay = Now; auto* slot = reinterpret_cast<void**>(kTimeSlot); DWORD before;
    if (VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &before)) { *slot = reinterpret_cast<void*>(TimeByUpdates); VirtualProtect(slot, sizeof *slot, before, &before); }
}
}  // namespace pvzre
