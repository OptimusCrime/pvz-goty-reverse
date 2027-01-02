// Locks between threads and between programs, threads, and counting that no other thread disturbs.
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>

#include "portable/functions.h"
#include "portable/handles.h"

namespace portable {
namespace {
// The game gives room for six addresses; only the first is used.
struct Section { std::recursive_mutex* lock; };
void MakeSection(Section* section) { section->lock = new std::recursive_mutex; }
void EndSection(Section* section) {
    delete section->lock;
    section->lock = nullptr;
}
void Enter(Section* section) { section->lock->lock(); }
void Leave(Section* section) { section->lock->unlock(); }

int CountUp(int* number) { return std::atomic_ref(*number).fetch_add(1) + 1; }
int CountDown(int* number) { return std::atomic_ref(*number).fetch_sub(1) - 1; }

// By its name a second start of the game would find the first. Nobody looks for it here yet.
struct NamedLock : Kept {};
void* MakeNamedLock(void*, int, const char*) { return Keep(std::make_unique<NamedLock>()); }

std::uint32_t ThreadNumber() { return static_cast<std::uint32_t>(std::hash<std::thread::id>{}(std::this_thread::get_id())) | 1; }  // never 0, which the game takes for none
constexpr int kOwnThread = -2, kOrdinary = 0;
void* ThisThread() { return reinterpret_cast<void*>(Word{kOwnThread}); }
int SetPriority(void*, int) { return 1; }  // the system shares its time as it likes
int Priority(void*) { return kOrdinary; }
}  // namespace

Functions LockFunctions() {
    static const Named kFunctions[] = {
        {"InitializeCriticalSection", MakeSection}, {"DeleteCriticalSection", EndSection}, {"EnterCriticalSection", Enter}, {"LeaveCriticalSection", Leave},
        {"InterlockedIncrement", CountUp}, {"InterlockedDecrement", CountDown}, {"CreateMutexA", MakeNamedLock},
        {"GetCurrentThreadId", ThreadNumber}, {"GetCurrentThread", ThisThread}, {"SetThreadPriority", SetPriority}, {"GetThreadPriority", Priority},
    };
    return kFunctions;
}
}  // namespace portable
