#pragma once
// Texts from a pattern and any number of values, as in C's printf. The original's function is called at its place; the program of its own has ours.
#include <concepts>
#include <cstdarg>

#include "game/records.h"
#include "replace.h"

namespace pvzre {
Text* Text_FormatFrom(Text* result, const char* pattern, const void* values);  // `values`: in 32 bits where they lie, one after the other; else the address of a va_list

struct Fraction { double value; };

namespace misc {
// What a pattern may take: letters, and whole numbers that go over as an int. A fraction has to be named as one: "..." would take it without a word where the pattern wants a whole number.
inline const char* Printed(const char* letters) { return letters; }
template <class Number> requires(std::integral<Number> && sizeof(Number) <= sizeof(int)) int Printed(Number number) { return static_cast<int>(number); }
inline double Printed(Fraction fraction) { return fraction.value; }

#ifdef PVZRE_OWN_PROGRAM
inline Text* PrintInto(Text* result, const char* pattern, ...) {
    std::va_list values;
    va_start(values, pattern);
#ifdef _M_IX86
    Text_FormatFrom(result, pattern, values);
#else
    Text_FormatFrom(result, pattern, &values);
#endif
    va_end(values);
    return result;
}
inline void PrintToDebugger(const char*, ...) {}  // only somebody with a debugger would see it
#else
ORIGINAL(0x607010, Text*, Original_Format, (Text* result, const char* pattern), STACK(1) STACK(0))
ORIGINAL(0x605240, void, Original_Debug, (const char* pattern), STACK(0))
template <class... Values> Text* PrintInto(Text* result, const char* pattern, Values... values) {
    return reinterpret_cast<Text*(__cdecl*)(Text*, const char*, ...)>(Original_Format_at_0x607010)(result, pattern, values...);
}
template <class... Values> void PrintToDebugger(const char* pattern, Values... values) {
    reinterpret_cast<void(__cdecl*)(const char*, ...)>(Original_Debug_at_0x605240)(pattern, values...);
}
#endif
}  // namespace misc

template <class... Values> Text* Text_Format(Text* result, const char* pattern, const Values&... values) { return misc::PrintInto(result, pattern, misc::Printed(values)...); }
template <class... Values> void Debug_Print(const char* pattern, const Values&... values) { misc::PrintToDebugger(pattern, misc::Printed(values)...); }
}  // namespace pvzre
