// See crash_log.h: outside of Windows the system tells of a failure by a signal.
#include "own_program/crash_log.h"

#include <dlfcn.h>
#include <execinfo.h>

#include <csignal>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <string>

namespace own_program {
namespace {
LogLine g_log = nullptr;

// Places are written from the program's start, as addr2line counts them. Not all that is called here is allowed in a signal, but the program is lost anyway.
void TellCrash(int signal, siginfo_t* what, void*) {
    std::signal(signal, SIG_DFL);
    void* places[62];
    const int count = backtrace(places, static_cast<int>(std::size(places)));
    Dl_info ours{}, its{};
    dladdr(reinterpret_cast<void*>(&LogCrashes), &ours);
    std::string stack;
    for (int i = 0; i < count; ++i) {
        if (!dladdr(places[i], &its) || its.dli_fbase != ours.dli_fbase) continue;
        char text[32];
        std::snprintf(text, sizeof text, " %zX", reinterpret_cast<std::uintptr_t>(places[i]) - reinterpret_cast<std::uintptr_t>(ours.dli_fbase));
        stack += text;
    }
    g_log("stopped: signal %d, memory %p; stack%s", signal, what->si_addr, stack.c_str());
    std::raise(signal);
}
}  // namespace

void LogCrashes(LogLine log) {
    g_log = log;
    struct sigaction action{};
    action.sa_sigaction = TellCrash;
    action.sa_flags = SA_SIGINFO;
    for (const int signal : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP}) sigaction(signal, &action, nullptr);
}
}  // namespace own_program
