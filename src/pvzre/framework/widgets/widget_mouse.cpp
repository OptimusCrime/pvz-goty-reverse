// The window's manager: which widget gets the mouse (re/framework_widgets.md).
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_shared.h"

namespace pvzre {
namespace {
enum MouseButton : int { kLeft = 1, kRight = 2, kMiddle = 4 };
constexpr int kMiddleClicks = 3;  // below 0 the right button, 3 the middle one, others the left one, clicked so often
int ButtonOf(int clicks) { return clicks < 0 ? kRight : clicks == kMiddleClicks ? kMiddle : kLeft; }
void InputCame(WidgetManager& manager) { manager.lastInput = manager.root.updates; }
}  // namespace

// The front one under this point, children before their parents. found also if the only one there does not want the point.
Widget* Widgets_FindAt(WidgetContainer* container, int x, int y, int flags, bool* found, int* insideX, int* insideY) {
    bool passedModal = false;
    flags = container->flagChange.On(flags);
    for (auto* behind = container->children.end; behind != container->children.First(); behind = behind->before) {
        Widget* widget = behind->before->value;
        int own = widget->flagChange.On(flags);
        if (passedModal) own = container->manager->behindModal.On(own);
        if (own & kFlagMouse && widget->visible) {
            const Rect& place = widget->place;
            bool foundInside;
            Widget* child = Widgets_FindAt(widget, x - place.x, y - place.y, own, &foundInside, insideX, insideY);
            if (child || foundInside) {
                *found = true;
                return child;
            }
            Rect room;
            if (widget->takesMouse && Inside(*CallVirtual(widget, &WidgetTable::GetInsetRect, &room), x, y)) {
                *found = true;
                if (CallVirtual(widget, &WidgetTable::IsPointVisible, x - place.x, y - place.y)) {
                    if (insideX) *insideX = x - place.x;
                    if (insideY) *insideY = y - place.y;
                    return widget;
                }
            }
        }
        passedModal |= widget == container->manager->modal;
    }
    *found = false;
    return nullptr;
}
REPLACE(0x54C1A0, 24, Widgets_FindAt, ecx, s0, s1, s2, s3, s4, s5)

Widget* WidgetManager_FindAnyWidget(WidgetManager* manager, int x, int y, int* insideX, int* insideY) {
    bool found;
    return Widgets_FindAt(&manager->root, x, y, WidgetManager_ModalFlags(manager), &found, insideX, insideY);
}
REPLACE(0x54E6A0, 16, WidgetManager_FindAnyWidget, ecx, s0, s1, s2, s3)

Widget* WidgetManager_FindWidget(WidgetManager* manager, int x, int y, int* insideX, int* insideY) {
    Widget* widget = WidgetManager_FindAnyWidget(manager, x, y, insideX, insideY);
    return widget && widget->disabled ? nullptr : widget;
}
REPLACE(0x54E6E0, 16, WidgetManager_FindWidget, ecx, s0, s1, s2, s3)

void WidgetManager_ReleaseAll(WidgetManager* manager) {
    if (!manager->pressed || !manager->buttonsOnPressed) return;
    WidgetManager_SendMouseUps(manager, manager->pressed, manager->buttonsOnPressed);
    manager->buttonsOnPressed = 0;
    manager->pressed = nullptr;
}
REPLACE_VOID(0x54E730, 0, WidgetManager_ReleaseAll, ecx)

// One release for each button held on it. The place is counted from the widget's own, not from the screen's.
void WidgetManager_SendMouseUps(WidgetManager* manager, Widget* widget, int buttons) {
    constexpr int clicks[] = {1, -1, kMiddleClicks};
    for (int i = 0; i < 3; ++i) {
        if (!(buttons & 1 << i)) continue;
        widget->pressed = false;
        CallVirtual(widget, &WidgetTable::MouseUpCounted, manager->mouseX - widget->place.x, manager->mouseY - widget->place.y, clicks[i]);
    }
}
REPLACE_VOID(0x54EA40, 8, WidgetManager_SendMouseUps, ecx, s0, s1)

// From a place in the window to one on the canvas.
void WidgetManager_RemapPointer(WidgetManager* manager, int* x, int* y) {
    const Rect &from = manager->window, &to = manager->canvas;
    if (!from.width || !from.height) return;
    *x = (*x - from.x) * to.width / from.width + to.x;
    *y = (*y - from.y) * to.height / from.height + to.y;
}
REPLACE_VOID(0x54EAD0, 8, WidgetManager_RemapPointer, ecx, s0, s1)

void WidgetManager_MouseEnter(WidgetManager*, Widget* widget) {
    widget->mouseOver = true;
    Tell(widget, &WidgetTable::MouseEnter);
    if (widget->hand) CallVirtual(widget, &WidgetTable::ShowFinger, true);
}
REPLACE_VOID(0x54EB60, 4, WidgetManager_MouseEnter, ecx, s0)

void WidgetManager_MouseLeave(WidgetManager*, Widget* widget) {
    widget->mouseOver = false;
    Tell(widget, &WidgetTable::MouseLeave);
    if (widget->hand) CallVirtual(widget, &WidgetTable::ShowFinger, false);
}
REPLACE_VOID(0x54EBB0, 4, WidgetManager_MouseLeave, ecx, s0)

void WidgetManager_RemovePopup(WidgetManager* manager) {
    Widget* popup = manager->popup;
    if (!popup) return;
    manager->popup = nullptr;
    CallVirtual(manager, &ContainerTable::RemoveWidget, popup);
}
REPLACE_VOID(0x54F6D0, 0, WidgetManager_RemovePopup, ecx)

void WidgetManager_SetMousePosition(WidgetManager* manager, int x, int y) {
    const bool moved = manager->mouseX != x || manager->mouseY != y;
    manager->mouseX = x;
    manager->mouseY = y;
    int insideX = 0, insideY = 0;
    Widget* widget = WidgetManager_FindWidget(manager, x, y, &insideX, &insideY);
    if (widget != manager->under) {
        Widget* before = manager->under;
        manager->under = nullptr;
        if (before) WidgetManager_MouseLeave(manager, before);
        manager->under = widget;
        if (widget) WidgetManager_MouseEnter(manager, widget);
    } else if (!moved) return;
    if (widget) CallVirtual(widget, &WidgetTable::MouseMove, insideX, insideY);
}
REPLACE_VOID(0x54F710, 8, WidgetManager_SetMousePosition, ecx, s0, s1)

// The widgets have changed, the mouse has not.
void WidgetManager_RefreshMouse(WidgetManager* manager) {
    if (!manager->pressed) {
        if (manager->mouseInside) WidgetManager_SetMousePosition(manager, manager->mouseX, manager->mouseY);
    } else if (manager->under && WidgetManager_FindWidget(manager, manager->mouseX, manager->mouseY, nullptr, nullptr) != manager->pressed) LoseMouse(manager);
}
REPLACE_VOID(0x54F810, 0, WidgetManager_RefreshMouse, ecx)

bool WidgetManager_MouseUp(WidgetManager* manager, int x, int y, int clicks) {
    InputCame(*manager);
    const int button = ButtonOf(clicks);
    manager->buttons &= ~button;
    Widget* pressed = manager->pressed;
    const bool its = pressed && manager->buttonsOnPressed & button;
    manager->buttonsOnPressed &= ~button;
    if (its) {
        if (!manager->buttonsOnPressed) manager->pressed = nullptr;
        pressed->pressed = false;
        CallVirtual(pressed, &WidgetTable::MouseUpCounted, x - pressed->place.x, y - pressed->place.y, clicks);
    }
    WidgetManager_SetMousePosition(manager, x, y);
    return true;
}
REPLACE(0x54F8C0, 12, WidgetManager_MouseUp, ecx, s0, s1, s2)

// While a button is held the next one goes to the same widget, but with the place inside the one under the mouse.
bool WidgetManager_MouseDown(WidgetManager* manager, int x, int y, int clicks) {
    InputCame(*manager);
    const int button = ButtonOf(clicks);
    manager->buttons |= button;
    WidgetManager_SetMousePosition(manager, x, y);
    if (manager->popup && !CallVirtual(manager->popup, &WidgetTable::Contains, x, y)) WidgetManager_RemovePopup(manager);
    int insideX = 0, insideY = 0;  // with nothing under the mouse the original hands on what lies on its stack
    Widget* widget = WidgetManager_FindWidget(manager, x, y, &insideX, &insideY);
    if (manager->pressed) widget = manager->pressed;
    manager->lastClicks = button == kRight ? -1 : button == kMiddle ? 2 : 1;
    manager->buttonsOnPressed |= button;
    manager->pressed = widget;
    if (!widget) return true;
    if (CallVirtual(widget, &WidgetTable::WantsFocus)) CallVirtual(manager, &ContainerTable::SetFocus, widget);
    widget->pressed = true;
    CallVirtual(widget, &WidgetTable::MouseDownCounted, insideX, insideY, clicks);
    return true;
}
REPLACE(0x54F9D0, 12, WidgetManager_MouseDown, ecx, s0, s1, s2)

bool WidgetManager_MouseMove(WidgetManager* manager, int x, int y) {
    InputCame(*manager);
    if (manager->buttonsOnPressed) return WidgetManager_MouseDrag(manager, x, y);
    manager->mouseInside = true;
    WidgetManager_SetMousePosition(manager, x, y);
    return true;
}
REPLACE(0x54FB90, 8, WidgetManager_MouseMove, ecx, s0, s1)

// Everything goes to the pressed one; it hears when the mouse leaves it and comes back.
bool WidgetManager_MouseDrag(WidgetManager* manager, int x, int y) {
    InputCame(*manager);
    manager->mouseInside = true;
    manager->mouseX = x;
    manager->mouseY = y;
    if (manager->under && manager->under != manager->pressed) LoseMouse(manager);
    if (!manager->pressed) return true;
    Shift room;
    const Shift corner = *CallVirtual(manager->pressed, &ContainerTable::GetAbsolutePosition, &room);
    CallVirtual(manager->pressed, &WidgetTable::MouseDrag, x - corner.x, y - corner.y);
    Widget* widget = WidgetManager_FindWidget(manager, x, y, nullptr, nullptr);
    if (widget && widget == manager->pressed) {
        if (!manager->under) {
            manager->under = widget;
            WidgetManager_MouseEnter(manager, widget);
        }
    } else if (manager->under) LoseMouse(manager);
    return true;
}
REPLACE(0x54FBF0, 8, WidgetManager_MouseDrag, ecx, s0, s1)

bool WidgetManager_PointerLeft(WidgetManager* manager, int, int) {
    InputCame(*manager);
    manager->mouseInside = false;
    if (manager->under) {
        WidgetManager_MouseLeave(manager, manager->under);
        manager->under = nullptr;
    }
    return true;
}
REPLACE(0x54FD70, 8, WidgetManager_PointerLeft, ecx, s0, s1)
}  // namespace pvzre
