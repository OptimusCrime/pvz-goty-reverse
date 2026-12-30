// Numbers in texts, and texts between narrow and wide letters (re/framework_app.md).
#include "framework/misc/text_shared.h"
#include "game/tables.h"

namespace pvzre {
using namespace misc;
namespace {
// "-12", "0x1F": x counts only as the second letter, after nothing but zeros.
template <class T> bool ReadInteger(const T& text, int* value) {
    *value = 0;
    if (Length(text) == 0) return false;
    int base = 10, start = 0;
    const bool negative = Letters(text)[0] == '-';
    if (negative) start = 1;
    std::uint32_t number = 0;
    for (int i = start; i < Length(text); ++i) {
        const int letter = Letters(text)[i];
        const bool digit = letter >= '0' && letter <= '9';
        if (base == 10 && digit) number = number * 10 + letter - '0';
        else if (base == 16 && digit) number = number * 16 + letter - '0';
        else if (base == 16 && letter >= 'A' && letter <= 'F') number = number * 16 + letter - 'A' + 10;
        else if (base == 16 && letter >= 'a' && letter <= 'f') number = number * 16 + letter - 'a' + 10;
        else if ((letter == 'x' || letter == 'X') && i == 1 && number == 0) base = 16;
        else return false;
        *value = static_cast<int>(number);
    }
    *value = static_cast<int>(negative ? 0 - number : number);
    return true;
}
template <class T, void (*Free)(T*)> bool ReadGivenInteger(T& text, int* value) {
    const bool good = ReadInteger(text, value);
    if (!good) *value = 0;
    Free(&text);
    return good;
}

// How the player's language writes numbers: the record of the library.
void*& g_numberStyle = *reinterpret_cast<void**>(0x7E384C);
constexpr int kSeparator = 8, kGrouping = 0xC;  // places in its table
constexpr char kNoMoreGroups = 0x7F;
char* WriteDigit(char* at, int* number) {
    *--at = static_cast<char>(*number % 10 + '0');
    *number /= 10;
    return at;
}
}  // namespace

bool String_ToInteger(Text text, int* value) { return ReadGivenInteger<Text, String_Free>(text, value); }
REPLACE(0x605D30, 0, String_ToInteger, s0, s1, s2, s3, s4, s5, s6, s7)
bool WideString_ToInteger(WideText text, int* value) { return ReadGivenInteger<WideText, WideString_Free>(text, value); }
REPLACE(0x605F00, 0, WideString_ToInteger, s0, s1, s2, s3, s4, s5, s6, s7)

bool String_ToDouble(Text text, double* value) {
    constexpr double kTenth = 0.1;
    double number = 0;
    bool good = Length(text) != 0;
    if (good) {
        int i = 0;
        const bool negative = Letters(text)[0] == '-';
        if (negative) ++i;
        const auto isDigit = [&] { return Letters(text)[i] >= '0' && Letters(text)[i] <= '9'; };
        for (; i < Length(text) && isDigit(); ++i) number = number * 10 + (Letters(text)[i] - '0');
        if (i < Length(text)) {
            good = Letters(text)[i] == '.';
            ++i;
            double weight = kTenth;
            for (; good && i < Length(text); ++i) {
                good = isDigit();
                if (good) number += (Letters(text)[i] - '0') * weight;
                weight /= 10;
            }
        }
        if (good && negative) number = -number;
    }
    *value = good ? number : 0;
    String_Free(&text);
    return good;
}
REPLACE(0x6060F0, 0, String_ToDouble, s0, s1, s2, s3, s4, s5, s6, s7)

// 12345 as "12,345", with the groups of the language.
Text* String_WithThousands(Text* result, int number) {
    if (number == 0) return String_FromC(result, "0");
    const bool negative = number < 0;
    if (negative) number = static_cast<int>(0u - static_cast<std::uint32_t>(number));
    char letters[32];
    char* const end = letters + sizeof letters;
    char* at = end;
    LocalText groups([&](Text* t) { CallVirtual<void>(g_numberStyle, kGrouping, t); });
    const char* group = Letters(groups);
    if (*group == kNoMoreGroups || *group <= 0) {
        while (number) at = WriteDigit(at, &number);
    } else {
        const char separator = CallVirtual<char>(g_numberStyle, kSeparator);
        int written = 0;
        while (number) {
            at = WriteDigit(at, &number);
            if (number && ++written == *group) {
                *--at = separator;
                written = 0;
                if (group[1] > 0) ++group;
            }
        }
    }
    if (negative) *--at = '-';
    return String_ConstructLetters(result, at, static_cast<int>(end - at));
}
REPLACE(0x606380, 0, String_WithThousands, s0, s1)

WideText* String_ToWide(WideText* result, const Text* text) {
    LocalWideText made;
    WideString_Reserve(&made, Length(*text));
    for (int i = 0; i < Length(*text); ++i) WideString_AppendRepeated(&made, 1, static_cast<unsigned char>(Letters(*text)[i]));
    return CopyWide(result, made);
}
REPLACE(0x605980, 0, String_ToWide, s0, s1)
WideText* String_ToWideForward(WideText* result, const Text* text) { return String_ToWide(result, text); }
REPLACE(0x605C20, 0, String_ToWideForward, s0, s1)

// The upper half of every letter is lost; fits (may be missing) says whether there was one.
Text* String_FromWide(Text* result, const WideText* text, bool* maybeFits) {
    LocalText made;
    if (maybeFits) *maybeFits = true;
    for (int i = 0; i < Length(*text); ++i) {
        const char16_t letter = Letters(*text)[i];
        if (maybeFits && *maybeFits) *maybeFits = letter < 0x100;
        String_InsertLetters(&made, Length(made), 1, static_cast<char>(letter));
    }
    return String_Copy(result, &made);
}
REPLACE(0x605A80, 0, String_FromWide, s0, s1, s2)
Text* String_FromWideUnchecked(Text* result, const WideText* text) { return String_FromWide(result, text, nullptr); }
REPLACE(0x605BC0, 0, String_FromWideUnchecked, s0, s1)
}  // namespace pvzre
