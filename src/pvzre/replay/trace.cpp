// What counts for a checksum: every field that is not an address and not the time of day. Which fields hold addresses was found by running
// the same level twice at different places in memory and comparing (17 levels and modes): in the records of the pools only the first two.
#include "replay/trace.h"

#include <cstddef>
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
// What follows the two addresses at the beginning holds none, so it is the same in 64 bits. `size`: of the whole record in the original.
template <unsigned size, class T> std::uint32_t SumOf(const Pool<T>& pool) {
    constexpr unsigned kAddresses = 2 * sizeof(void*), kBytes = size - 2 * sizeof(std::uint32_t);
    static_assert(offsetof(T, id) < kAddresses + kBytes && offsetof(T, id) + 2 * sizeof(std::uint32_t) >= kAddresses + kBytes);  // nothing in between has become wider
    Sum sum;
    for (std::uint32_t i = 0; i < pool.used; ++i)
        if (pool.block[i].id >> 16) sum.Add(reinterpret_cast<const char*>(&pool.block[i]) + kAddresses, kBytes);
    return sum.value;
}
constexpr unsigned kZombie = 0x168, kPlant = 0x14C, kProjectile = 0x94, kCoin = 0xD8, kMower = 0x48, kGridItem = 0xEC, kChallenge = 0xBC;
}  // namespace

TraceRow TraceNow(const App* app) {
    TraceRow row{};
    row.update = static_cast<std::uint32_t>(app->updates);
    row.mode = static_cast<std::uint32_t>(app->mode);
    Sum random; random.Add(g_randomState, sizeof g_randomState); row.random = random.value;
    const Board* board = app->board;
    if (!board) return row;
    // before: pools and parts; between: the time of day at the start; after: times of the clock
    constexpr unsigned kFrom = offsetof(Board, paused), kDay = offsetof(Board, seed), kClock = offsetof(Board, drawStarted);
    static_assert(kDay - kFrom == 0x5634 - 0x17C && kClock - kFrom == 0x57A4 - 0x17C);  // as in the original, whatever the size of an address
    Sum sum; sum.Add(reinterpret_cast<const char*>(board) + kFrom, kDay - kFrom); sum.Add(reinterpret_cast<const char*>(board) + kDay + 4, kClock - kDay - 4); row.board = sum.value;
    row.sun = static_cast<std::uint32_t>(board->sun);
    if (board->challenge) { Sum c; c.Add(&board->challenge->dragging, kChallenge - 8); static_assert(sizeof(Challenge) - offsetof(Challenge, dragging) >= kChallenge - 8); row.challenge = c.value; }
    row.zombies = SumOf<kZombie>(board->zombies); row.plants = SumOf<kPlant>(board->plants); row.projectiles = SumOf<kProjectile>(board->projectiles);
    row.coins = SumOf<kCoin>(board->coins); row.mowers = SumOf<kMower>(board->mowers); row.gridItems = SumOf<kGridItem>(board->gridItems);
    return row;
}
}  // namespace pvzre
