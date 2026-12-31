// Strings of wide letters, as Windows wants them.
#include "framework/library.h"
#include "game_string.h"

namespace pvzre::containers {
WideString* WideString_ConstructEmpty(WideString* text) { return new (text) WideString; }
REPLACE(0x613CF0, 0, WideString_ConstructEmpty, ecx)
WideString* WideString_Copy(WideString* text, const WideString* other) { return new (text) WideString(*other); }
REPLACE(0x5E59B0, 4, WideString_Copy, ecx, s0)
WideString* WideString_FromC(WideString* text, const char16_t* letters) { return new (text) WideString(letters); }
REPLACE(0x5E24F0, 4, WideString_FromC, ecx, s0)
WideString* WideString_ConstructLetters(WideString* text, const char16_t* letters, Size count) { return new (text) WideString(letters, count); }
REPLACE(0x63BF10, 8, WideString_ConstructLetters, ecx, s0, s1)
WideString* WideString_Part(const WideString* text, WideString* result, Size at, Size count) { return &(new (result) WideString)->Assign(*text, at, count); }
REPLACE(0x613E10, 12, WideString_Part, ecx, s0, s1, s2)
WideString* WideString_ConcatText(WideString* result, const char16_t* letters, const WideString* text) { return new (result) WideString(WideString(letters).Append(*text)); }
REPLACE(0x626510, 0, WideString_ConcatText, s0, s1, s2)
void WideString_Free(WideString* text) { text->~BasicString(); }
REPLACE_VOID(0x446570, 0, WideString_Free, ecx)

const char16_t* WideString_Data(const WideString* text) { return text->Letters(); }
REPLACE(0x447BE0, 0, WideString_Data, ecx)
void WideString_SetLength(WideString* text, Size length) { text->SetLength(length); }
REPLACE_VOID(0x447BF0, 4, WideString_SetLength, ecx, s0)
void WideString_Tidy(WideString* text, bool isBuilt, Size kept) { text->Tidy(isBuilt, kept); }
REPLACE_VOID(0x446860, 8, WideString_Tidy, ecx, s0, s1)
void WideString_Grow(WideString* text, Size wanted, Size kept) { text->Grow(wanted, kept); }
REPLACE_VOID(0x4478A0, 8, WideString_Grow, ecx, s0, s1)
bool WideString_MakeRoom(WideString* text, Size wanted, bool mayShrink) { return text->MakeRoom(wanted, mayShrink); }
REPLACE(0x447340, 8, WideString_MakeRoom, ecx, s0, s1)
void WideString_Reserve(WideString* text, Size wanted) { text->Reserve(wanted); }
REPLACE_VOID(0x613DC0, 4, WideString_Reserve, ecx, s0)
char16_t* WideString_AllocateLetters(Size count) { return Allocate<char16_t>(count); }
REPLACE(0x447A40, 0, WideString_AllocateLetters, s0)
char16_t* Allocator_AllocateWide(Size count) { return Allocate<char16_t>(count); }
REPLACE(0x447A00, 4, Allocator_AllocateWide, s0)
Size Allocator_MaxWide() { return kEnd / sizeof(char16_t); }
REPLACE(0x447A20, 0, Allocator_MaxWide, ecx)
void Allocator_FreeWide(char16_t* block) { Library_Delete(block); }
REPLACE_VOID(0x447110, 8, Allocator_FreeWide, s0)
void WideChar_Assign(char16_t* to, const char16_t* from) { *to = *from; }
REPLACE_VOID(0x447BD0, 0, WideChar_Assign, s0, s1)
char16_t* WideMemory_CopySafe(char16_t* to, Size, const char16_t* from, Size count) { WideString::CopyLetters(to, from, count); return to; }
REPLACE(0x447C40, 0, WideMemory_CopySafe, s0, s1, s2, s3)

WideString* WideString_Assign(WideString* text, const WideString* other) { return &text->Assign(*other); }
REPLACE(0x4465A0, 4, WideString_Assign, ecx, s0)
WideString* WideString_AssignPart(WideString* text, const WideString* other, Size at, Size count) { return &text->Assign(*other, at, count); }
REPLACE(0x447010, 12, WideString_AssignPart, ecx, s0, s1, s2)
WideString* WideString_AssignLetters(WideString* text, const char16_t* letters, Size count) { return &text->Assign(letters, count); }
REPLACE(0x5C1E10, 8, WideString_AssignLetters, ecx, s0, s1)
WideString* WideString_SetRepeated(WideString* text, Size count, char16_t letter) { return &text->Assign(count, letter); }
REPLACE(0x626EB0, 8, WideString_SetRepeated, ecx, s0, s1)
WideString* WideString_AppendPart(WideString* text, const WideString* other, Size at, Size count) { return &text->Append(*other, at, count); }
REPLACE(0x621300, 12, WideString_AppendPart, ecx, s0, s1, s2)
WideString* WideString_AppendRepeated(WideString* text, Size count, char16_t letter) { return &text->Append(count, letter); }
REPLACE(0x6175C0, 8, WideString_AppendRepeated, ecx, s0, s1)
WideString* WideString_Erase(WideString* text, Size at, Size count) { return &text->Erase(at, count); }
REPLACE(0x447B30, 8, WideString_Erase, ecx, s0, s1)
void WideString_Fill(WideString* text, Size at, Size count, char16_t letter) { text->Fill(at, count, letter); }
REPLACE_VOID(0x61C280, 12, WideString_Fill, ecx, s0, s1, s2)
Size WideString_IndexOf(const WideString* text, const char16_t* letters, Size from, Size count) { return text->IndexOf(letters, from, count); }
REPLACE(0x617640, 12, WideString_IndexOf, ecx, s0, s1, s2)
int WideString_Compare(const WideString* text, Size at, Size count, const char16_t* letters, Size length) { return text->Compare(at, count, letters, length); }
REPLACE(0x626F10, 16, WideString_Compare, ecx, s0, s1, s2, s3)

// The text's two halves: a text and the wide text that belongs to it.
struct NamedText { String name; WideString text; };
NamedText* NamedText_Copy(NamedText* record, const NamedText* other) { return new (record) NamedText(*other); }
REPLACE(0x5F21E0, 4, NamedText_Copy, ecx, s0)
}  // namespace pvzre::containers
