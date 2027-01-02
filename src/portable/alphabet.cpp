// See alphabet.h.
#include "portable/alphabet.h"

#include <algorithm>
#include <iterator>

namespace portable {
namespace {
// 0x80 to 0x9F; all others are the same as in Unicode. 0: no such letter.
constexpr char16_t kSpecial[] = {0x20AC, 0, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0,
                                 0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178};
constexpr unsigned char kFirstSpecial = 0x80, kBehindSpecial = 0xA0;
static_assert(std::size(kSpecial) == kBehindSpecial - kFirstSpecial);

void Append(std::string& to, char32_t letter) {
    const auto rest = [&](int shift) { to += static_cast<char>(0x80 | (letter >> shift & 0x3F)); };
    if (letter < 0x80) {
        to += static_cast<char>(letter);
    } else if (letter < 0x800) {
        to += static_cast<char>(0xC0 | letter >> 6);
        rest(0);
    } else if (letter < 0x10000) {
        to += static_cast<char>(0xE0 | letter >> 12);
        rest(6);
        rest(0);
    } else {
        to += static_cast<char>(0xF0 | letter >> 18);
        rest(12);
        rest(6);
        rest(0);
    }
}
char Western(char32_t letter) {
    if (letter < kFirstSpecial || (letter >= kBehindSpecial && letter < 0x100)) return static_cast<char>(letter);
    const auto found = std::ranges::find(kSpecial, letter);
    return found == std::end(kSpecial) || letter == 0 ? '?' : static_cast<char>(kFirstSpecial + (found - std::begin(kSpecial)));
}
}  // namespace

char32_t LetterOf(unsigned char western) { return western >= kFirstSpecial && western < kBehindSpecial ? kSpecial[western - kFirstSpecial] : western; }

std::string ToUtf8(std::string_view western) {
    std::string words;
    for (const char letter : western) Append(words, LetterOf(static_cast<unsigned char>(letter)));
    return words;
}
std::string ToUtf8(std::u16string_view words) {
    std::string all;
    for (std::size_t i = 0; i < words.size(); ++i) {
        char32_t letter = words[i];
        const bool isPair = letter >= 0xD800 && letter < 0xDC00 && i + 1 < words.size();
        if (isPair) letter = 0x10000 + ((letter - 0xD800) << 10) + (words[++i] - 0xDC00);
        Append(all, letter);
    }
    return all;
}
std::string FromUtf8(std::string_view words) {
    std::string western;
    for (std::size_t i = 0; i < words.size();) {
        const auto first = static_cast<unsigned char>(words[i++]);
        int more = first >= 0xF0 ? 3 : first >= 0xE0 ? 2 : first >= 0xC0 ? 1 : 0;
        char32_t letter = more == 0 ? first : first & (0x3F >> more);
        for (; more > 0 && i < words.size(); --more) letter = letter << 6 | (static_cast<unsigned char>(words[i++]) & 0x3F);
        western += Western(letter);
    }
    return western;
}
}  // namespace portable
