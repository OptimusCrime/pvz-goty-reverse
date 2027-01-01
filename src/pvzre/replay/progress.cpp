// See progress.h.
#include "replay/hook.h"
#include "replay/progress.h"
#include "replay/seams.h"

#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <map>

namespace pvzre {
namespace {
double(__thiscall* g_progress)(void*) = reinterpret_cast<double(__thiscall*)(void*)>(kProgressAt);
// One answer for each update, however often it is asked: drawing asks too, and how often is drawn while loading is up to the computer.
struct Answer { std::uint32_t update, kind; double value; };
FILE* g_noted = nullptr;
bool g_follow = false;
std::map<std::uint32_t, double> g_list;
constexpr std::uint32_t kEnd = 1;  // `kind` of the row that says at which update the thread had ended
std::uint32_t g_endedAt = 0; unsigned char g_copy = 0; bool g_led = false;
void LeadTitle(const unsigned char* app) {
    auto* place = reinterpret_cast<std::uint32_t*>(kTitleLooksAt + 2); DWORD old;  // cmp [app + distance], bl
    g_led = true;
    g_loadingEnded = &g_copy;
    if (*place != kThreadEnded || !VirtualProtect(place, 4, PAGE_EXECUTE_READWRITE, &old)) return;  // the original's title is not there
    *place = static_cast<std::uint32_t>(&g_copy - app); VirtualProtect(place, 4, old, &old); FlushInstructionCache(GetCurrentProcess(), place, 4);
}

double __fastcall ProgressInTime(void* app) {
    constexpr unsigned kUpdates = 0x4E4;
    const std::uint32_t now = *reinterpret_cast<const std::uint32_t*>(static_cast<const char*>(app) + kUpdates);
    if (g_follow) {
        const auto after = g_list.upper_bound(now);
        if (g_list.empty()) return (std::min)(1.0, now / 200.0);
        return after == g_list.begin() ? 0 : std::prev(after)->second;
    }
    static Answer last{0xFFFFFFFF, 0, 0};
    if (last.update != now) { last = {now, 0, g_progress(app)}; if (g_noted) { fwrite(&last, sizeof last, 1, g_noted); fflush(g_noted); } }
    return last.value;
}
}  // namespace

bool Progress_Note(const std::wstring& file) { return !_wfopen_s(&g_noted, file.c_str(), L"wb") && g_noted; }
int Progress_Follow(const std::wstring& file) {
    g_follow = true; FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f) return -1;
    for (Answer a; fread(&a, sizeof a, 1, f) == 1;) if (a.kind == kEnd) g_endedAt = a.update; else g_list[a.update] = a.value;
    fclose(f); return static_cast<int>(g_list.size());
}
void Progress_BeforeUpdate(void* any) {
    constexpr unsigned kUpdates = 0x4E4;
    auto* app = static_cast<unsigned char*>(any); const std::uint32_t now = *reinterpret_cast<const std::uint32_t*>(app + kUpdates);
    volatile unsigned char* ended = app + kThreadEnded;
    if (!g_led) LeadTitle(app);
    if (g_copy) return;
    if (g_follow && g_endedAt) {
        if (now < g_endedAt) return;
        for (int i = 0; i < 30000 && !*ended; ++i) Sleep(1);  // it has nothing to wait for any more
    } else if (!*ended) return;
    g_copy = 1;
    if (g_noted) { const Answer a{now, kEnd, 1}; fwrite(&a, sizeof a, 1, g_noted); fflush(g_noted); }
}
void Progress_Attach() { Hook(reinterpret_cast<void**>(&g_progress), reinterpret_cast<void*>(ProgressInTime)); }
}  // namespace pvzre
