// Texts on a canvas: one line with colour codes, and lines broken to a width (re/framework_fonts.md).
#include <cstring>

#include "framework/tables/font_tables.h"
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
namespace {
constexpr char kCodeSign = '^';
constexpr int kCodeDigits = 6, kCodeLength = kCodeDigits + 2;  // ^RRGGBB^
constexpr char kOldColour[] = "oldclr";                        // in place of the digits: back to the first colour
constexpr int kNoBreak = -1, kOwnColour = -1, kToTheEnd = -1;

int HexDigit(char letter) {
    if (letter >= '0' && letter <= '9') return letter - '0';
    if (letter >= 'A' && letter <= 'F') return letter - 'A' + 10;
    if (letter >= 'a' && letter <= 'f') return letter - 'a' + 10;
    return 0;
}
int CodedColour(const char* digits, int first) {
    if (digits[0] == kOldColour[0]) return std::strncmp(digits, kOldColour, kCodeDigits) == 0 ? first : 0;
    int colour = 0;
    for (int i = 0; i < kCodeDigits; ++i) colour += HexDigit(digits[i]) << 4 * (kCodeDigits - 1 - i);
    return colour;
}
int WidthOf(Font* font, const Text* text) { return CallVirtual(font, &FontTable::StringWidth, text); }
int Asked(Font* font, Entry<int()> FontTable::*entry) { return CallVirtual(font, entry); }
}  // namespace

void Graphics_DrawString(Graphics* g, const Text* text, int x, int y) {
    if (g->now.font) CallVirtual(g->now.font, &FontTable::DrawString, g, x, y, text, &g->now.colour, &g->now.clip);
}
REPLACE_VOID(0x59F130, 12, Graphics_DrawString, ecx, s0, s1, s2)

