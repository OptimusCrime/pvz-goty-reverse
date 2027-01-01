// The field to write in: mouse and keys (re/framework_input.md). Its text, its drawing and the caret of Windows are still the original's.
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_shared.h"

namespace pvzre {
Text* EditWidget_GetDisplayString(Edit* edit);

namespace {
constexpr int kNothingMarked = -1;
int LetterAt(Edit* edit, int x, int y) { return CallVirtual(edit, &EditTable::GetCharAt, x, y); }
bool IsBetween(char letter, char first, char last) { return letter >= first && letter <= last; }
}  // namespace

bool EditWidget_IsPartOfWord(Edit*, char letter) { return IsBetween(letter, 'A', 'Z') || IsBetween(letter, 'a', 'z') || IsBetween(letter, '0', '9') || letter == '_'; }
REPLACE(0x557090, 4, EditWidget_IsPartOfWord, ecx, s0)

// Letters come through KeyChar; the original leaves Z out of them here.
void EditWidget_KeyDown(Edit* edit, int key) {
    if ((key < 'A' || key >= 'Z') && CallVirtual(edit->listener, &EditListenerTable::AllowsKey, edit->id, key)) CallVirtual(edit, &EditTable::ProcessKey, key, 0);
    Widget_KeyDown(edit, key);
}
REPLACE_VOID(0x558E10, 4, EditWidget_KeyDown, ecx, s0)

void EditWidget_KeyChar(Edit* edit, char letter) { CallVirtual(edit, &EditTable::ProcessKey, 0, static_cast<int>(static_cast<unsigned char>(letter))); }
REPLACE_VOID(0x558E80, 4, EditWidget_KeyChar, ecx, s0)

void EditWidget_MouseDown(Edit* edit, int x, int y, int, int clicks) {
    edit->otherEnd = kNothingMarked;
    edit->caret = LetterAt(edit, x, y);
    if (clicks > 1) {
        edit->twiceClicked = true;
        CallVirtual(edit, &EditTable::HiliteWord);
    }
    Tell(edit, &ContainerTable::MarkDirty);
    CallVirtual(edit, &EditTable::FocusCursor, false);
}
REPLACE_VOID(0x559300, 16, EditWidget_MouseDown, ecx, s0, s1, s2, s3)

void EditWidget_MouseUp(Edit* edit, int x, int y, int, int) {
    if (edit->otherEnd == edit->caret) edit->otherEnd = kNothingMarked;
    if (edit->twiceClicked) {
        edit->otherEnd = kNothingMarked;
        edit->caret = LetterAt(edit, x, y);
        edit->twiceClicked = false;
        CallVirtual(edit, &EditTable::HiliteWord);
    }
    Tell(edit, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x5593A0, 16, EditWidget_MouseUp, ecx, s0, s1, s2, s3)

void EditWidget_MouseDrag(Edit* edit, int x, int y) {
    if (edit->otherEnd == kNothingMarked) edit->otherEnd = edit->caret;
    edit->caret = LetterAt(edit, x, y);
    Tell(edit, &ContainerTable::MarkDirty);
    CallVirtual(edit, &EditTable::FocusCursor, false);
}
REPLACE_VOID(0x559570, 8, EditWidget_MouseDrag, ecx, s0, s1)

void EditWidget_MouseEnter(Edit* edit) { SetPointer(edit, Pointer::Text); }
REPLACE_VOID(0x5595F0, 0, EditWidget_MouseEnter, ecx)

void EditWidget_MouseLeave(Edit* edit) { SetPointer(edit, Pointer::Arrow); }
REPLACE_VOID(0x559620, 0, EditWidget_MouseLeave, ecx)

// Marks the word the caret is in.
void EditWidget_HiliteWord(Edit* edit) {
    const Text* text = EditWidget_GetDisplayString(edit);
    const auto size = [=] { return static_cast<int>(text->size); };  // read again after every question
    const auto isPart = [=](int at) {
        const char* letters = text->capacity < sizeof text->inside ? text->inside : text->elsewhere;
        return CallVirtual(edit, &EditTable::IsPartOfWord, static_cast<int>(static_cast<unsigned char>(letters[at])));
    };
    if (edit->caret < size()) {
        edit->otherEnd = edit->caret;
        while (edit->otherEnd > 0 && isPart(edit->otherEnd - 1)) --edit->otherEnd;
        while (edit->caret < size() - 1 && isPart(edit->caret + 1)) ++edit->caret;
        if (edit->caret < size()) ++edit->caret;
    }
}
REPLACE_VOID(0x559450, 0, EditWidget_HiliteWord, ecx)

void EditWidget_Resize(Edit* edit, int x, int y, int width, int height) {
    Widget_Resize(edit, x, y, width, height);
    CallVirtual(edit, &EditTable::FocusCursor, false);
}
REPLACE_VOID(0x5563F0, 16, EditWidget_Resize, ecx, s0, s1, s2, s3)

// What lies behind has to be drawn, too, if its ground can be seen through.
void EditWidget_MarkDirty(Edit* edit) {
    if (edit->colours.first[0].alpha == 255) WidgetContainer_MarkDirty(edit);
    else WidgetContainer_MarkDirtyFull(edit);
}
REPLACE_VOID(0x559650, 0, EditWidget_MarkDirty, ecx)

void ListWidget_MouseDownForward(Widget* widget, int x, int y, int clicks) { Widget_MouseDownCounted(widget, x, y, clicks); }
REPLACE_VOID(0x559690, 12, ListWidget_MouseDownForward, ecx, s0, s1, s2)
}  // namespace pvzre
