#pragma once
// The errors the containers end in: a text and the address of the table that says which kind of error it is.
#include "game_string.h"

namespace pvzre::containers {
struct LogicError {
    std::uint32_t table; const char* what; int ownsWhat;  // the library's plain exception
    String message;
};
static_assert(sizeof(LogicError) == 0x28);
inline constexpr std::uint32_t kLogicErrorTable = 0x6D677C, kLengthErrorTable = 0x6D6788, kOutOfRangeTable = 0x6D6794;
inline constexpr int kFreeBlock = 1;  // taken down together with the block it lies in
inline constexpr std::uint32_t kLengthErrorKind = 0x70C49C, kOutOfRangeKind = 0x70C510;

ORIGINAL(0x69FDF7, void*, Exception_ConstructEmpty, (void* exception), REG(ecx, 0))
ORIGINAL(0x69FE78, void*, Exception_Copy, (void* exception, const void* other), STACK(1) REG(ecx, 0))
ORIGINAL(0x69FED5, void, Exception_Destruct, (void* exception), REG(ecx, 0))

inline LogicError* ConstructError(LogicError* error, const String& message, std::uint32_t table) {
    Exception_ConstructEmpty(error); error->table = kLogicErrorTable;
    new (&error->message) String(message);
    error->table = table;
    return error;
}
inline LogicError* CopyError(LogicError* error, const LogicError& other, std::uint32_t table) {
    Exception_Copy(error, &other); error->table = kLogicErrorTable;
    new (&error->message) String(other.message);
    error->table = table;
    return error;
}
inline void DestructError(LogicError* error) {
    error->table = kLogicErrorTable; error->message.Tidy(true, 0);
    Exception_Destruct(error);
}
inline void ThrowError(const char* text, std::uint32_t table, std::uint32_t kind) {
    const String message(text); alignas(LogicError) unsigned char room[sizeof(LogicError)];
    ThrowObject(ConstructError(reinterpret_cast<LogicError*>(room), message, table), reinterpret_cast<const void*>(static_cast<std::uintptr_t>(kind)));
}
// A container would get more records than an address can count.
inline void ThrowTooLong(const char* text) { ThrowError(text, kLengthErrorTable, kLengthErrorKind); }
}  // namespace pvzre::containers