// Gives the width. The colour of a code stays with the canvas after the line; a code that is cut off ends the text.
int Graphics_WriteString(Graphics* g, const Text* text, int x, int y, int width, Align align, bool draws, int from, int length, int firstColour) {
    if (firstColour == kOwnColour) firstColour = graphics::Color_ToInt(&g->now.colour);
    if (draws && (align == Align::Middle || align == Align::Right)) {
        const int left = width - Graphics_WriteString(g, text, x, y, width, Align::Left, false, from, length, firstColour);
        x += align == Align::Middle ? left / 2 : left;
    }
    const int size = static_cast<int>(text->size), end = length < 0 || from + length > size ? size : from + length;
    const char* letters = LettersOf(*text);
    OwnText piece;
    int written = 0;
    for (int i = from; i < end; ++i) {
        if (letters[i] != kCodeSign || !g->now.readsColourCodes) {
            String_AddChar(&piece, letters[i]);
            continue;
        }
        if (i + 1 < end && letters[i + 1] == kCodeSign) {  // the sign itself
            String_AddChar(&piece, kCodeSign);
            ++i;
            continue;
        }
        if (i > end - kCodeLength) break;
        const int colour = CodedColour(letters + i + 1, firstColour);
        if (draws) {
            Graphics_DrawString(g, &piece, x + written, y);
            const Colour next{colour >> 16 & 0xFF, colour >> 8 & 0xFF, colour & 0xFF, g->now.colour.alpha};
            Graphics_SetColor(g, &next);
        }
        i += kCodeLength - 1;
        written += WidthOf(g->now.font, &piece);
        String_AssignC(&piece, "");
    }
    if (draws) Graphics_DrawString(g, &piece, x + written, y);
    return written + WidthOf(g->now.font, &piece);
}
REPLACE(0x5A0470, 36, Graphics_WriteString, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

// A piece of a text, at most up to a given end. -1: nothing of it is left.
int Graphics_WriteStringHelper(Graphics* g, const Text* text, int x, int y, int width, Align align, bool draws, int from, int length, int firstColour, int end) {
    if (from + length > end) {
        length = end - from;
        if (length <= 0) return -1;
    }
    return Graphics_WriteString(g, text, x, y, width, align, draws, from, length, firstColour);
}
REPLACE(0x5A0890, 0, Graphics_WriteStringHelper, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)

// Broken at the last blank that fits, else in the middle of the word. Gives the height. lastWidth: where the first line begins, and then the width of the last one.
int Graphics_WriteWordWrapped(Graphics* g, const Rect* place, const Text* text, int lineHeight, Align align, int* widest, int end, int* lastWidth, Colour* lastColour) {
    const Colour before = g->now.colour;
    int firstColour = graphics::Color_ToInt(&before);
    if (before.alpha << 24 == static_cast<int>(0xFF000000)) firstColour &= 0xFFFFFF;
    const std::uint32_t size = text->size;
    if (end < 0) end = static_cast<int>(size);
    Font* const font = g->now.font;
    int down = Asked(font, &FontTable::GetAscent);
    down -= Asked(font, &FontTable::GetAscentPadding);
    if (lineHeight == -1) lineHeight = Asked(font, &FontTable::GetLineSpacing);

    const char* letters = LettersOf(*text);
    std::uint32_t i = 0;
    int start = 0, lastBlank = kNoBreak, largest = 0, indent = lastWidth ? *lastWidth : 0, width = indent;
    char letter = 0, previous = 0;
    const auto write = [&](int behind) { return Graphics_WriteStringHelper(g, text, place->x + indent, place->y + down, place->width, align, true, start, behind - start, firstColour, end); };
    const auto report = [&](int lineWidth) {
        if (widest && lineWidth > *widest) *widest = lineWidth;
        if (lastWidth) *lastWidth = lineWidth;
    };
    while (i < size) {
        letter = letters[i];
        if (letter == kCodeSign && g->now.readsColourCodes) {
            if (i + 1 < size) {
                if (letters[i + 1] != kCodeSign) {
                    i += kCodeLength;
                    continue;
                }
                ++i;
            }
        } else if (letter == ' ') {
            lastBlank = static_cast<int>(i);
        } else if (letter == '\n') {  // too wide by one, so it breaks here
            width = place->width + 1;
            lastBlank = static_cast<int>(i++);
        }
        width += CallVirtual(font, &FontTable::CharWidthKern, letter, previous);
        previous = letter;
        if (width <= place->width) {
            ++i;
            continue;
        }
        int lineWidth;
        if (lastBlank != kNoBreak) {
            const int line = static_cast<int>(static_cast<double>(g->now.y) + (place->y + down));
            const Rect& clip = g->now.clip;
            if (line >= clip.y && line < clip.y + clip.height + lineHeight) write(lastBlank);
            lineWidth = width + indent;
            if (lineWidth < 0) break;
            i = static_cast<std::uint32_t>(lastBlank + 1);
            if (letter != '\n')
                while (i < size && letters[i] == ' ') ++i;
        } else {
            if (static_cast<int>(i) < start + 1) ++i;
            lineWidth = write(static_cast<int>(i));
            if (lineWidth < 0) break;
            report(lineWidth);
        }
        if (lineWidth > largest) largest = lineWidth;
        start = static_cast<int>(i);
        lastBlank = kNoBreak;
        width = indent = 0;
        previous = 0;
        down += lineHeight;
    }
    if (start < static_cast<int>(size)) {
        const int lineWidth = write(static_cast<int>(size));
        if (lineWidth >= 0) {
            if (lineWidth > largest) largest = lineWidth;
            report(lineWidth);
            down += lineHeight;
        }
    } else if (letter == '\n') {
        down += lineHeight;
        if (lastWidth) *lastWidth = 0;
    }
    if (lastColour) *lastColour = g->now.colour;
    g->now.colour = before;
    if (widest) *widest = largest;
    return Asked(font, &FontTable::GetDescent) + down - lineHeight;
}
REPLACE(0x5A08F0, 32, Graphics_WriteWordWrapped, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

int Graphics_DrawStringWordWrapped(Graphics* g, const Text* text, int x, int y, int width, int lineHeight, Align align, int* widest) {
    int above = Asked(g->now.font, &FontTable::GetAscent);
    above -= Asked(g->now.font, &FontTable::GetAscentPadding);
    const Rect place{x, y - above, width, 0};
    return Graphics_WriteWordWrapped(g, &place, text, lineHeight, align, widest, kToTheEnd, nullptr, nullptr);
}
REPLACE(0x5A0E10, 28, Graphics_DrawStringWordWrapped, ecx, s0, s1, s2, s3, s4, s5, s6)

int Graphics_GetWordWrappedHeight(const Graphics* g, int width, const Text* text, int lineHeight, int* widest) {
    OwnGraphics measuring(static_cast<Image*>(nullptr));
    measuring.now.font = g->now.font;
    const Rect place{0, 0, width, 0};
    return Graphics_WriteWordWrapped(&measuring, &place, text, lineHeight, Align::Left, widest, kToTheEnd, nullptr, nullptr);
}
REPLACE(0x5A0E90, 16, Graphics_GetWordWrappedHeight, ecx, s0, s1, s2, s3)
}  // namespace pvzre::graphics
