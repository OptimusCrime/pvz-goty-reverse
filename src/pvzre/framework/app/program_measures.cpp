// How long the parts of the program take: a part marks its begin and its end, and F2 shows the sums (re/framework_widgets.md).
#include <intrin.h>

#include "framework/app/program_shared.h"
#include "framework/containers/game_maps.h"
#include "framework/containers/game_memory.h"

namespace pvzre {
using namespace misc;
std::int64_t PerfTimer_GetCPUSpeed();
namespace {
ORIGINAL(0x6A154C, int, Library_PrintReal, (char* room, const char* pattern, double number), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintPart, (char* room, const char* pattern, const char* name, int calls, double percent, int digits, double time, int meanDigits, double mean, int longestDigits, double longest),
         STACK(14) STACK(13) STACK(12) STACK(11) STACK(10) STACK(9) STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
struct TimeMark { const char* name; int unused; std::int64_t at; bool begins; };  // in steps of the processor's clock
struct MarkList { void* owner; TimeMark* first; TimeMark* behind; TimeMark* room; int Count() const { return static_cast<int>(behind - first); } };
struct PartTimes { const char* name; int unused; std::int64_t begun, steps; double time, longest; int depth, calls; };
static_assert(sizeof(TimeMark) == 0x18 && sizeof(PartTimes) == sizeof(containers::TimingRecord));

containers::TimingMap& g_parts = *reinterpret_cast<containers::TimingMap*>(0x7E2D18);
MarkList& g_marks = *reinterpret_cast<MarkList*>(0x7E2D08);  // looked at later, so that marking takes little time
int& g_markCount = *reinterpret_cast<int*>(0x731D6C);
int& g_markDepth = *reinterpret_cast<int*>(0x731D68);
std::uint64_t& g_begun = *reinterpret_cast<std::uint64_t*>(0x731328);
std::uint64_t& g_ownSteps = *reinterpret_cast<std::uint64_t*>(0x731330);  // what measuring itself took
double& g_timeOfAll = *reinterpret_cast<double*>(0x731D60);
bool& g_isMeasuring = *reinterpret_cast<bool*>(0x731D4D);

PartTimes& TimesAt(const containers::TimingMap::Place& place) { return reinterpret_cast<PartTimes&>(*place.Get()); }
int DigitsFor(double time) {
    constexpr double kShort = 0.01f;
    return time < kShort ? 6 : 3;
}
double Milliseconds(double steps, std::int64_t stepsInSecond) {
    constexpr double kInSecond = 1000.0;
    return steps * kInSecond / static_cast<double>(stepsInSecond);
}
}  // namespace

// A part that is called by itself counts from its outermost begin to its outermost end.
void Perf_AddRecord(const TimeMark* mark) {
    if (mark->begins) {
        containers::TimingMap::Added added;
        PartTimes& part = TimesAt(g_parts.Add(&added, {mark->name})->place);
        ++part.calls;
        if (++part.depth == 1) part.begun = mark->at;
        return;
    }
    containers::TimingMap::Place place;
    if (g_parts.Find(&place, mark->name)->IsAt(g_parts.End())) return;
    PartTimes& part = TimesAt(place);
    if (--part.depth != 0) return;
    const std::int64_t steps = mark->at - part.begun;
    part.steps += steps;
    if (static_cast<double>(steps) > part.longest) part.longest = static_cast<double>(steps);
}
REPLACE_VOID(0x5FCE00, 0, Perf_AddRecord, s0)

void Perf_CollateRecords() {
    const std::uint64_t begun = __rdtsc();
    for (int i = 0; i < g_markCount; ++i) {
        if (i >= g_marks.Count()) containers::PlaceInvalid();
        Perf_AddRecord(&g_marks.first[i]);
    }
    g_markCount = 0;
    g_ownSteps += __rdtsc() - begun;
}
REPLACE_VOID(0x5FD060, 0, Perf_CollateRecords, eax)

void Perf_Begin(bool startsLater) {
    g_parts.Clear();
    g_markCount = 0;
    g_markDepth = 0;
    g_ownSteps = 0;
    if (!startsLater) g_isMeasuring = true;
    g_begun = __rdtsc();
}
REPLACE_VOID(0x5FD130, 0, Perf_Begin, s0)

// From here on the parts hold milliseconds instead of steps.
void Perf_End() {
    const std::uint64_t now = __rdtsc();
    Perf_CollateRecords();
    g_isMeasuring = false;
    const std::int64_t stepsInSecond = PerfTimer_GetCPUSpeed();
    g_timeOfAll = Milliseconds(static_cast<double>(static_cast<std::int64_t>(now - g_begun - g_ownSteps)), stepsInSecond);
    for (auto place = g_parts.Begin(); !place.IsAt(g_parts.End()); place.Next()) {
        PartTimes& part = TimesAt(place);
        part.time = Milliseconds(static_cast<double>(part.steps), stepsInSecond);
        part.longest = Milliseconds(part.longest, stepsInSecond);
    }
}
REPLACE_VOID(0x5FD190, 0, Perf_End, eax)

bool Perf_IsOn() { return g_isMeasuring; }
REPLACE(0x5FD120, 0, Perf_IsOn, ecx)

Text* Perf_GetResults(Text* result) {
    constexpr int kRoom = 0x200;
    constexpr double kPercent = 100.0;
    char line[kRoom];
    LocalText words;
    Library_PrintReal(line, "Total Time: %.2f\n", g_timeOfAll);
    String_AppendC(&words, line);
    for (auto place = g_parts.Begin(); !place.IsAt(g_parts.End()); place.Next()) {
        const PartTimes& part = TimesAt(place);
        const double mean = part.time / part.calls;
        Library_PrintPart(line, "%s (%d calls, %.2f%% time): %.*f (%.*f avg, %.*f longest)\n", part.name, part.calls, part.time / g_timeOfAll * kPercent, DigitsFor(part.time), part.time, DigitsFor(mean), mean, DigitsFor(part.longest), part.longest);
        String_AppendC(&words, line);
    }
    return String_Copy(result, &words);
}
REPLACE(0x5FD2A0, 0, Perf_GetResults, s0)
}  // namespace pvzre
