// Memory that shows at once who writes behind a piece or uses it after it was given back (guarded_memory.h).
#include "framework/guarded_memory.h"
#if defined(PVZRE_OWN_PROGRAM) && defined(_WIN32)
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>
#include <windows.h>

namespace pvzre {
namespace {
constexpr std::size_t kPage = 0x1000, kAlign = 16;
constexpr std::size_t kClosedPages = 0x4000;    // given back and not yet used again
constexpr std::uint8_t kFresh = 0xCD, kBehind = 0xFD;
constexpr std::size_t kLargest = 0x40000;       // larger ones come from the library

struct Guard {
    std::mutex lock;
    std::uint8_t* room = nullptr;
    std::size_t pages = 0, used = 0;
    std::vector<std::uint32_t> sizes;           // by first page; 0: not in use
    std::vector<std::vector<std::size_t>> open;  // places that can be used again, by number of pages
    std::deque<std::pair<std::size_t, std::size_t>> closed;
    std::size_t closedPages = 0;

    Guard() : open(kLargest / kPage + 2) {
        for (std::size_t size = 0x30000000; !room && size > 0x4000000; size -= 0x4000000) {
            room = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, size, MEM_RESERVE, PAGE_NOACCESS));
            pages = size / kPage;
        }
        sizes.resize(room ? pages : 0);
    }
};
Guard& TheGuard() { static Guard* const guard = new Guard; return *guard; }
std::size_t RoomFor(std::size_t size) { return (size + kAlign - 1) / kAlign * kAlign; }
std::size_t PagesFor(std::size_t size) { return (RoomFor(size) + kPage - 1) / kPage; }
}  // namespace

bool GuardedMemory_IsOn() {
    static const bool isOn = [] { char value[4]; return GetEnvironmentVariableA("PVZRE_GUARD", value, sizeof value) != 0; }();
    return isOn;
}

void* GuardedMemory_New(std::size_t size) {
    if (!size) size = 1;
    if (size > kLargest) return nullptr;
    Guard& guard = TheGuard();
    const std::lock_guard hold(guard.lock);
    const std::size_t pages = PagesFor(size);
    std::size_t first;
    if (!guard.open[pages].empty()) {
        first = guard.open[pages].back();
        guard.open[pages].pop_back();
    } else {
        if (guard.used + pages + 1 > guard.pages) return nullptr;
        first = guard.used;
        guard.used += pages + 1;
    }
    std::uint8_t* const at = guard.room + first * kPage;
    if (!VirtualAlloc(at, pages * kPage, MEM_COMMIT, PAGE_READWRITE)) return nullptr;
    guard.sizes[first] = static_cast<std::uint32_t>(size);
    std::uint8_t* const block = at + pages * kPage - RoomFor(size);
    std::memset(block, kFresh, size);
    std::memset(block + size, kBehind, RoomFor(size) - size);
    return block;
}

bool GuardedMemory_Free(void* given) {
    Guard& guard = TheGuard();
    auto* const block = static_cast<std::uint8_t*>(given);
    if (!guard.room || block < guard.room || block >= guard.room + guard.pages * kPage) return false;
    const std::lock_guard hold(guard.lock);
    const std::size_t first = (block - guard.room) / kPage, size = guard.sizes[first];
    if (!size || block != guard.room + (first + PagesFor(size)) * kPage - RoomFor(size)) __debugbreak();  // not in use, or not its start
    for (std::size_t i = size; i < RoomFor(size); ++i) if (block[i] != kBehind) __debugbreak();            // written behind its end
    guard.sizes[first] = 0;
    VirtualFree(guard.room + first * kPage, PagesFor(size) * kPage, MEM_DECOMMIT);
    guard.closed.emplace_back(first, PagesFor(size));
    guard.closedPages += PagesFor(size);
    while (guard.closedPages > kClosedPages) {
        const auto [place, pages] = guard.closed.front();
        guard.closed.pop_front();
        guard.closedPages -= pages;
        guard.open[pages].push_back(place);
    }
    return true;
}

std::size_t GuardedMemory_Size(void* block) {
    Guard& guard = TheGuard();
    auto* const at = static_cast<std::uint8_t*>(block);
    if (!guard.room || at < guard.room || at >= guard.room + guard.pages * kPage) return _msize(block);
    const std::lock_guard hold(guard.lock);
    return guard.sizes[(at - guard.room) / kPage];
}
}  // namespace pvzre
#else
namespace pvzre {
bool GuardedMemory_IsOn() { return false; }
void* GuardedMemory_New(std::size_t) { return nullptr; }
bool GuardedMemory_Free(void*) { return false; }
std::size_t GuardedMemory_Size(void*) { return 0; }
}  // namespace pvzre
#endif
