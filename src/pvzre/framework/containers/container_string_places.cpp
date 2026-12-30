// Places in strings: made, moved, compared; ranges between them taken out, replaced, copied.
#include "game_string.h"

namespace pvzre::containers {
TextPlace* String_MakePlace(TextPlace* place, char* letter, String* text) { return place->Construct(letter, text); }
REPLACE(0x45C6A0, 8, String_MakePlace, ecx, s0, s1)
WidePlace* WideString_MakePlace(WidePlace* place, char16_t* letter, WideString* text) { return place->Construct(letter, text); }
REPLACE(0x61C380, 8, WideString_MakePlace, ecx, s0, s1)
TextPlace* String_Begin(String* text, TextPlace* place) { return place->Construct(text->Letters(), text); }
REPLACE(0x45C650, 4, String_Begin, ecx, s0)
WidePlace* WideString_Begin(WideString* text, WidePlace* place) { return place->Construct(text->Letters(), text); }
REPLACE(0x613D20, 4, WideString_Begin, ecx, s0)
TextPlace* String_End(String* text, TextPlace* place) { return place->Construct(text->Letters() + text->size, text); }
REPLACE(0x45C700, 4, String_End, ecx, s0)
WidePlace* WideString_End(WideString* text, WidePlace* place) { return place->Construct(text->Letters() + text->size, text); }
REPLACE(0x613D50, 4, WideString_End, ecx, s0)
char16_t* WideString_At(WideString* text, Size at) { return text->At(at); }
REPLACE(0x613D90, 4, WideString_At, ecx, s0)

char* TextPlace_Value(const TextPlace* place) { return place->Value(); }
REPLACE(0x5EA7D0, 0, TextPlace_Value, ecx)
TextPlace* TextPlace_Next(TextPlace* place) { return place->Next(); }
REPLACE(0x627D10, 0, TextPlace_Next, ecx)
TextPlace* TextPlace_Advance(TextPlace* place, int count) { return place->Advance(count); }
REPLACE(0x61C300, 4, TextPlace_Advance, ecx, s0)
WidePlace* WidePlace_Advance(WidePlace* place, int count) { return place->Advance(count); }
REPLACE(0x627020, 4, WidePlace_Advance, ecx, s0)
TextPlace* TextPlace_Plus(const TextPlace* place, TextPlace* result, int count) {
    TextPlace moved = *place; moved.Advance(count); *result = moved;
    return result;
}
REPLACE(0x613E60, 8, TextPlace_Plus, ecx, s0, s1)
WidePlace* WidePlace_Plus(const WidePlace* place, WidePlace* result, int count) {
    WidePlace moved = *place; moved.Advance(count); *result = moved;
    return result;
}
REPLACE(0x626D30, 8, WidePlace_Plus, ecx, s0, s1)
bool TextPlace_IsAt(const TextPlace* place, const TextPlace* other) { return place->IsAt(*other); }
REPLACE(0x627D70, 4, TextPlace_IsAt, ecx, s0)
bool TextPlace_Differs(const TextPlace* place, const TextPlace* other) { return !place->IsAt(*other); }
REPLACE(0x627CE0, 4, TextPlace_Differs, ecx, s0)
int TextPlace_Behind(const TextPlace* place, const TextPlace* other) { return place->Behind(*other); }
REPLACE(0x45C470, 0, TextPlace_Behind, edi, esi)

// Letters between two places; a place without address is where the text begins.
int TextPlace_Distance(TextPlace place, TextPlace from) { return place.at ? place.Behind(from) : 0; }
REPLACE(0x45C2D0, 0, TextPlace_Distance, s0, s1, s2, s3)

TextPlace* String_EraseRange(String* text, TextPlace* result, TextPlace from, TextPlace to) {
    TextPlace first; first.Construct(text->Letters(), text);
    const int at = TextPlace_Distance(from, first);
    text->Erase(at, TextPlace_Distance(to, from));
    return result->Construct(text->Letters() + at, text);
}
REPLACE(0x45C1B0, 20, String_EraseRange, edi, s0, s1, s2, s3, s4)
TextPlace* String_InsertAt(String* text, TextPlace* result, TextPlace before, char letter) {
    TextPlace first; first.Construct(text->Letters(), text);
    const int at = TextPlace_Distance(before, first);
    text->Insert(at, 1, letter);
    result->Construct(text->Letters(), text)->Advance(at);
    return result;
}
REPLACE(0x613B70, 16, String_InsertAt, ecx, s0, s1, s2, s3)

// Letters of another text, one at a time.
String* String_AppendEach(String* text, const char* first, const char* behind) {
    text->Reserve(static_cast<Size>(behind - first));
    for (; first != behind; ++first) text->Append(1, *first);
    return text;
}
void String_CopyEach(String* text, const char* first, const char* behind) { String_AppendEach(text, first, behind); }
REPLACE_VOID(0x627AA0, 12, String_CopyEach, ecx, s0, s1)
String* String_ConstructBetween(String* text, const char* first, const char* behind) { return String_AppendEach(new (text) String, first, behind); }
REPLACE(0x627A00, 8, String_ConstructBetween, ecx, s0, s1)
void String_CopyPlaces(String* text, TextPlace from, TextPlace to) {
    text->Reserve(to.Behind(from));
    for (; !from.IsAt(to); from.Next()) text->Append(1, *from.Value());
}
REPLACE_VOID(0x627B60, 20, String_CopyPlaces, ecx, s0, s1, s2, s3)
String* String_ConstructPlaces(String* text, TextPlace from, TextPlace to) { String_CopyPlaces(new (text) String, from, to); return text; }
REPLACE(0x627A50, 16, String_ConstructPlaces, ecx, s0, s1, s2, s3)

String* String_ReplacePlaces(String* text, TextPlace from, TextPlace to, const String* other) {
    TextPlace first; first.Construct(text->Letters(), text);
    const int count = TextPlace_Distance(to, from);
    return &text->Replace(TextPlace_Distance(from, first), count, *other, 0, kEnd);
}
REPLACE(0x627990, 20, String_ReplacePlaces, ecx, s0, s1, s2, s3, s4)
String* String_ReplaceByLetters(String* text, TextPlace from, TextPlace to, const char* first, const char* behind) {
    String other; String_AppendEach(&other, first, behind);
    return String_ReplacePlaces(text, from, to, &other);
}
REPLACE(0x6275D0, 28, String_ReplaceByLetters, ecx, s0, s1, s2, s3, s4, s5)
String* String_ReplaceByPlaces(String* text, TextPlace from, TextPlace to, TextPlace first, TextPlace behind) {
    String other; String_CopyPlaces(&other, first, behind);
    return String_ReplacePlaces(text, from, to, &other);
}
REPLACE(0x6276B0, 36, String_ReplaceByPlaces, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

// Every letter of a range through a function, into another place.
using LetterChange = int (*)(int letter);
TextPlace* Letters_Transform(TextPlace* result, TextPlace from, TextPlace behind, TextPlace to, LetterChange change) {
    TextPlace end = to; end.Advance(static_cast<int>(behind.at - from.at));
    char* put = to.at;
    for (const char* letter = from.at; letter != behind.at; ++letter) *put++ = static_cast<char>(change(*letter));
    *result = end;
    return result;
}
REPLACE(0x6258E0, 0, Letters_Transform, s0, s1, s2, s3, s4, s5, s6, s7)
}  // namespace pvzre::containers
