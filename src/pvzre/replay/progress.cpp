// See progress.h.
#include "replay/hook.h"
#include "system.h"
#include "replay/progress.h"
#include "replay/seams.h"
#if defined(_WIN32) && !defined(PVZRE_OWN_PROGRAM)
#include <windows.h>
#endif

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <map>
#include "framework/app/program_record.h"

namespace pvzre {
Real SexyAppBase_GetLoadingThreadProgress(Program* program);

namespace {
using Progress = Step<kProgressAt, SexyAppBase_GetLoadingThreadProgress>;
// One answer for each update, however often it is asked: drawing asks too, and how often is drawn while loading is up to the computer.
struct Answer { std::uint32_t update, kind; Real value; };
FILE* g_noted = nullptr;
bool g_follow = false;
std::map<std::uint32_t, Real> g_list;
constexpr std::uint32_t kEnd = 1;  // `kind` of the row that says at which update the thread had ended
std::uint32_t g_endedAt = 0; unsigned char g_copy = 0; bool g_led = false;
void LeadTitle([[maybe_unused]] const Program* program) {
    g_led = true;
    g_loadingEnded = &g_copy;
#ifndef PVZRE_OWN_PROGRAM
    constexpr std::uint32_t kThreadEnded = offsetof(Program, loadingEnded);
    auto* place = reinterpret_cast<std::uint32_t*>(kTitleLooksAt + 2); DWORD old;  // cmp [app + distance], bl
    if (*place != kThreadEnded || !VirtualProtect(place, 4, PAGE_EXECUTE_READWRITE, &old)) return;  // the original's title is not there
    *place = static_cast<std::uint32_t>(&g_copy - reinterpret_cast<const unsigned char*>(program)); VirtualProtect(place, 4, old, &old); FlushInstructionCache(GetCurrentProcess(), place, 4);
#endif
}

Real ProgressInTime(Program* program) {
    const std::uint32_t now = static_cast<std::uint32_t>(program->updates);
    if (g_follow) {
        const auto after = g_list.upper_bound(now);
        if (g_list.empty()) return (std::min)(1.0, now / 200.0);
        return after == g_list.begin() ? 0.0_r : std::prev(after)->second;
    }
    static Answer last{0xFFFFFFFF, 0, 0};
    if (last.update != now) { last = {now, 0, Progress::GoOn(program)}; if (g_noted) { fwrite(&last, sizeof last, 1, g_noted); fflush(g_noted); } }
    return last.value;
}
}  // namespace

bool Progress_Note(const std::filesystem::path& file) { return (g_noted = OpenFile(file, "wb")) != nullptr; }
int Progress_Follow(const std::filesystem::path& file) {
    g_follow = true; std::FILE* const f = OpenFile(file, "rb");
    if (!f) return -1;
    for (Answer a; fread(&a, sizeof a, 1, f) == 1;) if (a.kind == kEnd) g_endedAt = a.update; else g_list[a.update] = a.value;
    fclose(f); return static_cast<int>(g_list.size());
}
void Progress_BeforeUpdate(Program* program) {
    const std::uint32_t now = static_cast<std::uint32_t>(program->updates);
    const volatile bool* const ended = &program->loadingEnded;
    if (!g_led) LeadTitle(program);
    if (g_copy) return;
    if (g_follow && g_endedAt) {
        if (now < g_endedAt) return;
        for (int i = 0; i < 30000 && !*ended; ++i) Pause();  // it has nothing to wait for any more
    } else if (!*ended) return;
    g_copy = 1;
    if (g_noted) { const Answer a{now, kEnd, 1}; fwrite(&a, sizeof a, 1, g_noted); fflush(g_noted); }
}
void Progress_Attach() { Progress::In(ProgressInTime); }
}  // namespace pvzre
