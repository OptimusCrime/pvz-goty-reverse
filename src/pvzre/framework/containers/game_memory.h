#pragma once
// Memory and errors of the original's library, as its strings, lists, maps and arrays use them.
#include <cstdint>
#include <cstring>
#include <new>

#include "replace.h"

namespace pvzre::containers {
using Size = std::uint32_t;
inline constexpr Size kEnd = 0xFFFFFFFF;  // "up to the end" and "not found"

ORIGINAL(0x69FD92, void*, NewBytes, (Size bytes), STACK(0))      // ends in an error when there is no memory, never gives 0
ORIGINAL(0x69FD0A, void, DeleteBytes, (void* block), STACK(0))
// The errors. None of them comes back.
ORIGINAL(0x68EA67, void, TextTooLong, (), )
ORIGINAL(0x68EA9F, void, TextPlaceWrong, (), )
ORIGINAL(0x6A05B2, void, PlaceInvalid, (), )                     // a place (iterator) that does not belong here
ORIGINAL(0x69FE08, void*, Exception_Construct, (void* exception, const char* const* text), STACK(1) REG(ecx, 0))
ORIGINAL(0x6A7576, void, ThrowObject, (void* object, const void* kind), STACK(1) STACK(0))

struct ExceptionRecord { std::uint32_t table; const char* text; int ownsText; };
inline constexpr std::uint32_t kBadAllocTable = 0x6D6770, kBadAllocKind = 0x70C444;

inline void CheckPlace(bool good) {
    if (!good) PlaceInvalid();
}
inline void ThrowNoMemory() {
    const char* text = nullptr; ExceptionRecord error;
    Exception_Construct(&error, &text); error.table = kBadAllocTable;
    ThrowObject(&error, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(kBadAllocKind)));
}

// Room for so many records; an error when their bytes do not fit into a number.
template <class T> T* Allocate(Size count) {
    if (count > 0 && kEnd / count < sizeof(T)) ThrowNoMemory();
    return static_cast<T*>(NewBytes(count * static_cast<Size>(sizeof(T))));
}
}  // namespace pvzre::containers
