#pragma once
// The C and C++ library of the original, each function once under one name.
// With PVZRE_OWN_PROGRAM, for the program of its own (docs/own_program.md), they are plain functions that call today's library: library_own.cpp.
//
// Memory, files and random numbers belong together: what the original's library gave out goes back to it, because the parts that are not ours use the same.
#include <csetjmp>
#include <cstddef>
#include <cstdint>
#include "replace.h"

#ifdef PVZRE_OWN_PROGRAM
#pragma push_macro("ORIGINAL")
#undef ORIGINAL
#define ORIGINAL(address, result, name, parameters, places) result name parameters;
#endif

namespace pvzre {
struct LibraryDate { int second, minute, hour, day, month, year, weekday, dayOfYear, summerTime; };  // month from 0, year from 1900

// Memory
ORIGINAL(0x69FD92, void*, Library_New, (std::size_t size), STACK(0))  // ends in an error when there is no memory, never gives 0
ORIGINAL(0x69FD0A, void, Library_Delete, (void* block), STACK(0))
ORIGINAL(0x68EAD7, void*, Library_NewArray, (std::size_t size), STACK(0))
ORIGINAL(0x6A00DB, void, Library_DeleteArray, (void* block), STACK(0))
ORIGINAL(0x6A53BD, void, Library_Free, (void* block), STACK(0))
ORIGINAL(0x6A67C4, void*, Library_Resize, (void* block, std::size_t size), STACK(1) STACK(0))
ORIGINAL(0x6A0C42, void, Library_DestroyEach, (void* first, int size, int count, void* destroy), STACK(3) STACK(2) STACK(1) STACK(0))

// Files
ORIGINAL(0x6A0FA1, void*, Library_OpenFile, (const char* path, const char* mode), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Library_CloseFile, (void* file), STACK(0))
ORIGINAL(0x6A134B, int, Library_ReadFile, (void* room, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A14CA, int, Library_WriteFile, (const void* from, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A1671, int, Library_SeekFile, (void* file, int distance, int origin), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A1893, int, Library_TellFile, (void* file), STACK(0))
ORIGINAL(0x6A4B8F, int, Library_FileAtEnd, (void* file), STACK(0))
ORIGINAL(0x6A5047, char*, Library_ReadLine, (char* room, int letters, void* file), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A58FC, int, Library_ReadLetter, (void* file), STACK(0))
ORIGINAL(0x6A553C, int, Library_UnreadLetter, (int letter, void* file), STACK(1) STACK(0))
ORIGINAL(0x6A4B6F, int, Library_ReadTwoNumbers, (void* file, const char* pattern, int* first, int* second), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A4B6F, int, Library_ReadLetterAndNumber, (void* file, const char* pattern, char* letter, int* number), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A2696, int, Library_WriteLogLine, (void* file, const char* pattern, const char* words, const char* time, std::uint32_t moment), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A6543, int, Library_MakeFolder, (const char* path), STACK(0))
ORIGINAL(0x6C0512, int, Library_RemoveFolder, (const char* path), STACK(0))
ORIGINAL(0x6C03DA, int, Library_ChangeFolder, (const char* path), STACK(0))
ORIGINAL(0x6A677B, char*, Library_CurrentFolder, (char* room, int letters), STACK(1) STACK(0))

// Letters and texts
ORIGINAL(0x6A07BB, int, Library_IsLetter, (int letter), STACK(0))
ORIGINAL(0x6A093A, int, Library_IsDigit, (int letter), STACK(0))
ORIGINAL(0x6A0AC3, int, Library_IsLetterOrDigit, (int letter), STACK(0))
ORIGINAL(0x6A0A3F, int, Library_IsBlank, (int letter), STACK(0))
ORIGINAL(0x6A65F8, int, Library_IsBlankWide, (int letter), STACK(0))
ORIGINAL(0x6A2514, int, Library_ToUpper, (int letter), STACK(0))
ORIGINAL(0x6A2987, int, Library_ToLower, (int letter), STACK(0))
ORIGINAL(0x6A0DB3, int, Library_CompareNoCase, (const char* a, const char* b), STACK(1) STACK(0))
ORIGINAL(0x6A1BC6, int, Library_CompareStartNoCase, (const char* a, const char* b, int letters), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A19B0, char*, Library_CopyLetters, (char* to, const char* from, std::size_t most), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A5C25, char*, Library_NextWord, (char* text, const char* between), STACK(1) STACK(0))
ORIGINAL(0x6A502D, int, Library_WideLength, (const char16_t* letters), STACK(0))
ORIGINAL(0x6A0E1B, int, Library_ToNumber, (const char* letters), STACK(0))

// Texts by a pattern (sprintf, sscanf)
ORIGINAL(0x6A154C, int, Library_PrintNumber, (char* room, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintAddress, (char* room, const char* pattern, const void* address), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintReal, (char* room, const char* pattern, double number), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintWord, (char* room, const char* pattern, const char* word), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintPart, (char* room, const char* pattern, const char* name, int calls, double percent, int digits, double time, int meanDigits, double mean, int longestDigits, double longest),
         STACK(14) STACK(13) STACK(12) STACK(11) STACK(10) STACK(9) STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A2679, int, Library_PrintList, (char* room, int letters, const char* pattern, const void* arguments), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0B5D, int, Library_ScanOne, (const char* text, const char* pattern, void* value), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0B5D, int, Library_ScanTwo, (const char* text, const char* pattern, int* first, int* second), STACK(3) STACK(2) STACK(1) STACK(0))

// Time, random numbers, calculation
ORIGINAL(0x6A05C2, int, Library_Seconds, (int* maybe), STACK(0))
ORIGINAL(0x6A209A, std::int64_t, Library_LongSeconds, (std::int64_t* maybe), STACK(0))
ORIGINAL(0x6A211F, int, Library_LocalDate, (LibraryDate* date, const std::int64_t* seconds), STACK(1) STACK(0))
ORIGINAL(0x6A60A1, char*, Library_TimeOfDay, (char* room), STACK(0))
ORIGINAL(0x6A20EB, void, Library_SeedRandom, (std::uint32_t seed), STACK(0))
ORIGINAL(0x6A20FD, int, Library_Random, (), )
ORIGINAL(0x6A2BA0, double, Library_Cos, (double angle), STACK(1) STACK(0))
ORIGINAL(0x6A45D0, double, Library_Sin, (double angle), STACK(1) STACK(0))
ORIGINAL(0x6A6C70, double, Library_Logarithm10, (double number), STACK(1) STACK(0))
ORIGINAL(0x6A69E0, double, Library_Power, (double base, double exponent), STACK(3) STACK(2) STACK(1) STACK(0))

// The program and its errors
ORIGINAL(0x6A1EC4, void, Library_Exit, (int code), STACK(0))
ORIGINAL(0x6A2083, int, Library_AtEnd, (std::uintptr_t function), STACK(0))
ORIGINAL(0x6A5B27, int, Library_StartThread, (void* function, int stack, void* argument), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A6DC0, void, Library_GoBack, (std::jmp_buf* back, int answer), STACK(1) STACK(0))
ORIGINAL(0x68EA67, void, Library_TextTooLong, (), )
ORIGINAL(0x68EA9F, void, Library_TextPlaceWrong, (), )
ORIGINAL(0x6A05B2, void, Library_PlaceInvalid, (), )  // a place (iterator) that does not belong here
ORIGINAL(0x69FDF7, void*, Library_ErrorConstruct, (void* error), REG(ecx, 0))
ORIGINAL(0x69FE08, void*, Library_ErrorConstructWithWords, (void* error, const char* const* words), STACK(1) REG(ecx, 0))
ORIGINAL(0x69FE78, void*, Library_ErrorCopy, (void* error, const void* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x69FED5, void, Library_ErrorDestruct, (void* error), REG(ecx, 0))
ORIGINAL(0x6A7576, void, Library_Throw, (void* error, const void* kind), STACK(1) STACK(0))
ORIGINAL(0x6C0C00, void*, Library_CastTo, (void* object, int offset, const void* from, const void* to, int throws), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
}  // namespace pvzre

#ifdef PVZRE_OWN_PROGRAM
#pragma pop_macro("ORIGINAL")
#endif
