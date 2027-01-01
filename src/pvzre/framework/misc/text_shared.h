#pragma once
// The texts of the framework: narrow and wide strings as the original's library lays them out, and what our files need of its functions for them.
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <new>

#include "framework/texts.h"
#include "game/records.h"
#include "replace.h"

namespace pvzre::misc {
using pvzre::WideText;
struct TextPlace { const Text* text; char* at; };  // a place in a text, as the library's functions take it
inline constexpr int kNotFound = -1, kWhole = -1;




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
