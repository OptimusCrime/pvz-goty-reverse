// What counts for a checksum: every field that is not an address and not the time of day. Which fields hold addresses was found by running
// the same level twice at different places in memory and comparing (17 levels and modes): in the records of the pools only the first two.
#include "replay/trace.h"
#include "game/tables.h"

namespace pvzre {
namespace {
struct Sum {  // FNV-1a, by words
    std::uint32_t value = 2166136261u;
    void Add(const void* from, unsigned bytes) {
        const auto* words = static_cast<const std::uint32_t*>(from);
        for (unsigned i = 0; i < bytes / 4; ++i) value = (value ^ words[i]) * 16777619u;
    }
};
template <class T> std::uint32_t SumOf(const Pool<T>& pool) {
    Sum sum;
    for (std::uint32_t i = 0; i < pool.used; ++i)
        if (pool.block[i].id >> 16) sum.Add(reinterpret_cast<const char*>(&pool.block[i]) + 8, sizeof(T) - 8);
    return sum.value;
}
}  // namespace

TraceRow TraceNow(const App* app) {
    TraceRow row{};
    row.update = static_cast<std::uint32_t>(app->updates);
    row.mode = static_cast<std::uint32_t>(app->mode);
    Sum random; random.Add(g_randomState, sizeof g_randomState); row.random = random.value;
    const Board* board = app->board;
    if (!board) return row;
    constexpr unsigned kFrom = 0x17C, kDay = 0x5634, kClock = 0x57A4;  // before: pools and parts; between: the time of day at the start; after: times of the clock
    Sum sum; sum.Add(reinterpret_cast<const char*>(board) + kFrom, kDay - kFrom); sum.Add(reinterpret_cast<const char*>(board) + kDay + 4, kClock - kDay - 4); row.board = sum.value;
    row.sun = static_cast<std::uint32_t>(board->sun);
    if (board->challenge) { Sum c; c.Add(reinterpret_cast<const char*>(board->challenge) + 8, 0xBC - 8); row.challenge = c.value; }
    row.zombies = SumOf(board->zombies); row.plants = SumOf(board->plants); row.projectiles = SumOf(board->projectiles);
    row.coins = SumOf(board->coins); row.mowers = SumOf(board->mowers); row.gridItems = SumOf(board->gridItems);
    return row;
}
}  // namespace pvzre
