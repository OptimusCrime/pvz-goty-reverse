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

// maybeFits: set to whether every letter has a place in one byte.

// Without the blanks at both ends.

// Where a text stands in another one, large and small letters alike; -1 if it does not.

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

}  // namespace pvzre::containers
