// See crash_log.h.
#include "own_program/crash_log.h"

#include <windows.h>
#include <cstdint>
#include <span>
#include <string>

namespace own_program {
namespace {
LogLine g_log = nullptr;

// Our DLL's code; its places are written from its start, as the linker's map counts them.
struct OurCode {
    std::uintptr_t start = 0, end = 0;
    bool Has(std::uintptr_t place) const { return place >= start && place < end; }
};
OurCode FindOurCode() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const wchar_t*>(&LogCrashes), &self);
    const auto start = reinterpret_cast<std::uintptr_t>(self);
    const auto* const head = reinterpret_cast<const IMAGE_NT_HEADERS*>(start + reinterpret_cast<const IMAGE_DOS_HEADER*>(self)->e_lfanew);
    return {start, start + head->OptionalHeader.BaseOfCode + head->OptionalHeader.SizeOfCode};
}

// Everything on the stack that could be a way back into our code. Some of it is left over from earlier calls.
std::string WaysBack(const OurCode& ours, std::uintptr_t stackTop) {
    constexpr int kMostNamed = 40;
    const auto* const info = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    const auto* const from = reinterpret_cast<const std::uintptr_t*>(stackTop);
    const auto* const to = static_cast<const std::uintptr_t*>(info->StackBase);
    std::string ways;
    int named = 0;
    for (const std::uintptr_t word : std::span(from, to)) {
        if (!ours.Has(word)) continue;
        char text[16];
        wsprintfA(text, " %X", static_cast<unsigned>(word - ours.start));
        ways += text;
        if (++named == kMostNamed) break;
    }
    return ways;
}

LONG WINAPI TellCrash(EXCEPTION_POINTERS* stop) {
    static LONG told = 0;
    constexpr LONG kMostTold = 5;
    const EXCEPTION_RECORD& what = *stop->ExceptionRecord;
    const bool isFailure = what.ExceptionCode == EXCEPTION_ACCESS_VIOLATION || what.ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION || what.ExceptionCode == EXCEPTION_BREAKPOINT || what.ExceptionCode == EXCEPTION_INT_DIVIDE_BY_ZERO;
    if (!isFailure || InterlockedIncrement(&told) > kMostTold) return EXCEPTION_CONTINUE_SEARCH;
    const CONTEXT& state = *stop->ContextRecord;
    const OurCode ours = FindOurCode();
    const auto at = reinterpret_cast<std::uintptr_t>(what.ExceptionAddress);
    const auto touched = what.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && what.NumberParameters > 1 ? what.ExceptionInformation[1] : 0;
    g_log("stopped: %08X at %s%X, memory %X; eax %X ebx %X ecx %X edx %X esi %X edi %X; stack%s", what.ExceptionCode, ours.Has(at) ? "our " : "", ours.Has(at) ? at - ours.start : at, touched,
        state.Eax, state.Ebx, state.Ecx, state.Edx, state.Esi, state.Edi, WaysBack(ours, state.Esp).c_str());
    return EXCEPTION_CONTINUE_SEARCH;
}
}  // namespace

void LogCrashes(LogLine log) {
    g_log = log;
    AddVectoredExceptionHandler(1, TellCrash);  // before the one that tells the player of a missing part; Windows' filter for failures the game replaces with its own
}
}  // namespace own_program
