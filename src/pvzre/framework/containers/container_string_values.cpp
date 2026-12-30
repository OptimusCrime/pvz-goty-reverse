// Strings: letters changed, numbers read, from wide letters and back.
#include "game_string.h"

namespace pvzre::containers {
ORIGINAL(0x6A2514, int, Crt_ToUpper, (int letter), STACK(0))
ORIGINAL(0x6A2987, int, Crt_ToLower, (int letter), STACK(0))
ORIGINAL(0x6A0A3F, int, Crt_IsSpace, (int letter), STACK(0))

template <class Change> String* Changed(String* result, const String* text, Change change) {
    String changed;
    for (Size at = 0; at < text->size; ++at) changed.Append(1, static_cast<char>(change(text->Letters()[at])));
    return new (result) String(changed);
}
String* String_ToUpper(String* result, const String* text) { return Changed(result, text, Crt_ToUpper); }
REPLACE(0x6057E0, 0, String_ToUpper, s0, s1)
String* String_ToLower(String* result, const String* text) { return Changed(result, text, Crt_ToLower); }
REPLACE(0x6058B0, 0, String_ToLower, s0, s1)
String* String_ToUpperCopy(String* result, const String* text) {
    String changed(*text);
    for (Size at = 0; at < changed.size; ++at) changed.Letters()[at] = static_cast<char>(Crt_ToUpper(changed.Letters()[at]));
    return new (result) String(changed);
}
REPLACE(0x607CB0, 0, String_ToUpperCopy, s0, s1)
String* String_CopyForPath(String* result, const String* text) { return new (result) String(*text); }
REPLACE(0x605BF0, 0, String_CopyForPath, s0, s1)
String* String_CopyForward(String* result, const String* text) { return new (result) String(*text); }
REPLACE(0x605C50, 0, String_CopyForward, s0, s1)

WideString* String_ToWide(WideString* result, const String* text) {
    WideString wide; wide.Reserve(text->size);
    for (Size at = 0; at < text->size; ++at) wide.Append(1, static_cast<unsigned char>(text->Letters()[at]));
    return new (result) WideString(wide);
}
REPLACE(0x605980, 0, String_ToWide, s0, s1)
WideString* String_ToWideForward(WideString* result, const String* text) { return String_ToWide(result, text); }
REPLACE(0x605C20, 0, String_ToWideForward, s0, s1)
// maybeFits: set to whether every letter has a place in one byte.
String* String_FromWide(String* result, const WideString* text, bool* maybeFits) {
    constexpr char16_t kFirstTooLarge = 0x100;
    String narrow;
    if (maybeFits) *maybeFits = true;
    for (Size at = 0; at < text->size; ++at) {
        const char16_t letter = text->Letters()[at];
        if (maybeFits && *maybeFits) *maybeFits = letter < kFirstTooLarge;
        narrow.Insert(narrow.size, 1, static_cast<char>(letter));
    }
    return new (result) String(narrow);
}
REPLACE(0x605A80, 0, String_FromWide, s0, s1, s2)
String* String_FromWideUnchecked(String* result, const WideString* text) { return String_FromWide(result, text, nullptr); }
REPLACE(0x605BC0, 0, String_FromWideUnchecked, s0, s1)

// Without the blanks at both ends.
String* String_Trim(String* result, const String* text) {
    const int size = static_cast<int>(text->size); int first = 0, last = size - 1;
    while (first < size && Crt_IsSpace(text->Letters()[first])) ++first;
    while (last >= 0 && Crt_IsSpace(text->Letters()[last])) --last;
    return &(new (result) String)->Assign(*text, first, last - first + 1);
}
REPLACE(0x605C80, 0, String_Trim, s0, s1)

// Where a text stands in another one, large and small letters alike; -1 if it does not.
int String_FindNoCase(const char* text, const char* wanted) {
    const int size = static_cast<int>(String::Length(text)), length = static_cast<int>(String::Length(wanted));
    for (int first = 0; first < size; ++first) {
        int same = 0;
        while (first + same < size && same < length && Crt_ToLower(text[first + same]) == Crt_ToLower(wanted[same])) ++same;
        if (same == length) return first;
    }
    return -1;
}
REPLACE(0x607D80, 0, String_FindNoCase, s0, s1)

template <class Letter> bool IsDigit(Letter letter) { return letter >= '0' && letter <= '9'; }
template <class Letter> int HexValue(Letter letter) {  // -1: none
    if (IsDigit(letter)) return letter - '0';
    if (letter >= 'A' && letter <= 'F') return letter - 'A' + 10;
    if (letter >= 'a' && letter <= 'f') return letter - 'a' + 10;
    return -1;
}
// A whole number, also with 0x before it. False, and 0, if there is anything else in the text.
template <class Letter> bool ReadInteger(const BasicString<Letter>& text, int* number) {
    unsigned value = 0;
    *number = 0;
    if (text.size == 0) return false;
    const Letter* letters = text.Letters(); const bool isNegative = letters[0] == '-'; bool isHex = false;
    for (Size at = isNegative; at < text.size; ++at) {
        const Letter letter = letters[at];
        if (!isHex && IsDigit(letter)) value = value * 10 + (letter - '0');
        else if (isHex && HexValue(letter) >= 0) value = value * 16 + HexValue(letter);
        else if ((letter == 'x' || letter == 'X') && at == 1 && value == 0) isHex = true;
        else return false;
    }
    *number = static_cast<int>(isNegative ? 0 - value : value);
    return true;
}
bool String_ToInteger(String text, int* number) { return ReadInteger(text, number); }
REPLACE(0x605D30, 0, String_ToInteger, s0, s1, s2, s3, s4, s5, s6, s7)
bool WideString_ToInteger(WideString text, int* number) { return ReadInteger(text, number); }
REPLACE(0x605F00, 0, WideString_ToInteger, s0, s1, s2, s3, s4, s5, s6, s7)

bool String_ToDouble(String text, double* number) {
    double value = 0, place = .1;
    *number = 0;
    if (text.size == 0) return false;
    const char* letters = text.Letters(); const bool isNegative = letters[0] == '-'; bool isFraction = false;
    for (Size at = isNegative; at < text.size; ++at) {
        const char letter = letters[at];
        if (!isFraction && letter == '.') isFraction = true;
        else if (!IsDigit(letter)) return false;
        else if (isFraction) { value = (letter - '0') * place + value; place /= 10; }
        else value = value * 10 + (letter - '0');
    }
    *number = isNegative ? -value : value;
    return true;
}
REPLACE(0x6060F0, 0, String_ToDouble, s0, s1, s2, s3, s4, s5, s6, s7)
}  // namespace pvzre::containers
