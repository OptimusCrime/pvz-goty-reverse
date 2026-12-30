// Strings: comparing them, finding something in them, parts and sums of them.
#include "game_string.h"

namespace pvzre::containers {
ORIGINAL(0x6A0DB3, int, Crt_CompareNoCase, (const char* a, const char* b), STACK(1) STACK(0))

int String_Compare(const String* text, Size at, Size count, const char* letters, Size length) { return text->Compare(at, count, letters, length); }
REPLACE(0x43C890, 16, String_Compare, ecx, s0, s1, s2, s3)
int String_CompareC(const String* text, const char* letters) { return text->Compare(letters); }
REPLACE(0x43C900, 4, String_CompareC, ecx, s0)
int String_CompareString(const String* text, const String* other) { return text->Compare(*other); }
REPLACE(0x45C5F0, 0, String_CompareString, ecx, eax)
int String_Equal(const String* text, const String* other) { return text->Compare(*other) == 0; }
REPLACE(0x45C4C0, 0, String_Equal, ecx, eax)
int String_NotEqual(const String* text, const String* other) { return text->Compare(*other) != 0; }
REPLACE(0x52B8B0, 0, String_NotEqual, ecx, eax)
int String_EqualLetters(const String* text, const char* letters) { return text->Compare(letters) == 0; }
REPLACE(0x43C7E0, 0, String_EqualLetters, ecx, esi)
int String_NotEqualLetters(const String* text, const char* letters) { return text->Compare(letters) != 0; }
REPLACE(0x470F10, 0, String_NotEqualLetters, ecx, esi)
bool String_LessThan(const String* text, const String* other) { return text->Compare(*other) < 0; }
REPLACE(0x48E4A0, 0, String_LessThan, ecx, eax)
bool String_LessNoCase(const String* text, const String* other) { return Crt_CompareNoCase(text->Letters(), other->Letters()) < 0; }
REPLACE(0x4746C0, 0, String_LessNoCase, ecx, eax)

int Bytes_Compare(const char* bytes, const char* others, Size count) { return String::CompareLetters(bytes, others, count); }
REPLACE(0x43C810, 0, Bytes_Compare, s0, s1, s2)
const char* Memory_FindChar(const char* letters, const char* wanted, Size count) {
    for (; count > 0; --count, ++letters)
        if (*letters == *wanted) return letters;
    return nullptr;
}
REPLACE(0x445EF0, 0, Memory_FindChar, s0, ecx, eax)
char* Memory_MoveSafe(char* to, Size, const char* from, Size count) { String::MoveLetters(to, from, count); return to; }
REPLACE(0x405950, 0, Memory_MoveSafe, s0, s1, s2, s3)
char* Memory_CopySafe(char* to, Size, const char* from, Size count) { String::CopyLetters(to, from, count); return to; }
REPLACE(0x401A30, 0, Memory_CopySafe, s0, s1, s2, s3)

Size String_IndexOf(const String* text, const char* letters, Size from, Size count) { return text->IndexOf(letters, from, count); }
REPLACE(0x445E30, 12, String_IndexOf, s0, s1, eax, s2)
Size String_Find(const String* text, const char* letters, Size from) { return text->IndexOf(letters, from, String::Length(letters)); }
REPLACE(0x445E00, 8, String_Find, s0, edx, s1)
Size String_LastIndexOf(const String* text, const char* letters, Size from, Size count) { return text->LastIndexOf(letters, from, count); }
REPLACE(0x461E00, 8, String_LastIndexOf, edi, s0, ecx, s1)
Size String_LastIndexOfChar(const String* text, char letter, Size from) { return text->LastIndexOf(&letter, from, 1); }
REPLACE(0x461C40, 4, String_LastIndexOfChar, edi, s0, ecx)
Size String_FindOneOf(const String* text, const char* letters, Size from, Size count) { return count ? text->FindOneOf(letters, from, count, true) : kEnd; }
REPLACE(0x5BED50, 12, String_FindOneOf, ecx, s0, s1, s2)
Size String_FindNoneOf(const String* text, const char* letters, Size from, Size count) { return text->FindOneOf(letters, from, count, false); }
REPLACE(0x616D80, 12, String_FindNoneOf, ecx, s0, s1, s2)

String* String_Part(String* result, const String* text, Size at, Size count) { return &(new (result) String)->Assign(*text, at, count); }
REPLACE(0x433900, 4, String_Part, esi, edx, ecx, s0)
String* String_Concat(String* result, const String* text, const char* letters) { return new (result) String(String(*text).Append(letters)); }
REPLACE(0x421E90, 0, String_Concat, esi, s0, edi)
String* String_ConcatText(String* result, const String* text, const String* other) { return new (result) String(String(*text).Append(*other)); }
REPLACE(0x421F40, 0, String_ConcatText, esi, s0, s1)
String* String_ConcatLetters(String* result, const char* letters, const String* text) { return new (result) String(String(letters).Append(*text)); }
REPLACE(0x4498A0, 0, String_ConcatLetters, esi, edi, s0)
String* String_ConcatChar(String* result, const String* text, char letter) { return new (result) String(String(*text).Append(1, letter)); }
REPLACE(0x626480, 0, String_ConcatChar, s0, s1, s2)
// Puts so many letters in place of one. The game only ever takes one out.
String* String_ReplaceChars(String* text, Size at, Size count) { return &text->Replace(at, 1, reinterpret_cast<const char*>(0x6EB2E8), count); }
REPLACE(0x528970, 4, String_ReplaceChars, edi, eax, s0)
}  // namespace pvzre::containers
