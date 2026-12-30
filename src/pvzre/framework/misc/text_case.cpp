// Capitals and small letters, blanks at the ends, codes in addresses and XML (re/framework_app.md, re/framework_widgets.md).
#include "framework/misc/text_shared.h"

namespace pvzre {
using namespace misc;
namespace {
ORIGINAL(0x6A2514, int, Library_ToUpper, (int letter), STACK(0))
ORIGINAL(0x6A2987, int, Library_ToLower, (int letter), STACK(0))
ORIGINAL(0x6A0A3F, int, Library_IsBlank, (int letter), STACK(0))

template <class Change> Text* EachLetter(Text* result, const Text* text, Change change) {
    LocalText made;
    for (int i = 0; i < Length(*text); ++i) String_AddChar(&made, static_cast<char>(change(Letters(*text)[i])));
    return String_Copy(result, &made);
}

struct Sign { const char* name; char letter; };
constexpr Sign kSigns[] = {{"lt", '<'}, {"amp", '&'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}, {"nbsp", ' '}, {"cr", '\n'}};
struct WideSign { const char16_t* name; char16_t letter; };
constexpr WideSign kWideSigns[] = {{u"lt", u'<'}, {u"amp", u'&'}, {u"gt", u'>'}, {u"quot", u'"'}, {u"apos", u'\''}, {u"nbsp", u' '}, {u"cr", u'\n'}};

// "#60" or "#x3c": a letter by its number. What is no number gives 0.
template <class Value> bool IsNumber(const Value& name) { return Length(name) > 1 && Letters(name)[0] == '#'; }
}  // namespace

Text* String_ToUpper(Text* result, const Text* text) { return EachLetter(result, text, Library_ToUpper); }
REPLACE(0x6057E0, 0, String_ToUpper, s0, s1)
Text* String_ToLower(Text* result, const Text* text) { return EachLetter(result, text, Library_ToLower); }
REPLACE(0x6058B0, 0, String_ToLower, s0, s1)

Text* String_ToUpperCopy(Text* result, const Text* text) {
    LocalText copy(text);
    for (int i = 0; i < Length(copy); ++i) Letters(copy)[i] = static_cast<char>(Library_ToUpper(Letters(copy)[i]));
    return String_Copy(result, &copy);
}
REPLACE(0x607CB0, 0, String_ToUpperCopy, s0, s1)

Text* String_Trim(Text* result, const Text* text) {
    int first = 0, last = Length(*text) - 1;
    while (first < Length(*text) && Library_IsBlank(Letters(*text)[first])) ++first;
    while (last >= 0 && Library_IsBlank(Letters(*text)[last])) --last;
    return String_Part(result, text, first, last - first + 1);
}
REPLACE(0x605C80, 0, String_Trim, s0, s1)

// Where one text begins in another; capitals do not matter.
int String_FindNoCase(const char* letters, const char* wanted) {
    const int length = Length(letters), wantedLength = Length(wanted);
    for (int start = 0; start < length; ++start) {
        int at = start, same = 0;
        while (at < length && same < wantedLength && Library_ToLower(letters[at]) == Library_ToLower(wanted[same])) { ++at; ++same; }
        if (same == wantedLength) return at - wantedLength;
    }
    return kNotFound;
}
REPLACE(0x607D80, 0, String_FindNoCase, s0, s1)

// For the address of a web page: signs with a meaning of their own become % and two digits.
Text* String_EncodeUrl(Text* result, const Text* text) {
    constexpr const char* kDigits = "0123456789ABCDEF";
    LocalText made;
    for (int i = 0; i < Length(*text); ++i) {
        const char letter = Letters(*text)[i];
        switch (letter) {
            case '\t': case '\n': case '\r': case ' ': case '%': case '&': case '+': case '?':
                String_InsertLetters(&made, Length(made), 1, '%');
                String_InsertLetters(&made, Length(made), 1, kDigits[letter >> 4 & 0xF]);
                String_InsertLetters(&made, Length(made), 1, kDigits[letter & 0xF]);
                break;
            default: String_InsertLetters(&made, Length(made), 1, letter);
        }
    }
    return String_Copy(result, &made);
}
REPLACE(0x6055A0, 0, String_EncodeUrl, s0, s1)

// Signs written as &name; An unknown name leaves the &.
Text* String_DecodeXml(Text* result, const Text* text) {
    LocalText made;
    for (int i = 0; i < Length(*text); ++i) {
        char letter = Letters(*text)[i];
        const int end = letter == '&' ? IndexOf(*text, ';', i) : kNotFound;
        if (end != kNotFound) {
            LocalText name([&](Text* t) { String_Part(t, text, i + 1, end - i - 1); });
            i = end;
            const Sign* known = nullptr;
            for (const Sign& sign : kSigns)
                if (!known && Equal(name, sign.name)) known = &sign;
            if (known) letter = known->letter;
            else if (IsNumber(name)) {
                int number = letter;
                if (Letters(name)[1] == 'x') {
                    LocalText digits([&](Text* t) { String_Part(t, &name, 2, kWhole); });
                    String_ToInteger(GivenText([&](Text* t) { String_ConcatCText(t, "0x", &digits); }), &number);
                } else String_ToInteger(GivenText([&](Text* t) { String_Part(t, &name, 1, kWhole); }), &number);
                letter = static_cast<char>(number);
            }
        }
        String_AddChar(&made, letter);
    }
    return String_Copy(result, &made);
}
REPLACE(0x607500, 0, String_DecodeXml, s0, s1)

WideText* WideString_DecodeXml(WideText* result, const WideText* text) {
    LocalWideText made;
    for (int i = 0; i < Length(*text); ++i) {
        char16_t letter = Letters(*text)[i];
        const int end = letter == u'&' ? IndexOf(*text, u';', i) : kNotFound;
        if (end != kNotFound) {
            LocalWideText name([&](WideText* t) { WideString_Part(text, t, i + 1, end - i - 1); });
            i = end;
            const WideSign* known = nullptr;
            for (const WideSign& sign : kWideSigns)
                if (!known && Equal(name, sign.name)) known = &sign;
            if (known) letter = known->letter;
            else if (IsNumber(name)) {
                int number = letter;
                WideText digits;  // handed over: freed by the reader of the number
                if (Letters(name)[1] == u'x') {
                    LocalWideText part([&](WideText* t) { WideString_Part(&name, t, 2, kWhole); });
                    WideString_ConcatCText(&digits, u"0x", &part);
                    WideString_ToInteger(digits, &number);
                } else {
                    WideString_Part(&name, &digits, 1, kWhole);
                    WideString_ToInteger(digits, &number);
                }
                letter = static_cast<char16_t>(static_cast<signed char>(number));  // cut to one byte although the text is wide
            }
        }
        WideString_AppendRepeated(&made, 1, letter);
    }
    return CopyWide(result, made);
}
REPLACE(0x607800, 0, WideString_DecodeXml, s0, s1)
}  // namespace pvzre
