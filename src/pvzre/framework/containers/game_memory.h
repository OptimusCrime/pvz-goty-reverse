#pragma once
// Memory and errors of the original's library, as its strings, lists, maps and arrays use them.
#include <cstdint>
#include <cstring>
#include <new>

#include "framework/library.h"
#include "replace.h"

namespace pvzre::containers {
using Size = std::uint32_t;
inline constexpr Size kEnd = 0xFFFFFFFF;  // "up to the end" and "not found"

// The errors. None of them comes back.

struct ExceptionRecord { std::uint32_t table; const char* text; int ownsText; };
inline constexpr std::uint32_t kBadAllocTable = 0x6D6770, kBadAllocKind = 0x70C444;

inline void CheckPlace(bool good) {
    if (!good) Library_PlaceInvalid();
}
inline void ThrowNoMemory() {
    const char* text = nullptr; ExceptionRecord error;
    Library_ErrorConstructWithWords(&error, &text); error.table = kBadAllocTable;
    Library_Throw(&error, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(kBadAllocKind)));
}

// Room for so many records; an error when their bytes do not fit into a number.
template <class T> T* Allocate(Size count) {
    if (count > 0 && kEnd / count < sizeof(T)) ThrowNoMemory();
    return static_cast<T*>(Library_New(count * static_cast<Size>(sizeof(T))));
}
}  // namespace pvzre::containers
