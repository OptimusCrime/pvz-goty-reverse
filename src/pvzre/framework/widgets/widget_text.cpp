// The text of a field to write in: what is seen of it, how long it may be, which part shows (re/framework_input.md).
#include "framework/tables/font_tables.h"
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include "framework/widgets/widget_rows.h"
#include <cstdlib>

namespace pvzre {
struct WidthFont { void* font; int width; };  // the text has to fit into this many pixels in that font; not above 0: the field's own
static_assert(In32Bits(sizeof(Chain<WidthFont>) == sizeof(Edit::widthFonts)));

namespace {
constexpr int kBesideText = 8, kGrabsLate = 5, kBigJump = 10;
Chain<WidthFont>& WidthFonts(Edit* edit) { return reinterpret_cast<Chain<WidthFont>&>(edit->widthFonts); }
void CutLast(Text& text) { String_AssignString(&text, &static_cast<const Text&>(OwnText(&text, 0, LengthOf(text) - 1))); }
}  // namespace

void EditWidget_ClearWidthCheckFonts(Edit* edit) {
    Chain<WidthFont>& fonts = WidthFonts(edit);
    for (auto* node = fonts.First(); node != fonts.end; node = node->next) DeleteObject(node->value.font);
    Chain_Clear(fonts);
}
REPLACE_VOID(0x556150, 0, EditWidget_ClearWidthCheckFonts, ecx)

void EditWidget_AddWidthCheckFont(Edit* edit, void* font, int width) {
    Chain<WidthFont>& fonts = WidthFonts(edit);
    Chain_InsertBefore(fonts, fonts.end, WidthFont{nullptr, 0});
    WidthFont& added = fonts.end->before->value;
    added.width = width;
    added.font = CallVirtual(font, &FontTable::Duplicate);
}
REPLACE_VOID(0x556220, 8, EditWidget_AddWidthCheckFont, ecx, s0, s1)

void EditWidget_SetFont(Edit* edit, void* font, void* maybeWidthFont) {
    DeleteObject(edit->font);
    edit->font = CallVirtual(font, &FontTable::Duplicate);
    EditWidget_ClearWidthCheckFonts(edit);
    if (maybeWidthFont) EditWidget_AddWidthCheckFont(edit, maybeWidthFont, -1);
}
REPLACE_VOID(0x556430, 8, EditWidget_SetFont, ecx, s0, s1)

void EditWidget_SetText(Edit* edit, const Text* text, bool fromStart) {
    String_AssignString(&edit->text, text);
    edit->caret = LengthOf(edit->text);
    edit->otherEnd = 0;
    if (fromStart) edit->firstSeen = 0;
    else CallVirtual(edit, &EditTable::FocusCursor, true);
    Tell(edit, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x556290, 8, EditWidget_SetText, ecx, s0, s1)

Text* EditWidget_GetDisplayString(Edit* edit) {
    if (!edit->dot) return &edit->text;
    if (edit->dots.size != edit->text.size) {
        OwnText dots;
        String_ConstructRepeated(&dots, LengthOf(edit->text), static_cast<unsigned char>(edit->dot));
        String_AssignString(&edit->dots, &dots);
    }
    return &edit->dots;
}
REPLACE(0x556310, 0, EditWidget_GetDisplayString, ecx)

void EditWidget_EnforceMaxPixels(Edit* edit) {
    Chain<WidthFont>& fonts = WidthFonts(edit);
    if (fonts.count == 0) {
        if (edit->widest <= 0) return;
        while (TextWidth(edit->font, &edit->text) > edit->widest) CutLast(edit->text);
        return;
    }
    for (auto* node = fonts.First(); node != fonts.end; node = node->next) {
        int widest = node->value.width;
        if (widest <= 0) widest = edit->widest;
        if (widest <= 0) continue;
        while (TextWidth(node->value.font, &edit->text) > widest) CutLast(edit->text);
    }
}
REPLACE_VOID(0x556DF0, 0, EditWidget_EnforceMaxPixels, ecx)

// Before which letter the caret goes for a place under the mouse: behind a letter from a little right of its middle on.
int EditWidget_GetCharAt(Edit* edit, int x, int) {
    int at = 0;
    const Text* seen = EditWidget_GetDisplayString(edit);
    for (int i = edit->firstSeen; i < LengthOf(*seen); ++i) {
        const OwnText before(seen, edit->firstSeen, i - edit->firstSeen), with(seen, edit->firstSeen, i - edit->firstSeen + 1);
        const int left = TextWidth(edit->font, &before), right = TextWidth(edit->font, &with);
        if (x >= (left + right) / 2 + kGrabsLate) at = i + 1;
    }
    return at;
}
REPLACE(0x558EC0, 8, EditWidget_GetCharAt, ecx, s0, s1)

void EditWidget_FocusCursor(Edit* edit, bool bigJump) {
    const int step = bigJump ? kBigJump : 1;
    while (edit->caret < edit->firstSeen) {
        edit->firstSeen = std::max(edit->firstSeen - step, 0);
        Tell(edit, &ContainerTable::MarkDirty);
    }
    if (!edit->font) return;
    const Text* seen = EditWidget_GetDisplayString(edit);
    const auto caretIsOutside = [=] {
        if (edit->place.width - kBesideText <= 0) return false;
        const OwnText toCaret(seen, 0, edit->caret), hidden(seen, 0, edit->firstSeen);
        const int room = edit->place.width - kBesideText, left = TextWidth(edit->font, &hidden);
        return TextWidth(edit->font, &toCaret) - left >= room;
    };
    while (caretIsOutside()) {
        edit->firstSeen = std::min(edit->firstSeen + step, LengthOf(edit->text) - 1);
        Tell(edit, &ContainerTable::MarkDirty);
    }
}
REPLACE_VOID(0x559020, 4, EditWidget_FocusCursor, ecx, s0)

// Drawn twice: the whole text, then the marked part or the caret in other colours, cut out of a second one.
void EditWidget_Draw(Edit* edit, Graphics* paper) {
    enum Colours { kGround, kFrame, kText, kMarked, kMarkedText };
    constexpr int kFontSize = 10, kEdge = kBesideText / 2, kCaretWidth = 2, kToTheEnd = -1;
    if (!edit->font) edit->font = FallbackFont(edit->manager->app, kFontSize, false);
    const Text* seen = EditWidget_GetDisplayString(edit);
    const Rect& place = edit->place;
    const auto colour = [=](Graphics* on, Colours which) { Graphics_SetColor(on, &edit->colours.first[which]); };
    const auto height = [=] { return FontSays(edit->font, &FontTable::GetHeight); };
    const auto placeOf = [=](int letter) {
        const OwnText before(seen, 0, letter), hidden(seen, 0, edit->firstSeen);
        const int left = TextWidth(edit->font, &hidden);
        return TextWidth(edit->font, &before) - left;
    };
    colour(paper, kGround);
    Graphics_FillRect(paper, 0, 0, place.width, place.height);
    for (const bool marked : {false, true}) {
        Graphics* sheet = Graphics_Create(paper);
        Graphics_SetFont(sheet, edit->font);
        if (marked) {
            int from = placeOf(edit->caret), to = from + kCaretWidth;
            if (edit->otherEnd != -1 && edit->caret != edit->otherEnd) to = placeOf(edit->otherEnd);
            if (!edit->caretSeen) from += kCaretWidth;
            const int room = place.width - kBesideText;
            from = std::min(std::max(from, 0), room);
            to = std::min(std::max(to, 0), room);
            const int tall = height(), y = (place.height - height()) / 2;
            Graphics_ClipRect(sheet, std::min(from, to) + kEdge, y, std::abs(to - from), tall);
        } else Graphics_ClipRect(sheet, kEdge, 0, place.width - kBesideText, place.height);
        const bool active = edit->focused || edit->unused;
        if (marked && active) {
            colour(sheet, kMarked);
            Graphics_FillRect(sheet, 0, 0, place.width, place.height);
        }
        colour(sheet, marked && active ? kMarkedText : kText);
        {
            const OwnText shown(seen, edit->firstSeen, kToTheEnd);
            const int ascent = FontSays(edit->font, &FontTable::GetAscent);
            Graphics_DrawString(sheet, &shown, kEdge, (place.height - height()) / 2 + ascent);
        }
        DeleteObject(sheet);
    }
    colour(paper, kFrame);
    Graphics_DrawRect(paper, 0, 0, place.width - 1, place.height - 1);
}
REPLACE_VOID(0x5564B0, 4, EditWidget_Draw, ecx, s0)
}  // namespace pvzre
