#pragma once
// A moment as Windows keeps it: steps of 100 ns since 1601, in two halves.
#include <cstdint>

namespace portable {
struct WindowsTime {
    std::uint32_t low, high;
    static WindowsTime FromUnix(std::int64_t seconds, std::int64_t nanoseconds = 0) {
        constexpr std::int64_t kFrom1601To1970 = 11'644'473'600, kStepsASecond = 10'000'000, kNanosecondsAStep = 100;
        const auto steps = static_cast<std::uint64_t>((seconds + kFrom1601To1970) * kStepsASecond + nanoseconds / kNanosecondsAStep);
        return {static_cast<std::uint32_t>(steps), static_cast<std::uint32_t>(steps >> 32)};
    }
};
}  // namespace portable
