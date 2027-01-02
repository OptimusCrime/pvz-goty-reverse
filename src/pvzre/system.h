#pragma once
// The few things that our code needs of the system by itself, not through the original's table of imports.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>

#if defined(_M_IX86) || defined(_M_X64)
#include <intrin.h>
#elif defined(__x86_64__)
#include <x86intrin.h>
#endif

#ifdef _WIN32
#include <share.h>
#endif
#if defined(_WIN32) && !defined(PVZRE_PORTABLE)
#include <windows.h>
#endif
#ifdef PVZRE_PORTABLE
#include "portable/paths.h"
#endif

namespace pvzre {
// Null if it can not be opened.
inline std::FILE* OpenFile(const std::filesystem::path& path, const char* mode) {
#ifdef _WIN32
    return _wfsopen(path.c_str(), std::filesystem::path(mode).c_str(), _SH_DENYNO);  // as fopen: others may have the file open too
#else
    return std::fopen(path.c_str(), mode);
#endif
}
// A path as the game writes it.
inline std::filesystem::path PathOnDisk(const char* gamePath) {
#ifdef PVZRE_PORTABLE
    return portable::SystemPath(gamePath);
#else
    return gamePath;
#endif
}
// Counts up evenly and fast: the processor's own clock where a program may read it.
inline std::uint64_t ProcessorSteps() {
#if defined(_M_IX86) || defined(_M_X64) || defined(__x86_64__)
    return __rdtsc();
#else
    return static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
#endif
}
inline std::string GamePathOf(const std::filesystem::path& path) {
#ifdef PVZRE_PORTABLE
    return portable::GamePath(path);
#else
    return path.string();
#endif
}
inline std::uint64_t Milliseconds() { return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
inline void Pause() { std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
inline std::uint32_t ThreadNumber() {
#if defined(_WIN32) && !defined(PVZRE_PORTABLE)
    return GetCurrentThreadId();
#else
    return static_cast<std::uint32_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
#endif
}
}  // namespace pvzre
