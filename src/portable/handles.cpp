// See handles.h.
#include "portable/handles.h"

#include <cstdint>
#include <map>
#include <mutex>

namespace portable {
namespace {
constexpr std::uintptr_t kStep = 4;  // as Windows counts them
std::mutex g_lock;
std::map<std::uintptr_t, std::unique_ptr<Kept>> g_kept;
std::uintptr_t g_last = 0;
}  // namespace

void* Keep(std::unique_ptr<Kept> thing) {
    const std::scoped_lock held(g_lock);
    g_last += kStep;
    g_kept.emplace(g_last, std::move(thing));
    return reinterpret_cast<void*>(g_last);
}
Kept* KeptBy(void* handle) {
    const std::scoped_lock held(g_lock);
    const auto found = g_kept.find(reinterpret_cast<std::uintptr_t>(handle));
    return found == g_kept.end() ? nullptr : found->second.get();
}
bool LetGo(void* handle) {
    std::unique_ptr<Kept> gone;  // ends outside of the lock
    const std::scoped_lock held(g_lock);
    const auto found = g_kept.find(reinterpret_cast<std::uintptr_t>(handle));
    if (found == g_kept.end()) return false;
    gone = std::move(found->second);
    g_kept.erase(found);
    return true;
}
}  // namespace portable
