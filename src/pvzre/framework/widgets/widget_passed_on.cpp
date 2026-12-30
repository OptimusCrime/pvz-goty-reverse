// The game's tables name copies of their own of what they leave to the framework (re/small_functions.md).
#include "framework/widgets/widget_rows.h"

namespace pvzre {
void ButtonWidget_Destruct(ButtonWidget* button);
void Widget_MouseMove(void* widget, int x, int y);
void Widget_MouseDownCounted(Widget* widget, int x, int y, int clicks);
void Widget_MouseUpCounted(Widget* widget, int x, int y, int clicks);

void Widget_RemovedDefault(Widget* widget, WidgetManager* manager) { WidgetContainer_RemovedFromManager(widget, manager); }
REPLACE_VOID(0x40A1B0, 4, Widget_RemovedDefault, ecx, s0)

void Widget_MouseUpDefault(Widget* widget, int x, int y, int clicks) { Widget_MouseUpCounted(widget, x, y, clicks); }
REPLACE_VOID(0x44BF30, 12, Widget_MouseUpDefault, ecx, s0, s1, s2)

void ButtonWidget_DestructJump(ButtonWidget* button) { ButtonWidget_Destruct(button); }
REPLACE_VOID(0x44BF40, 0, ButtonWidget_DestructJump, ecx)

void Widget_MouseDownDefault(Widget* widget, int x, int y, int clicks) { Widget_MouseDownCounted(widget, x, y, clicks); }
REPLACE_VOID(0x45C760, 12, Widget_MouseDownDefault, ecx, s0, s1, s2)

void Widget_MouseMoveDefault(Widget* widget, int x, int y) { Widget_MouseMove(widget, x, y); }
REPLACE_VOID(0x45C770, 8, Widget_MouseMoveDefault, ecx, s0, s1)
}  // namespace pvzre
