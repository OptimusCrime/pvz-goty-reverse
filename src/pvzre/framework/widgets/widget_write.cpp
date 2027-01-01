// Writing in a widget, and the place beside another one (re/framework_input.md).
#include "framework/tables/widget_tables.h"
#include "game_data.h"
#include "framework/widgets/widget_shared.h"
#include <cstdlib>

namespace pvzre {
namespace {
void* FontOf(const Graphics* paper) { return *reinterpret_cast<void* const*>(reinterpret_cast<const char*>(paper) + 0x40); }
// While something is written, the letters are cut (or not) as the program says it for all widgets.
constexpr int kCutsLetters = 0x4A;
const bool& g_widgetsCutLetters = GameVariable<const bool>(0x722B6E);
template <class Write> int WithCutting(Graphics* paper, Write write) {
    bool& cuts = reinterpret_cast<bool*>(paper)[kCutsLetters];
    const bool before = cuts;
    cuts = g_widgetsCutLetters;
    const int result = write();
    cuts = before;
    return result;
}
int Digits(int number, int* power) {  // power: the first of ten, a hundred ... that is greater
    int digits = 1;
    for (*power = 10; number >= *power; *power *= 10) ++digits;
    return digits;
}
}  // namespace

Rect* Widget_WriteCenteredLine(Widget* widget, Rect* result, Graphics* paper, int y, const Text* text) {
    void* font = FontOf(paper);
    const int width = TextWidth(font, text), x = (widget->place.width - width) / 2;
    Graphics_DrawString(paper, text, x, y);
    const int height = FontSays(font, &FontTable::GetHeight);
    *result = {x, y - FontSays(font, &FontTable::GetAscent), width, height};
    return result;
}
REPLACE(0x550BA0, 16, Widget_WriteCenteredLine, ecx, s0, s1, s2, s3)

// The same with a shadow, which is written first. The place around both is the result.
Rect* Widget_WriteCenteredLineShadow(Widget* widget, Rect* result, Graphics* paper, int y, const Text* text, int red, int green, int blue, int alpha, int shadowRed, int shadowGreen, int shadowBlue, int shadowAlpha, const Shift* shadow) {
    void* font = FontOf(paper);
    const int width = TextWidth(font, text);
    const auto left = [=] { return (widget->place.width - width) / 2; };
    const int x = left();
    const Colour colour{red, green, blue, alpha}, below{shadowRed, shadowGreen, shadowBlue, shadowAlpha};
    Graphics_SetColor(paper, &below);
    Graphics_DrawString(paper, text, left() + shadow->x, y + shadow->y);
    Graphics_SetColor(paper, &colour);
    Graphics_DrawString(paper, text, left(), y);
    const int up = shadow->y > 0 ? 0 : shadow->y, aside = shadow->x > 0 ? 0 : shadow->x;
    const int height = FontSays(font, &FontTable::GetHeight) + std::abs(shadow->y), whole = width + std::abs(shadow->x);
    *result = {x + aside, y - FontSays(font, &FontTable::GetAscent) + up, whole, height};
    return result;
}
REPLACE(0x550C30, 52, Widget_WriteCenteredLineShadow, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, s12)

int Widget_WriteString(Widget*, Graphics* paper, const Text* text, int x, int y, int width, int align, bool draws, int from, int letters) {
    return WithCutting(paper, [=] { return Graphics_WriteString(paper, text, x, y, width, align, draws, from, letters, -1); });
}
REPLACE(0x550D60, 36, Widget_WriteString, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

int Widget_WriteWordWrapped(Widget*, Graphics* paper, const Rect* place, const Text* text, int lineHeight, int align) {
    return WithCutting(paper, [=] { return Graphics_WriteWordWrapped(paper, place, text, lineHeight, align, nullptr, -1, nullptr, nullptr); });
}
REPLACE(0x550DC0, 20, Widget_WriteWordWrapped, ecx, s0, s1, s2, s3, s4)

int Widget_GetWordWrappedHeight(Widget*, Graphics* paper, int width, const Text* text, int lineHeight) { return Graphics_GetWordWrappedHeight(paper, width, text, lineHeight, nullptr); }
REPLACE(0x550E20, 16, Widget_GetWordWrappedHeight, ecx, s0, s1, s2, s3)

int Widget_GetDigitCount(Widget*, int number) {
    int power;
    return Digits(number, &power);
}
REPLACE(0x550E50, 4, Widget_GetDigitCount, ecx, s0)

// The picture has the ten digits side by side.
void Widget_WriteNumberFromStrip(Widget*, Graphics* paper, int number, int x, int y, Picture* digits, int gap) {
    int power;
    const int count = Digits(number, &power), width = Image_GetWidth(digits) / 10;
    for (int i = 0; i < count; ++i) {
        power /= 10;
        const int digit = number / power % 10, at = x + (width + gap) * i;
        Graphics* cut = Graphics_Create(paper);
        Graphics_ClipRect(cut, at, y, width, Image_GetHeight(digits));
        Graphics_DrawImage(cut, digits, at - digit * width, y);
        if (cut) CallVirtual(cut, &ContainerTable::Delete, 1);
    }
}
REPLACE_VOID(0x550E90, 24, Widget_WriteNumberFromStrip, ecx, s0, s1, s2, s3, s4, s5)

// Beside, below, in line with another one; the lowest flag first, so later ones work with what earlier ones have set.
void Widget_Layout(Widget* widget, int flags, Widget* other, int leftPad, int topPad, int widthPad, int heightPad) {
    const bool inside = other == widget->parent;
    const int left = inside ? 0 : other->place.x, top = inside ? 0 : other->place.y, right = left + other->place.width, bottom = top + other->place.height;
    auto [x, y, width, height] = widget->place;
    if (flags & 0x1) width = other->place.width + widthPad;
    if (flags & 0x2) height = other->place.height + heightPad;
    if (flags & 0x10) x = leftPad;
    if (flags & 0x20) y = topPad;
    if (flags & 0x40) width = widthPad;
    if (flags & 0x80) height = heightPad;
    if (flags & 0x100) y = top - height + topPad;         // above
    if (flags & 0x200) y = bottom + topPad;               // below
    if (flags & 0x400) x = right + leftPad;               // on the right
    if (flags & 0x800) x = left - width + leftPad;        // on the left
    if (flags & 0x1000) x = left + leftPad;               // the same edge
    if (flags & 0x2000) x = right - width + leftPad;
    if (flags & 0x4000) y = top + topPad;
    if (flags & 0x8000) y = bottom - height + topPad;
    if (flags & 0x10000) width = right - x + widthPad;    // as far as that edge
    if (flags & 0x20000) width = left - x + widthPad;
    if (flags & 0x40000) height = top - y + heightPad;
    if (flags & 0x80000) height = bottom - y + heightPad;
    if (flags & 0x100000) x = (other->place.width - width) / 2 + left + leftPad;
    if (flags & 0x200000) y = (other->place.height - height) / 2 + top + topPad;
    CallVirtual(widget, &WidgetTable::Resize, x, y, width, height);
}
REPLACE_VOID(0x551090, 24, Widget_Layout, ecx, s0, s1, s2, s3, s4, s5)
}  // namespace pvzre
