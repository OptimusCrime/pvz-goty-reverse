// The blinking caret of a field to write in, and the caret of Windows that goes along when the program has its switch for that set (re/framework_input.md).
#include "framework/tables/widget_tables.h"
#include "game_data.h"
#include "framework/widgets/widget_rows.h"

namespace pvzre {
void Widget_GotFocus(Widget* widget);
void Widget_LostFocus(Widget* widget);
void Widget_Update(void* widget);

namespace {
constexpr int kProgramWindow = 0x374, kProgramWidth = 0xC0, kProgramHeight = 0xC4, kSystemCaret = 0x39E, kFromBorder = 10;
template <class T> T& Of(App* app, int place) { return *reinterpret_cast<T*>(reinterpret_cast<char*>(app) + place); }
// Where the original keeps the addresses of the calls for the caret of Windows.
constexpr WindowsPlace g_caretCalls{0x6D52A8};
enum CaretCall : int { kSetPlace = 0, kCreate = 4, kDestroy = 8, kShow = 0xC, kHide = 0x10 };
int KeepInside(int value, int size) { return value < kFromBorder ? kFromBorder : value > size - kFromBorder ? size - kFromBorder : value; }
bool HasSystemCaret(Edit* edit) { return edit->manager && Of<bool>(edit->manager->app, kSystemCaret); }
}  // namespace

void EditWidget_UpdateCaretPos(Edit* edit) {
    App* app = edit->manager->app;
    Shift at;
    CallVirtual(edit, &ContainerTable::GetAbsolutePosition, &at);
    const int x = KeepInside(at.x, Of<int>(app, kProgramWidth)), y = KeepInside(at.y, Of<int>(app, kProgramHeight));
    CallLibrary<int>(g_caretCalls, kSetPlace, x, y);
}
REPLACE_VOID(0x556BB0, 0, EditWidget_UpdateCaretPos, ecx)

void EditWidget_GotFocus(Edit* edit) {
    Widget_GotFocus(edit);
    if (HasSystemCaret(edit)) {
        App* app = edit->manager->app;
        CallLibrary<int>(g_caretCalls, kCreate, Of<void*>(app, kProgramWindow), 0, 0, 0);
        EditWidget_UpdateCaretPos(edit);
        CallLibrary<int>(g_caretCalls, kShow, Of<void*>(app, kProgramWindow));
    }
    edit->caretSeen = true;
    edit->blink = 0;
    Tell(edit, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x556C50, 0, EditWidget_GotFocus, ecx)

void EditWidget_LostFocus(Edit* edit) {
    Widget_LostFocus(edit);
    if (HasSystemCaret(edit)) {
        CallLibrary<int>(g_caretCalls, kHide, Of<void*>(edit->manager->app, kProgramWindow));
        CallLibrary<int>(g_caretCalls, kDestroy);
    }
    edit->caretSeen = false;
    Tell(edit, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x556CE0, 0, EditWidget_LostFocus, ecx)

void EditWidget_Update(Edit* edit) {
    Widget_Update(edit);
    if (!edit->focused) return;
    if (Of<bool>(edit->manager->app, kSystemCaret)) EditWidget_UpdateCaretPos(edit);
    if (++edit->blink <= edit->blinkTime) return;
    Tell(edit, &ContainerTable::MarkDirty);
    edit->blink = 0;
    edit->caretSeen = !edit->caretSeen;
}
REPLACE_VOID(0x556D50, 0, EditWidget_Update, ecx)
}  // namespace pvzre
