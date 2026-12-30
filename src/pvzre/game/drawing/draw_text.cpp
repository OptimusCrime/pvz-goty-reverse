// Texts with marks inside them: one line, wrapped lines, letters through a matrix (re/text.md, re/drawing_details.md).
#include <cmath>
#include <cstring>

#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"
#include "game/object_calls.h"

namespace pvzre {
void Image_DrawTransformed(void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode);
struct TextMarks { const char* name; void** font; Colour colour; int lineChange, flags; };  // what the marks met so far have set
void Text_ApplyMark(const char* name, TextMarks* marks);
ORIGINAL(0x446170, void, String_AppendRepeated, (Text* text, int count, char letter), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x405DD0, void, String_AssignLetters, (Text* text, const char* letters, int length), STACK(2) STACK(1) REG(ecx, 0))
void Matrix_Multiply(float* out, const float* left, const float* right);
int Text_DrawLine(Graphics* g, const Text* text, int x, int y, TextMarks* marks, int width, int how, bool draws, int start, int count);

namespace {
enum Place { kLeft = 0, kRight = 1, kMiddle = 2, kLeftCentred = 3, kRightCentred = 4, kMiddleCentred = 5 };
constexpr int kLineEndsAreBlanks = 1;
const char* const g_nothing = reinterpret_cast<const char*>(0x6EB2E8);

// The functions of a font of the framework's.
int Ascent(void* font) { return CallVirtual<int>(font, kFontAscent); }
int AscentPadding(void* font) { return CallVirtual<int>(font, kFontAscentPadding); }
int Descent(void* font) { return CallVirtual<int>(font, kFontDescent); }
int LineSpacing(void* font) { return CallVirtual<int>(font, kFontLineSpacing); }
int WidthOf(void* font, const Text* text) { return CallVirtual<int>(font, kFontWidth, text); }
int WidthOf(void* font, char letter, char before) { return CallVirtual<int>(font, kFontLetterWidthAfter, static_cast<int>(letter), static_cast<int>(before)); }
void DrawWith(void* font, Graphics* g, int x, int y, const Text* text, const Colour* colour) { CallVirtual<void>(font, kFontDraw, g, x, y, text, colour, &g->look[kClipAt]); }
int TopOf(void* font) {
    const int padding = AscentPadding(font);
    return Ascent(font) - padding;
}
}  // namespace

// One line, or a part of a text on one line; every mark on the way counts for what follows. The result is its width.
int Text_DrawLine(Graphics* g, const Text* text, int x, int y, TextMarks* marks, int width, int how, bool draws, int start, int count) {
    void* font = *marks->font;
    if (draws && how >= kRight && how <= kMiddleCentred && how != kLeftCentred) {
        const int left = width - Text_DrawLine(g, text, x, y, marks, width, kLeft, false, start, count);
        x += how == kRight || how == kRightCentred ? left : left / 2;
    }
    const int size = static_cast<int>(text->size), end = count >= 0 && start + count <= size ? start + count : size;
    Words piece;
    int drawn = 0;
    bool afterBlank = false;
    for (int i = start; i < end; ++i) {
        const char letter = LettersOf(*text)[i];
        if (letter == '{') {
            const char* const mark = LettersOf(*text) + i;
            const char* const close = std::strchr(mark + 1, '}');
            if (!close) continue;
            i += static_cast<int>(close - mark);
            if (draws) DrawWith(font, g, x + drawn, y, &piece, &marks->colour);
            drawn += WidthOf(font, &piece);
            String_AssignLetters(&piece, g_nothing, 0);
            Text_ApplyMark(mark + 1, marks);
            font = *marks->font;
            continue;
        }
        if (marks->flags & kLineEndsAreBlanks) {
            if (letter == ' ' || letter == '\n') {
                if (!afterBlank) String_AppendRepeated(&piece, 1, ' ');
                afterBlank = true;
                continue;
            }
            afterBlank = false;
        }
        String_AppendRepeated(&piece, 1, letter);
    }
    if (draws) DrawWith(font, g, x + drawn, y, &piece, &marks->colour);
    return WidthOf(font, &piece) + drawn;
}
REPLACE(0x527FF0, 0, Text_DrawLine, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)

// Breaks a text into lines as wide as the frame: at the last blank that fits, a longer word in its middle. The result is the height.
// Lines above and below what is drawn at all are left out unless all are wanted.
int Text_DrawLines(Graphics* g, const Text* text, const Rect* frame, void* font, int how, bool draws, bool all, int red, int green, int blue, int alpha) {
    TextMarks marks{g_nothing, &font, {red, green, blue, alpha}, 0, 0};
    const int size = static_cast<int>(text->size);
    void* now = font;
    int y = TopOf(now), lineHeight = LineSpacing(now) + marks.lineChange;
    int start = 0, i = 0, width = 0, blank = -1;
    char letter = 0, before = 0;
    const auto drawFrom = [&](int count) { return Text_DrawLine(g, text, frame->x, frame->y + y, &marks, frame->width, how, draws, start, count); };
    while (i < size) {
        letter = LettersOf(*text)[i];
        if (letter == '{') {
            const char* const mark = LettersOf(*text) + i;
            if (const char* close = std::strchr(mark + 1, '}')) {
                i += static_cast<int>(close - mark) + 1;
                const int topBefore = TopOf(now);
                const Colour colour = marks.colour;  // the colours come when the line is drawn
                Text_ApplyMark(mark + 1, &marks);
                marks.colour = colour;
                now = *marks.font;
                const int top = TopOf(now);
                lineHeight = LineSpacing(now) + marks.lineChange;
                y += top - topBefore;
                continue;
            }
        } else if (letter == ' ' || (letter == '\n' && (marks.flags & kLineEndsAreBlanks))) {
            blank = i;
            letter = ' ';
        } else if (letter == '\n') {
            width = frame->width + 1;  // too wide at once
            blank = i++;
        }
        width += WidthOf(now, letter, before);
        before = letter;
        if (width <= frame->width) { ++i; continue; }
        int drawn;
        if (blank != -1) {
            const int at = Whole(g->y) + frame->y + y;
            const Rect& clip = ClipOf(*g);
            if ((at >= clip.y && at < clip.height + clip.y + lineHeight) || all) drawFrom(blank - start);
            drawn = width;
            if (drawn < 0) break;
            i = blank + 1;
            if (letter != '\n')
                while (i < size && (LettersOf(*text)[i] == ' ' || ((marks.flags & kLineEndsAreBlanks) && LettersOf(*text)[i] == '\n'))) ++i;
        } else {
            if (i < start + 1) ++i;
            drawn = drawFrom(i - start);
            if (drawn < 0) break;
        }
        y += lineHeight;
        start = i;
        blank = -1;
        width = 0;
        before = 0;
    }
    if (start < size) {
        if (drawFrom(size - start) >= 0) y += lineHeight;
    } else if (letter == '\n') y += lineHeight;
    return Descent(now) + y - lineHeight;
}
REPLACE(0x5282D0, 0, Text_DrawLines, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)

int Text_DrawWrapped(const Text* text, const Rect* frame, const Colour* colour, Graphics* g, void* font, int how, bool all) {
    Words shown;
    Text_Lookup(&shown, text);
    Rect at = *frame;
    if (how >= kLeftCentred && how <= kMiddleCentred)
        at.y += (frame->height - Text_DrawLines(g, &shown, &at, font, how, false, all, colour->red, colour->green, colour->blue, colour->alpha)) / 2;
    return Text_DrawLines(g, &shown, &at, font, how, true, all, colour->red, colour->green, colour->blue, colour->alpha);
}
REPLACE(0x5287C0, 0, Text_DrawWrapped, edx, ebx, ecx, s0, s1, s2, s3)
}  // namespace pvzre
