// The time, and waiting.
#include <chrono>
#include <cstdint>
#include <thread>

#include "portable/functions.h"
#include "portable/windows_time.h"

namespace portable {
namespace {
using Clock = std::chrono::steady_clock;

// Milliseconds since the computer was started, as Windows counts them; the game takes its random numbers' beginning from it.
std::uint32_t Milliseconds() { return static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count()); }
int Counter(std::int64_t* now) {
    *now = Clock::now().time_since_epoch().count();
    return 1;
}
int CountsASecond(std::int64_t* rate) {
    static_assert(Clock::period::num == 1);
    *rate = Clock::period::den;
    return 1;
}
void Wait(int milliseconds) {
    if (milliseconds <= 0) std::this_thread::yield();
    else std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}
int FineTime(int) { return 0; }  // finer steps of the clock: there are none to ask for

void TimeOfDay(WindowsTime* now) {
    const auto sinceUnix = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    *now = WindowsTime::FromUnix(sinceUnix / 1'000'000'000, sinceUnix % 1'000'000'000);
}
}  // namespace

Functions ClockFunctions() {
    static const Named kFunctions[] = {
        {"GetTickCount", Milliseconds}, {"timeGetTime", Milliseconds}, {"QueryPerformanceCounter", Counter}, {"QueryPerformanceFrequency", CountsASecond},
        {"Sleep", Wait}, {"timeBeginPeriod", FineTime}, {"timeEndPeriod", FineTime}, {"GetSystemTimeAsFileTime", TimeOfDay},
    };
    return kFunctions;
}
}  // namespace portable
