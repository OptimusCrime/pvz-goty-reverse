// The little window beside the pointer: a heading, a warning and a text in lines (re/dialogs.md).
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"
#include "game/object_calls.h"

namespace pvzre {
struct TextList { void* proxy; int unused[2]; Text* first; Text* last; Text* end; };  // the original's list of texts
ORIGINAL(0x40A6B0, void, Vector_Construct40a6b0, (TextList* list), STACK(0))
ORIGINAL(0x529630, void, Strings_PushBack, (TextList* list, const Text* text), STACK(1) REG(ebx, 0))
ORIGINAL(0x529E10, void, Strings_Free529e10, (Text* first, Text* last, int unused), STACK(2) REG(eax, 0) REG(edi, 1))
ORIGINAL(0x433900, Text*, String_Part, (Text* result, const Text* from, int start, int length), STACK(3) REG(esi, 0) REG(edx, 1) REG(ecx, 2))
ORIGINAL(0x69FD0A, void, FreeBlock, (void* block), STACK(0))
ORIGINAL(0x59EC40, void, Graphics_DrawRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))

// Its texts, its place, whether it is shown and whether its place is its middle, the limits for it, the width of a line.
struct TipTexts { Text heading, body, warning; int x, y, width, height; bool shown, centredOnX; int least, most, lineWidth, blinks; };
static_assert(sizeof(TipTexts) == 0x78);

namespace {
inline void*& g_fontHeading = *reinterpret_cast<void**>(0x72ECF0);
inline void*& g_fontText = *reinterpret_cast<void**>(0x72EF74);
inline const Colour& g_black = *reinterpret_cast<const Colour*>(0x7AACB8);
TipTexts& TextsOf(ToolTip* tip) { return *reinterpret_cast<TipTexts*>(tip); }
int Ascent(void* font) { return CallVirtual<int>(font, kFontAscent); }
int WidthOf(void* font, const Text* text) { return CallVirtual<int>(font, kFontWidth, text); }
int WidthOf(void* font, char letter) { return CallVirtual<int>(font, kFontLetterWidth, static_cast<int>(static_cast<unsigned char>(letter))); }

struct Lines : TextList {
    Lines() { Vector_Construct40a6b0(this); }
    Lines(const Lines&) = delete;
    ~Lines() {
        if (first) {
            Strings_Free529e10(first, last, 0);
            FreeBlock(first);
        }
        FreeBlock(proxy);
    }
    int Count() const { return static_cast<int>(last - first); }
};
}  // namespace

// Breaks the text at its line ends and at the first blank after the width of a line is reached.
void ToolTip_SplitLines(ToolTip* tip, TextList* lines) {
    const TipTexts& texts = TextsOf(tip);
    const Text& body = texts.body;
    const int size = static_cast<int>(body.size);
    const auto at = [&](int i) { return LettersOf(body)[i]; };
    for (int start = 0, i = 0; i != size; start = i) {
        const auto widen = [&](int by) { return by + WidthOf(g_fontText, at(i++)); };
        for (int width = 0;; width = widen(width)) {
            while (i < size && at(i) != ' ' && at(i) != '\n') width = widen(width);
            if (i == size || width >= texts.lineWidth || at(i) == '\n') break;
        }
        MadeWords line;
        String_Part(&line, &body, start, i - start);
        Strings_PushBack(lines, &line);
        if (i < size && at(i) == '\n') ++i;
        while (i < size && at(i) == ' ') ++i;
    }
}
REPLACE_VOID(0x528C10, 8, ToolTip_SplitLines, s0, s1)

// As wide as its widest line, the heading and the warning.
void ToolTip_CalculateSize(ToolTip* tip) {
    constexpr int kNarrower = 30, kNarrowest = 100, kBeside = 10, kAbove = 6, kUnderHeading = 8, kBetween = 2;
    TipTexts& texts = TextsOf(tip);
    Lines lines;
    int widest = WidthOf(g_fontHeading, &texts.heading);
    if (const int warning = WidthOf(g_fontText, &texts.warning); warning > widest) widest = warning;
    texts.lineWidth = widest - kNarrower < kNarrowest ? kNarrowest : widest - kNarrower;
    ToolTip_SplitLines(tip, &lines);
    for (const Text* line = lines.first; line != lines.last; ++line)
        if (const int width = WidthOf(g_fontText, line); width >= widest) widest = width;
    int height = kAbove;
    if (texts.heading.size != 0) height = Ascent(g_fontHeading) + kUnderHeading;
    if (texts.warning.size != 0) height += Ascent(g_fontHeading) + kBetween;
    height += Ascent(g_fontText) * lines.Count();
    texts.width = widest + kBeside;
    texts.height = height + kBetween * lines.Count() - kBetween;
}
REPLACE_VOID(0x528E00, 0, ToolTip_CalculateSize, ecx)

void ToolTip_Draw(ToolTip* tip, Graphics* g) {
    constexpr int kScreenWidth = 800, kBetween = 2, kBlinkTime = 20;
    const TipTexts& texts = TextsOf(tip);
    if (!texts.shown) return;
    int x = texts.x, y = texts.y;
    if (texts.centredOnX) x -= texts.width / 2;
    if (static_cast<double>(texts.least) - g->x > x) x = texts.least - Whole(g->x);
    else if (static_cast<double>(x + texts.width) + g->x > kScreenWidth) x = kScreenWidth - Whole(g->x) - texts.width;
    if (-g->y > y) y = Whole(-g->y);
    else if (texts.most < static_cast<double>(y + texts.height) + g->y) y = texts.most - Whole(g->y) - texts.height;
    const Colour paper{kFull, kFull, 200, kFull};
    Graphics_SetColor(g, &paper);
    Graphics_FillRect(g, x, y, texts.width, texts.height);
    Graphics_SetColor(g, &g_black);
    Graphics_DrawRect(g, x, y, texts.width - 1, texts.height - 1);
    ++y;
    const auto placeOf = [&](void* font, const Text* text) { return (texts.width - WidthOf(font, text)) / 2 + x; };
    if (texts.heading.size != 0) {
        Graphics_SetFont(g, g_fontHeading);
        const int left = placeOf(g_fontHeading, &texts.heading);
        Graphics_DrawString(g, &texts.heading, left, Ascent(g_fontHeading) + y);
        y += Ascent(g_fontHeading) + kBetween;
    }
    if (texts.warning.size != 0) {
        Graphics_SetFont(g, g_fontText);
        const int left = placeOf(g_fontText, &texts.warning), top = Ascent(g_fontText) + y;
        Colour colour{kFull, 0, 0, kFull};
        if (texts.blinks > 0 && texts.blinks % kBlinkTime < kBlinkTime / 2) colour.red = 0;
        Graphics_SetColor(g, &colour);
        Graphics_DrawString(g, &texts.warning, left, top);
        Graphics_SetColor(g, &g_black);
        y += Ascent(g_fontText) + kBetween;
    }
    Lines lines;
    ToolTip_SplitLines(tip, &lines);
    Graphics_SetFont(g, g_fontText);
    for (int i = 0; i < lines.Count(); ++i) {
        Words line;
        String_AssignPart(&line, &lines.first[i], 0, -1);
        const int left = placeOf(g_fontText, &line);
        Graphics_DrawString(g, &line, left, Ascent(g_fontText) + y);
        y += Ascent(g_fontText) + kBetween;
    }
}
REPLACE_VOID(0x529160, 4, ToolTip_Draw, s0, ebx)
}  // namespace pvzre
