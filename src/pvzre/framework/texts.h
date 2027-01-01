#pragma once
// What the original's library does with texts, for everybody: written in framework/containers/, declared here once with the types that the records use (Text, WideText).
// A count of kWholeText means "to the end". What takes a place `result` builds the text there and gives it back; whoever asked frees it.
#include <cstddef>
#include <cstdint>

#include "layout.h"
#include "game/records.h"

namespace pvzre {
struct WideText { int unused; union { char16_t inside[8]; char16_t* elsewhere; }; std::uint32_t size, capacity; };  // below 8 letters of room they are inside
static_assert(In32Bits(sizeof(WideText) == 0x1C && offsetof(WideText, size) == 0x14));
inline constexpr int kWholeText = -1;

namespace containers {  // the same texts, as the library's own code sees them
template <class Letter> class BasicString;
using String = BasicString<char>;
using WideString = BasicString<char16_t>;
using Size = std::uint32_t;

String* String_ConstructEmpty(String* text);
String* String_Copy(String* text, const String* other);
String* String_FromC(String* text, const char* letters);
String* String_ConstructLetters(String* text, const char* letters, Size count);
String* String_ConstructRepeated(String* text, Size count, char letter);
void String_Free(String* text);
void String_Clear(String* text);
int String_IsEmpty(const String* text);
String* String_AssignString(String* text, const String* other);
String* String_AssignC(String* text, const char* letters);
String* String_AssignLetters(String* text, const char* letters, Size count);
String* String_AssignPart(String* text, const String* other, Size at, Size count);
String* String_SetRepeated(String* text, Size count, char letter);
String* String_AddChar(String* text, char letter);
String* String_AppendC(const char* letters, String* text);
String* String_AppendLetters(String* text, const char* letters, Size count);
String* String_AppendString(String* text, const String* other);
String* String_AppendPart(String* text, const String* other, Size at, Size count);
String* String_AppendRepeated(String* text, Size count, char letter);
String* String_Erase(String* text, Size at, Size count);
String* String_InsertRepeated(String* text, Size at, Size count, char letter);
String* String_ReplaceAll(String* text, Size at, Size count, const String* other);
String* String_ReplacePart(String* text, Size at, Size count, const String* other, Size from, Size put);
String* String_ReplaceChars(String* text, Size at, Size count);
String* String_ResizeZero(String* text, Size length);
String* String_Concat(String* result, const String* text, const char* letters);
String* String_ConcatChar(String* result, const String* text, char letter);
String* String_ConcatLetters(String* result, const char* letters, const String* text);
String* String_ConcatText(String* result, const String* text, const String* other);
String* String_Part(String* result, const String* text, Size at, Size count);
int String_Compare(const String* text, Size at, Size count, const char* letters, Size length);
int String_Equal(const String* text, const String* other);
bool String_LessNoCase(const String* text, const String* other);
Size String_IndexOf(const String* text, const char* letters, Size from, Size count);

WideString* WideString_FromC(WideString* text, const char16_t* letters);
void WideString_Free(WideString* text);
void WideString_Tidy(WideString* text, bool isBuilt, Size kept);
void WideString_Reserve(WideString* text, Size wanted);
WideString* WideString_Assign(WideString* text, const WideString* other);
WideString* WideString_AssignLetters(WideString* text, const char16_t* letters, Size count);
WideString* WideString_AssignPart(WideString* text, const WideString* other, Size at, Size count);
WideString* WideString_AppendRepeated(WideString* text, Size count, char16_t letter);
WideString* WideString_Erase(WideString* text, Size at, Size count);
WideString* WideString_ConcatText(WideString* result, const char16_t* letters, const WideString* text);
WideString* WideString_Part(const WideString* text, WideString* result, Size at, Size count);

inline String* Inner(Text* text) { return reinterpret_cast<String*>(text); }
inline const String* Inner(const Text* text) { return reinterpret_cast<const String*>(text); }
inline WideString* Inner(WideText* text) { return reinterpret_cast<WideString*>(text); }
inline const WideString* Inner(const WideText* text) { return reinterpret_cast<const WideString*>(text); }
inline Size Whole(int count) { return static_cast<Size>(count); }
}  // namespace containers

// Made and freed.
inline Text* String_ConstructEmpty(Text* text) { containers::String_ConstructEmpty(containers::Inner(text)); return text; }
inline Text* String_Copy(Text* text, const Text* from) { containers::String_Copy(containers::Inner(text), containers::Inner(from)); return text; }
inline Text* String_FromC(Text* text, const char* letters) { containers::String_FromC(containers::Inner(text), letters); return text; }
inline Text* String_ConstructLetters(Text* text, const char* letters, int count) { containers::String_ConstructLetters(containers::Inner(text), letters, containers::Whole(count)); return text; }
inline Text* String_ConstructRepeated(Text* text, int count, char letter) { containers::String_ConstructRepeated(containers::Inner(text), containers::Whole(count), letter); return text; }
inline void String_Free(Text* text) { containers::String_Free(containers::Inner(text)); }
inline void String_Clear(Text* text) { containers::String_Clear(containers::Inner(text)); }

// Set to something else.
inline void String_AssignString(Text* text, const Text* from) { containers::String_AssignString(containers::Inner(text), containers::Inner(from)); }
inline void String_AssignC(Text* text, const char* letters) { containers::String_AssignC(containers::Inner(text), letters); }
inline void String_AssignLetters(Text* text, const char* letters, int count) { containers::String_AssignLetters(containers::Inner(text), letters, containers::Whole(count)); }
inline void String_AssignPart(Text* text, const Text* from, int at, int count) { containers::String_AssignPart(containers::Inner(text), containers::Inner(from), containers::Whole(at), containers::Whole(count)); }
inline void String_SetRepeated(Text* text, int count, char letter) { containers::String_SetRepeated(containers::Inner(text), containers::Whole(count), letter); }

// Made longer, shorter or changed inside.
inline void String_AddChar(Text* text, char letter) { containers::String_AddChar(containers::Inner(text), letter); }
inline void String_AppendC(Text* text, const char* letters) { containers::String_AppendC(letters, containers::Inner(text)); }
inline void String_AppendLetters(Text* text, const char* letters, int count) { containers::String_AppendLetters(containers::Inner(text), letters, containers::Whole(count)); }
inline void String_AppendString(Text* text, const Text* more) { containers::String_AppendString(containers::Inner(text), containers::Inner(more)); }
inline void String_AppendPart(Text* text, const Text* from, int at, int count) { containers::String_AppendPart(containers::Inner(text), containers::Inner(from), containers::Whole(at), containers::Whole(count)); }
inline void String_AppendRepeated(Text* text, int count, char letter) { containers::String_AppendRepeated(containers::Inner(text), containers::Whole(count), letter); }
inline void String_Erase(Text* text, int at, int count) { containers::String_Erase(containers::Inner(text), containers::Whole(at), containers::Whole(count)); }
inline void String_InsertRepeated(Text* text, int at, int count, char letter) { containers::String_InsertRepeated(containers::Inner(text), containers::Whole(at), containers::Whole(count), letter); }
inline void String_ReplaceAll(Text* text, int at, int count, const Text* by) { containers::String_ReplaceAll(containers::Inner(text), containers::Whole(at), containers::Whole(count), containers::Inner(by)); }
inline void String_ReplacePart(Text* text, int at, int count, const Text* by, int from, int most) {
    containers::String_ReplacePart(containers::Inner(text), containers::Whole(at), containers::Whole(count), containers::Inner(by), containers::Whole(from), containers::Whole(most));
}
inline void String_ReplaceChars(Text* text, int at, int count) { containers::String_ReplaceChars(containers::Inner(text), containers::Whole(at), containers::Whole(count)); }
inline void String_ResizeZero(Text* text, int length) { containers::String_ResizeZero(containers::Inner(text), containers::Whole(length)); }

// A new one from others.
inline Text* String_Concat(Text* result, const Text* first, const char* second) { containers::String_Concat(containers::Inner(result), containers::Inner(first), second); return result; }
inline Text* String_ConcatChar(Text* result, const Text* first, char last) { containers::String_ConcatChar(containers::Inner(result), containers::Inner(first), last); return result; }
inline Text* String_ConcatLetters(Text* result, const char* first, const Text* second) { containers::String_ConcatLetters(containers::Inner(result), first, containers::Inner(second)); return result; }
inline Text* String_ConcatText(Text* result, const Text* first, const Text* second) { containers::String_ConcatText(containers::Inner(result), containers::Inner(first), containers::Inner(second)); return result; }
inline Text* String_Part(Text* result, const Text* from, int at, int count) { containers::String_Part(containers::Inner(result), containers::Inner(from), containers::Whole(at), containers::Whole(count)); return result; }

// Asked. Places count from 0, -1 is none.
inline bool String_IsEmpty(const Text* text) { return containers::String_IsEmpty(containers::Inner(text)) != 0; }
inline int String_Compare(const Text* text, int at, int count, const char* with, int length) { return containers::String_Compare(containers::Inner(text), containers::Whole(at), containers::Whole(count), with, containers::Whole(length)); }
inline bool String_Equal(const Text* one, const Text* other) { return containers::String_Equal(containers::Inner(one), containers::Inner(other)) != 0; }
inline bool String_LessNoCase(const Text* first, const Text* second) { return containers::String_LessNoCase(containers::Inner(first), containers::Inner(second)); }
inline int String_IndexOf(const Text* text, const char* what, int count, int from) { return static_cast<int>(containers::String_IndexOf(containers::Inner(text), what, containers::Whole(from), containers::Whole(count))); }

// Texts of letters of two bytes.
inline WideText* WideString_FromC(WideText* text, const char16_t* letters) { containers::WideString_FromC(containers::Inner(text), letters); return text; }
inline void WideString_Free(WideText* text) { containers::WideString_Free(containers::Inner(text)); }
inline void WideString_Tidy(WideText* text, bool isBuilt, int kept) { containers::WideString_Tidy(containers::Inner(text), isBuilt, containers::Whole(kept)); }
inline void WideString_Reserve(WideText* text, int letters) { containers::WideString_Reserve(containers::Inner(text), containers::Whole(letters)); }
inline void WideString_Assign(WideText* text, const WideText* from) { containers::WideString_Assign(containers::Inner(text), containers::Inner(from)); }
inline void WideString_AssignLetters(WideText* text, const char16_t* letters, int count) { containers::WideString_AssignLetters(containers::Inner(text), letters, containers::Whole(count)); }
inline void WideString_AssignPart(WideText* text, const WideText* from, int at, int count) { containers::WideString_AssignPart(containers::Inner(text), containers::Inner(from), containers::Whole(at), containers::Whole(count)); }
inline void WideString_AppendRepeated(WideText* text, int count, char16_t letter) { containers::WideString_AppendRepeated(containers::Inner(text), containers::Whole(count), letter); }
inline void WideString_Erase(WideText* text, int at, int count) { containers::WideString_Erase(containers::Inner(text), containers::Whole(at), containers::Whole(count)); }
inline WideText* WideString_ConcatText(WideText* result, const char16_t* first, const WideText* second) { containers::WideString_ConcatText(containers::Inner(result), first, containers::Inner(second)); return result; }
inline WideText* WideString_Part(const WideText* text, WideText* result, int at, int count) { containers::WideString_Part(containers::Inner(text), containers::Inner(result), containers::Whole(at), containers::Whole(count)); return result; }
}  // namespace pvzre
