// Strings: making, setting and freeing them, their room. What each does is in game_string.h; here is where the original keeps its copies.
#include "game_string.h"

namespace pvzre::containers {
String* String_ConstructEmpty(String* text) { return new (text) String; }
REPLACE(0x4058C0, 0, String_ConstructEmpty, ecx)
String* String_Copy(String* text, const String* other) { return new (text) String(*other); }
REPLACE(0x40AEE0, 4, String_Copy, ecx, s0)
String* String_FromC(String* text, const char* letters) { return new (text) String(letters); }
REPLACE(0x405F00, 4, String_FromC, ecx, s0)
String* String_ConstructLetters(String* text, const char* letters, Size count) { return new (text) String(letters, count); }
REPLACE(0x460360, 8, String_ConstructLetters, ecx, s0, s1)
String* String_ConstructRepeated(String* text, Size count, char letter) { return &(new (text) String)->Assign(count, letter); }
REPLACE(0x52AF00, 8, String_ConstructRepeated, ecx, s0, s1)
void String_Free(String* text) { text->~BasicString(); }
REPLACE_VOID(0x401AE0, 0, String_Free, ecx)
void String_FreeInEsi(String* text) { text->~BasicString(); }
REPLACE_VOID(0x48E460, 0, String_FreeInEsi, esi)
struct TextBehind16Bytes { int before[4]; String text; };
void String_FreeAt10(TextBehind16Bytes* record) { record->text.~BasicString(); }
REPLACE_VOID(0x498410, 0, String_FreeAt10, esi)

const char* String_Text(const String* text) { return text->Letters(); }
REPLACE(0x401A60, 0, String_Text, ecx)
Size String_Length(const String* text) { return text->size; }
REPLACE(0x405940, 0, String_Length, ecx)
Size String_LengthEax(const String* text) { return text->size; }
REPLACE(0x433960, 0, String_LengthEax, eax)
int String_IsEmpty(const String* text) { return text->size == 0; }
REPLACE(0x445DF0, 0, String_IsEmpty, ecx)
bool String_PointsInside(const String* text, const char* letters) { return text->Holds(letters); }
REPLACE(0x405900, 4, String_PointsInside, ecx, s0)
char* String_At(String* text, Size at) { return text->At(at); }
REPLACE(0x45C730, 0, String_At, eax, edi)
char* String_AtChecked(String* text, Size at) { return text->At(at); }
REPLACE(0x463E30, 4, String_AtChecked, ecx, s0)

void String_SetLength(String* text, Size length) { text->SetLength(length); }
REPLACE_VOID(0x401A70, 4, String_SetLength, ecx, s0)
void String_Shrink(String* text, bool isBuilt, Size kept) { text->Tidy(isBuilt, kept); }
REPLACE_VOID(0x401A90, 8, String_Shrink, ecx, s0, s1)
void String_Reallocate(String* text, Size wanted, Size kept) { text->Grow(wanted, kept); }
REPLACE_VOID(0x405BD0, 8, String_Reallocate, ecx, s0, s1)
bool String_MakeRoom(String* text, Size wanted, bool mayShrink) { return text->MakeRoom(wanted, mayShrink); }
REPLACE(0x405D10, 8, String_MakeRoom, ecx, s0, s1)
void String_Reserve(String* text, Size wanted) { text->Reserve(wanted); }
REPLACE_VOID(0x627C90, 4, String_Reserve, ecx, s0)
char* String_AllocateLetters(Size count) { return Allocate<char>(count); }
REPLACE(0x405B70, 0, String_AllocateLetters, s0)

String* String_AssignString(String* text, const String* other) { return &text->Assign(*other); }
REPLACE(0x405880, 4, String_AssignString, ecx, s0)
String* String_AssignPart(String* text, const String* other, Size at, Size count) { return &text->Assign(*other, at, count); }
REPLACE(0x405A10, 12, String_AssignPart, ecx, s0, s1, s2)
String* String_AssignLetters(String* text, const char* letters, Size count) { return &text->Assign(letters, count); }
REPLACE(0x405DD0, 8, String_AssignLetters, ecx, s0, s1)
String* String_AssignC(String* text, const char* letters) { return &text->Assign(letters); }
REPLACE(0x405ED0, 4, String_AssignC, ecx, s0)
String* String_SetRepeated(String* text, Size count, char letter) { return &text->Assign(count, letter); }
REPLACE(0x52AF30, 8, String_SetRepeated, ecx, s0, s1)
void String_Fill(String* text, Size at, Size count, char letter) { text->Fill(at, count, letter); }
REPLACE_VOID(0x446110, 12, String_Fill, ecx, s0, s1, s2)

String* String_AppendString(String* text, const String* other) { return &text->Append(*other); }
REPLACE(0x421880, 4, String_AppendString, ecx, s0)
String* String_AppendPart(String* text, const String* other, Size at, Size count) { return &text->Append(*other, at, count); }
REPLACE(0x4218A0, 12, String_AppendPart, ecx, s0, s1, s2)
String* String_AppendLetters(String* text, const char* letters, Size count) { return &text->Append(letters, count); }
REPLACE(0x422000, 8, String_AppendLetters, ecx, s0, s1)
String* String_AppendC(const char* letters, String* text) { return &text->Append(letters); }
REPLACE(0x421FE0, 4, String_AppendC, edx, s0)
String* String_AppendRepeated(String* text, Size count, char letter) { return &text->Append(count, letter); }
REPLACE(0x446170, 8, String_AppendRepeated, ecx, s0, s1)
String* String_AddChar(String* text, char letter) { return &text->Append(1, letter); }
REPLACE(0x460390, 4, String_AddChar, ecx, s0)
String* String_Resize(String* text, Size length, char letter) { return &text->Resize(length, letter); }
REPLACE(0x446220, 8, String_Resize, ecx, s0, s1)
String* String_ResizeZero(String* text, Size length) { return &text->Resize(length, 0); }
REPLACE(0x446250, 4, String_ResizeZero, ecx, s0)

String* String_Erase(String* text, Size at, Size count) { return &text->Erase(at, count); }
REPLACE(0x405980, 8, String_Erase, ecx, s0, s1)
void String_Clear(String* text) { text->Erase(0, text->size); }
REPLACE_VOID(0x45C050, 0, String_Clear, eax)
String* String_InsertRepeated(String* text, Size at, Size count, char letter) { return &text->Insert(at, count, letter); }
REPLACE(0x5EE490, 12, String_InsertRepeated, ecx, s0, s1, s2)
String* String_InsertPart(String* text, Size at, const String* other, Size from, Size count) { return &text->Insert(at, *other, from, count); }
REPLACE(0x61C120, 16, String_InsertPart, ecx, s0, s1, s2, s3)
String* String_InsertLetters(String* text, Size at, const char* letters, Size count) { return &text->Insert(at, letters, count); }
REPLACE(0x616C70, 12, String_InsertLetters, ecx, s0, s1, s2)
String* String_ReplacePart(String* text, Size at, Size count, const String* other, Size from, Size put) { return &text->Replace(at, count, *other, from, put); }
REPLACE(0x522170, 16, String_ReplacePart, s0, esi, s1, s2, s3, eax)
String* String_ReplaceAll(String* text, Size at, Size count, const String* other) { return &text->Replace(at, count, *other, 0, kEnd); }
REPLACE(0x521C80, 0, String_ReplaceAll, edx, esi, ecx, eax)
}  // namespace pvzre::containers
