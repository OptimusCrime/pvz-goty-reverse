// The framework's dialog: a box to pull about, with header, lines, footer and up to three buttons (re/framework_input.md).
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_shared.h"

namespace pvzre {
struct DialogListener;  // the part of a dialog its buttons tell what happens

namespace {
constexpr int kYes = 1000, kNo = 1001, kNoResult = 0x7FFFFFFF, kNoFooterText = 4;
constexpr int kBetweenTexts = 8;
namespace colour_index { constexpr int Lines = 1, Footer = 2, ButtonText = 3, ButtonTextOver = 4, Ground = 5, Frame = 6; }
constexpr Colour kGround{80, 80, 80, 255}, kFrame{255, 255, 255, 255}, kShadow{0, 0, 0, 128};
template <class Act> void ForButtons(Dialog& dialog, Act act) {
    if (dialog.yes) act(dialog.yes);
    if (dialog.no) act(dialog.no);
    if (dialog.third) act(dialog.third);
}
Dialog& OfPart(DialogListener* part) { return *reinterpret_cast<Dialog*>(reinterpret_cast<char*>(part) - offsetof(Dialog, buttonListener)); }
int Across(const Edges& e) { return e.left + e.right; }
int Upright(const Edges& e) { return e.top + e.bottom; }
int RoomAcross(const Dialog& d, int width) { return width - Across(d.inside) - Across(d.border); }
const Rect& WindowOf(const Dialog& d) { return reinterpret_cast<const Widget*>(d.manager)->place; }
void SetTo(Graphics* paper, Dialog* dialog, int index, const Colour& otherwise) {
    Colour room;
    Graphics_SetColor(paper, CallVirtual<const Colour*>(dialog, &WidgetTable::GetColor, &room, index, &otherwise));
}
int Between(int value, int least, int most) { return value < least ? least : value > most ? most : value; }
}  // namespace

void Dialog_SetColor(Dialog* dialog, int index, const Colour* colour) {
    Widget_SetColor(dialog, index, colour);
    if (index != colour_index::ButtonText && index != colour_index::ButtonTextOver) return;
    ForButtons(*dialog, [&](ButtonWidget* button) { CallVirtual(button, &WidgetTable::SetColor, index - colour_index::ButtonText, colour); });
}
REPLACE_VOID(0x55B690, 8, Dialog_SetColor, ecx, s0, s1)

void Dialog_SetButtonFont(Dialog* dialog, void* font) { ForButtons(*dialog, [=](ButtonWidget* button) { CallVirtual(button, &ButtonTable::SetFont, font); }); }
REPLACE_VOID(0x55B7F0, 4, Dialog_SetButtonFont, ecx, s0)

void Dialog_SetHeaderFont(Dialog* dialog, void* font) { ReplaceFont(dialog->headerFont, font); }
REPLACE_VOID(0x55B890, 4, Dialog_SetHeaderFont, ecx, s0)

void Dialog_SetLinesFont(Dialog* dialog, void* font) { ReplaceFont(dialog->linesFont, font); }
REPLACE_VOID(0x55B8F0, 4, Dialog_SetLinesFont, ecx, s0)

void Dialog_EnsureFonts(Dialog* dialog) {
    if (!dialog->headerFont) dialog->headerFont = FallbackFont(g_program, 14, false);
    if (!dialog->linesFont) dialog->linesFont = FallbackFont(g_program, 12, false);
}
REPLACE_VOID(0x55B950, 0, Dialog_EnsureFonts, ecx)

int Dialog_GetPreferredHeight(Dialog* dialog, int width) {
    Dialog_EnsureFonts(dialog);
    int height = Upright(dialog->inside) + Upright(dialog->border);
    bool any = false;
    if (dialog->header.size) {
        height += FontSays(dialog->headerFont, &FontTable::GetHeight);
        height -= FontSays(dialog->headerFont, &FontTable::GetAscentPadding);
        any = true;
    }
    if (dialog->lines.size) {
        if (any) height += dialog->belowHeader;
        PaperCopy paper;
        Graphics_SetFont(&paper, dialog->linesFont);
        const int lineHeight = FontSays(dialog->linesFont, &FontTable::GetLineSpacing) + dialog->lineSpacing;
        height += CallVirtual(dialog, &WidgetTable::GetWordWrappedHeight, &paper, RoomAcross(*dialog, width) - 4, &dialog->lines, lineHeight);
        any = true;
    }
    if (dialog->footer.size && dialog->kind != kNoFooterText) {
        if (any) height += kBetweenTexts;
        height += FontSays(dialog->headerFont, &FontTable::GetLineSpacing);
        any = true;
    }
    if (dialog->yes) {
        if (any) height += kBetweenTexts;
        height += dialog->buttonHeight + kBetweenTexts;
    }
    return height;
}
REPLACE(0x55BAE0, 4, Dialog_GetPreferredHeight, ecx, s0)

void Dialog_Draw(Dialog* dialog, Graphics* paper) {
    Dialog_EnsureFonts(dialog);
    const int &width = dialog->place.width, &height = dialog->place.height;  // the colours are asked for in between
    if (dialog->box) {
        const Rect box{dialog->border.left, dialog->border.top, width - Across(dialog->border), height - Upright(dialog->border)};
        Paper_Box(paper, &box, dialog->box);
    } else {
        SetTo(paper, dialog, colour_index::Frame, kFrame);
        Graphics_DrawRect(paper, 12, 12, width - 25, height - 25);
        SetTo(paper, dialog, colour_index::Ground, kGround);
        Graphics_FillRect(paper, 13, 13, width - 26, height - 26);
        Graphics_SetColor(paper, &kShadow);
        Graphics_FillRect(paper, width - 12, 24, 12, height - 36);
        Graphics_FillRect(paper, 24, height - 12, width - 24, 12);
    }
    const auto colour = [dialog](int index) { return &dialog->colours.first[index]; };
    int y = dialog->inside.top + dialog->border.top;
    Rect written;
    if (dialog->header.size) {
        void* const& font = dialog->headerFont;
        y += FontSays(font, &FontTable::GetAscent);
        y -= FontSays(font, &FontTable::GetAscentPadding);
        Graphics_SetFont(paper, font);
        Graphics_SetColor(paper, colour(0));
        CallVirtual(dialog, &WidgetTable::WriteCenteredLine, &written, paper, y, &dialog->header);
        y += FontSays(font, &FontTable::GetHeight);
        y -= FontSays(font, &FontTable::GetAscent);
        y += dialog->belowHeader;
    }
    Graphics_SetFont(paper, dialog->linesFont);
    Graphics_SetColor(paper, colour(colour_index::Lines));
    const Rect room{dialog->border.left + dialog->inside.left + 2, y, RoomAcross(*dialog, width) - 4, 0};
    const int lineHeight = FontSays(dialog->linesFont, &FontTable::GetLineSpacing) + dialog->lineSpacing;
    y += CallVirtual(dialog, &WidgetTable::WriteWordWrapped, paper, &room, &dialog->lines, lineHeight, dialog->linesAlign);
    if (dialog->footer.size && dialog->kind != kNoFooterText) {
        y += kBetweenTexts + FontSays(dialog->headerFont, &FontTable::GetLineSpacing);
        Graphics_SetFont(paper, dialog->headerFont);
        Graphics_SetColor(paper, colour(colour_index::Footer));
        CallVirtual(dialog, &WidgetTable::WriteCenteredLine, &written, paper, y, &dialog->footer);
    }
}
REPLACE_VOID(0x55BD70, 4, Dialog_Draw, ecx, s0)

void Dialog_AddedToManager(Dialog* dialog, WidgetManager* manager) {
    WidgetContainer_AddedToManager(dialog, manager);
    ForButtons(*dialog, [=](ButtonWidget* button) { CallVirtual(manager, &ContainerTable::AddWidget, button); });
}
REPLACE_VOID(0x55C240, 4, Dialog_AddedToManager, ecx, s0)

void Dialog_RemovedFromManager(Dialog* dialog, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(dialog, manager);
    ForButtons(*dialog, [=](ButtonWidget* button) { CallVirtual(manager, &ContainerTable::RemoveWidget, button); });
}
REPLACE_VOID(0x55C2D0, 4, Dialog_RemovedFromManager, ecx, s0)

void Dialog_OrderInManagerChanged(Dialog* dialog) {
    ForButtons(*dialog, [=](ButtonWidget* button) { CallVirtual(dialog->manager, &ContainerTable::PutInFront, button, dialog); });
}
REPLACE_VOID(0x55C360, 0, Dialog_OrderInManagerChanged, ecx)

// The buttons share the lowest line: one takes all of it, two or three have gaps beside them.
void Dialog_Resize(Dialog* dialog, int x, int y, int width, int height) {
    Widget_Resize(dialog, x, y, width, height);
    if (!dialog->yes) return;
    const Dialog& d = *dialog;
    const int buttonHeight = d.buttonHeight, count = !d.no ? 1 : d.third ? 3 : 2, beside = count > 1 ? d.besideButtons : 0;
    const int each = count == 1 ? RoomAcross(d, d.place.width) : (RoomAcross(d, d.place.width) - count * beside - d.betweenButtons) / count;
    CallVirtual(d.yes, &WidgetTable::Resize, d.place.x + d.border.left + d.inside.left + beside, d.place.y + d.place.height - d.inside.bottom - d.border.bottom - buttonHeight, each, buttonHeight);
    const auto follow = [&](ButtonWidget* button, const ButtonWidget* before) { CallVirtual(button, &WidgetTable::Resize, before->place.x + each + d.betweenButtons, before->place.y, each, buttonHeight); };
    if (count > 1) follow(d.no, d.yes);
    if (count > 2) follow(d.third, d.no);
}
REPLACE_VOID(0x55C400, 16, Dialog_Resize, ecx, s0, s1, s2, s3)

void Dialog_MouseDown(Dialog* dialog, int x, int y, int, int clicks) {
    if (clicks != 1) return;
    SetPointer(dialog, Pointer::Pulling);
    dialog->pulled = true;
    dialog->gripX = x;
    dialog->gripY = y;
}
REPLACE_VOID(0x55C790, 16, Dialog_MouseDown, ecx, s0, s1, s2, s3)

// It may leave the window by a few points only, and the place it is held at stays inside of it.
void Dialog_MouseDrag(Dialog* dialog, int x, int y) {
    if (!dialog->pulled) return;
    constexpr int kOutside = 8;
    const Rect &place = dialog->place, &window = WindowOf(*dialog);
    const auto pull = [](int from, int at, int& grip, int length, int room) {
        int to = from + at - grip;
        if (to < -kOutside) to = -kOutside;
        else if (to + length > room + kOutside) to = room - length + kOutside;
        grip = Between(from + at - to, kOutside, length - kOutside - 1);
        return to;
    };
    const int toX = pull(place.x, x, dialog->gripX, place.width, window.width), toY = pull(place.y, y, dialog->gripY, place.height, window.height);
    CallVirtual(dialog, &WidgetTable::Move, toX, toY);
}
REPLACE_VOID(0x55C7F0, 8, Dialog_MouseDrag, ecx, s0, s1)

void Dialog_MouseUp(Dialog* dialog, int, int, int, int) {
    if (!dialog->pulled) return;
    SetPointer(dialog, Pointer::Arrow);
    dialog->pulled = false;
}
REPLACE_VOID(0x55C980, 16, Dialog_MouseUp, ecx, s0, s1, s2, s3)

bool Dialog_IsModal(Dialog* dialog) { return dialog->modal; }
REPLACE(0x55C9F0, 0, Dialog_IsModal, ecx)

// The program goes on from in here until there is an answer, the dialog is gone or the program ends.
int Dialog_WaitForResult(Dialog* dialog, bool removes) {
    while (CallVirtual(g_program, &ProgramTable::UpdateStep, nullptr) && dialog->manager && dialog->result == kNoResult) {}
    if (removes) CallVirtual(g_program, &ProgramTable::CloseDialog, dialog->id);
    return dialog->result;
}
REPLACE(0x55CA10, 4, Dialog_WaitForResult, ecx, s0)

void Dialog_ButtonPress(DialogListener* listenerPart, int button) {
    if (button == kYes || button == kNo) CallVirtual(OfPart(listenerPart).listener, &DialogListenerTable::DialogButtonPress, OfPart(listenerPart).id, button);
}
REPLACE_VOID(0x55CA90, 4, Dialog_ButtonPress, ecx, s0)

void Dialog_ButtonDepress(DialogListener* listenerPart, int button) {
    if (button != kYes && button != kNo) return;
    Dialog& dialog = OfPart(listenerPart);
    dialog.result = button;
    CallVirtual(dialog.listener, &DialogListenerTable::DialogButtonDepress, dialog.id, button);
}
REPLACE_VOID(0x55CAE0, 4, Dialog_ButtonDepress, ecx, s0)
}  // namespace pvzre
