#pragma once
// The errors the containers end in: a text and the address of the table that says which kind of error it is.
#include "layout.h"
#include "framework/library.h"
#include "game_string.h"

namespace pvzre::containers {
struct LogicError {
    std::uint32_t table; const char* what; int ownsWhat;  // the library's plain exception
    String message;
};
static_assert(In32Bits(sizeof(LogicError) == 0x28));
inline constexpr std::uint32_t kLogicErrorTable = 0x6D677C, kLengthErrorTable = 0x6D6788, kOutOfRangeTable = 0x6D6794;
inline constexpr int kFreeBlock = 1;  // taken down together with the block it lies in
inline constexpr std::uint32_t kLengthErrorKind = 0x70C49C, kOutOfRangeKind = 0x70C510;


inline LogicError* ConstructError(LogicError* error, const String& message, std::uint32_t table) {
    Library_ErrorConstruct(error); error->table = kLogicErrorTable;
    new (&error->message) String(message);
    error->table = table;
    return error;
}
inline LogicError* CopyError(LogicError* error, const LogicError& other, std::uint32_t table) {
    Library_ErrorCopy(error, &other); error->table = kLogicErrorTable;
    new (&error->message) String(other.message);
    error->table = table;
    return error;
}
inline void DestructError(LogicError* error) {
    error->table = kLogicErrorTable; error->message.Tidy(true, 0);
    Library_ErrorDestruct(error);
}
inline void ThrowError(const char* text, std::uint32_t table, std::uint32_t kind) {
    const String message(text); alignas(LogicError) unsigned char room[sizeof(LogicError)];
    Library_Throw(ConstructError(reinterpret_cast<LogicError*>(room), message, table), reinterpret_cast<const void*>(static_cast<std::uintptr_t>(kind)));
}
// A container would get more records than an address can count.
inline void ThrowTooLong(const char* text) { ThrowError(text, kLengthErrorTable, kLengthErrorKind); }
}  // namespace pvzre::containers
