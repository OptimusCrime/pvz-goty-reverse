#pragma once
// Checksums of the running game, one row for each update, to compare two runs of the same recorded session (docs/replaying.md).
#include <cstdint>
#include "game/records.h"

namespace pvzre {
struct TraceRow {
    std::uint32_t update, mode, sun;              // to read
    std::uint32_t random, board, challenge;       // checksums
    std::uint32_t zombies, plants, projectiles, coins, mowers, gridItems;
};
TraceRow TraceNow(const App* app);
}  // namespace pvzre
