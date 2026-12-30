#pragma once
// The texts of the framework: narrow and wide strings as the original's library lays them out, and what our files need of its functions for them.
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <new>

#include "game/records.h"
#include "replace.h"

namespace pvzre::misc {
struct WideText { int unused; union { char16_t inside[8]; char16_t* elsewhere; }; std::uint32_t size, capacity; };  // below 8 letters of room they are inside
static_assert(sizeof(WideText) == 0x1C && offsetof(WideText, size) == 0x14);
struct TextPlace { const Text* text; char* at; };  // a place in a text, as the library's functions take it
inline constexpr int kNotFound = -1, kWhole = -1;

ORIGINAL(0x4058C0, Text*, String_ConstructEmpty, (Text* text), REG(ecx, 0))
ORIGINAL(0x40AEE0, Text*, String_Copy, (Text* text, const Text* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x405F00, Text*, String_FromC, (Text* text, const char* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x460360, Text*, String_ConstructLetters, (Text* text, const char* from, int length), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x401AE0, void, String_Free, (Text* text), REG(ecx, 0))
ORIGINAL(0x405880, void, String_AssignString, (Text* text, const Text* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x405ED0, void, String_AssignC, (Text* text, const char* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x460390, void, String_AddChar, (Text* text, char letter), STACK(1) REG(ecx, 0))
ORIGINAL(0x421FE0, void, String_AppendC, (Text* text, const char* more), STACK(0) REG(edx, 1))
ORIGINAL(0x421880, void, String_AppendString, (Text* text, const Text* more), STACK(1) REG(ecx, 0))
ORIGINAL(0x433900, Text*, String_Part, (Text* result, const Text* from, int start, int length), STACK(3) REG(esi, 0) REG(edx, 1) REG(ecx, 2))
ORIGINAL(0x421E90, Text*, String_Concat, (Text* result, const Text* first, const char* second), STACK(1) REG(esi, 0) REG(edi, 2))
ORIGINAL(0x421F40, Text*, String_ConcatText, (Text* result, const Text* first, const Text* second), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x4498A0, Text*, String_ConcatCText, (Text* result, const char* first, const Text* second), STACK(2) REG(esi, 0) REG(edi, 1))
ORIGINAL(0x626480, Text*, String_ConcatLetter, (Text* result, const Text* first, char last), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x405980, void, String_Erase, (Text* text, int start, int length), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x52AF30, void, String_SetRepeated, (Text* text, int count, char letter), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x43C890, int, String_Compare, (const Text* text, int start, int length, const char* with, int withLength), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5EE490, void, String_InsertLetters, (Text* text, int at, int count, char letter), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x521C80, void, String_ReplaceAll, (Text* text, int at, int length, const Text* by), REG(edx, 0) REG(esi, 1) REG(ecx, 2) REG(eax, 3))

ORIGINAL(0x446860, void, WideString_Tidy, (WideText* text, bool built, int keep), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x446570, void, WideString_Free, (WideText* text), REG(ecx, 0))
ORIGINAL(0x447010, void, WideString_AssignPart, (WideText* text, const WideText* from, int start, int length), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x613DC0, void, WideString_Reserve, (WideText* text, int letters), STACK(1) REG(ecx, 0))
ORIGINAL(0x6175C0, void, WideString_AppendRepeated, (WideText* text, int count, char16_t letter), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x613E10, WideText*, WideString_Part, (const WideText* text, WideText* result, int start, int length), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x626510, WideText*, WideString_ConcatCText, (WideText* result, const char16_t* first, const WideText* second), STACK(2) STACK(1) STACK(0))

ORIGINAL(0x69FD92, void*, NewBlock, (std::size_t size), STACK(0))
ORIGINAL(0x69FD0A, void, FreeBlock, (void* block), STACK(0))

inline const char* Letters(const Text& text) { return text.capacity >= 16 ? text.elsewhere : text.inside; }
inline char* Letters(Text& text) { return text.capacity >= 16 ? text.elsewhere : text.inside; }
inline const char16_t* Letters(const WideText& text) { return text.capacity >= 8 ? text.elsewhere : text.inside; }
inline int Length(const Text& text) { return static_cast<int>(text.size); }
inline int Length(const WideText& text) { return static_cast<int>(text.size); }
inline int Length(const char* letters) { int n = 0; while (letters[n]) ++n; return n; }
inline bool Same(const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
inline bool Equal(const Text& text, const char* with) { return String_Compare(&text, 0, Length(text), with, Length(with)) == 0; }
inline bool Equal(const WideText& text, const char16_t* with) {
    int i = 0;
    while (i < Length(text) && with[i] && Letters(text)[i] == with[i]) ++i;
    return i == Length(text) && !with[i];
}
template <class T, class Letter> int IndexOf(const T& text, Letter letter, int from = 0) {
    for (int i = from; i < Length(text); ++i)
        if (Letters(text)[i] == letter) return i;
    return kNotFound;
}
inline int LastIndexOf(const Text& text, char letter) {
    int i = Length(text) - 1;
    while (i >= 0 && Letters(text)[i] != letter) --i;
    return i;
}
inline bool StartsWith(const Text& text, const char* start) {
    const char* at = Letters(text);
    while (*start && *start == *at) { ++start; ++at; }
    return !*start;
}
inline bool IsSlash(char letter) { return letter == '\\' || letter == '/'; }

// Texts among a function's own variables.
struct LocalText : Text {
    LocalText() { String_ConstructEmpty(this); }
    explicit LocalText(const Text* from) { String_Copy(this, from); }
    explicit LocalText(const char* from) { String_FromC(this, from); }
    template <class Make> requires requires(Make make, Text* text) { make(text); } explicit LocalText(Make make) { make(this); }  // one that a function returns
    LocalText(const LocalText&) = delete; LocalText& operator=(const LocalText&) = delete;
    ~LocalText() { String_Free(this); }
};
struct LocalWideText : WideText {
    LocalWideText() { WideString_Tidy(this, false, 0); }
    template <class Make> requires requires(Make make, WideText* text) { make(text); } explicit LocalWideText(Make make) { make(this); }
    LocalWideText(const LocalWideText&) = delete; LocalWideText& operator=(const LocalWideText&) = delete;
    ~LocalWideText() { WideString_Free(this); }
};
// A text handed over as a value: whoever gets it frees it.
struct GivenText : Text { explicit GivenText(const Text* from) { String_Copy(this, from); } template <class Make> requires requires(Make make, Text* text) { make(text); } explicit GivenText(Make make) { make(this); } };
inline WideText* CopyWide(WideText* result, const WideText& from) {
    WideString_Tidy(result, false, 0);
    WideString_AssignPart(result, &from, 0, kWhole);
    return result;
}
}  // namespace pvzre::misc

namespace pvzre {
// Of these files
Text* String_ToUpper(Text* result, const Text* text);
Text* String_ToLower(Text* result, const Text* text);
bool String_ToInteger(Text text, int* value);
bool WideString_ToInteger(misc::WideText text, int* value);
bool String_ToDouble(Text text, double* value);
Text* String_FromWide(Text* result, const misc::WideText* text, bool* fits);
misc::WideText* String_ToWide(misc::WideText* result, const Text* text);
Text* String_FormatWithList(Text* result, const char* pattern, const void* arguments);
Text* String_Trim(Text* result, const Text* text);
Text* File_GetPathFrom(Text* result, const Text* path, const Text* folder);
Text* File_GetPathFromHelper(Text* result, const Text* path, const Text* folder);
Text* File_GetFileNameHelper(Text* result, const Text* path, bool withoutEnding);
Text* File_GetFolderHelper(Text* result, const Text* path, bool withSlash);
Text* File_GetCurrentFolder(Text* result);
Text* String_CopyForPath(Text* result, const Text* text);
}  // namespace pvzre
