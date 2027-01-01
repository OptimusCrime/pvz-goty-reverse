// The window's manager: focus, dialogs that shut out what lies behind them, keys (re/framework_widgets.md, re/framework_input.md).
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_shared.h"

namespace pvzre {
namespace {
// It is forgotten before it is told.
void LoseFocus(WidgetManager& manager) {
    Widget* widget = manager.focus;
    manager.focus = nullptr;
    Tell(widget, &WidgetTable::LostFocus);
}
bool IsShutOut(WidgetManager* manager, Widget* widget, int flag) { return widget && manager->behindModal.remove & flag && CallVirtual(manager, &ContainerTable::IsBelow, widget, manager->modal); }
}  // namespace

void WidgetManager_RestoreFlags(KeptFlags* kept) {
    kept->flags->inFront = kept->inFront;
    kept->flags->behind = kept->behind;
}
REPLACE_VOID(0x54BA60, 0, WidgetManager_RestoreFlags, ecx)

void WidgetManager_ForgetWidget(WidgetManager* manager, Widget* widget) {
    if (manager->under == widget) LoseMouse(manager);
    if (manager->pressed == widget) {
        manager->pressed = nullptr;
        WidgetManager_SendMouseUps(manager, widget, manager->buttonsOnPressed);
        manager->buttonsOnPressed = 0;
    }
    if (manager->focus == widget) LoseFocus(*manager);
    if (manager->modal == widget) manager->modal = nullptr;
}
REPLACE_VOID(0x54E560, 4, WidgetManager_ForgetWidget, ecx, s0)

// What lies behind it loses mouse and focus, as far as the flags say.
void WidgetManager_SetModal(WidgetManager* manager, Widget* widget, const FlagChange* flags) {
    manager->modal = widget;
    manager->behindModal = *flags;
    if (IsShutOut(manager, manager->under, kFlagMouse)) LoseMouse(manager);
    if (IsShutOut(manager, manager->pressed, kFlagMouse)) {
        Widget* pressed = manager->pressed;
        const int buttons = manager->buttonsOnPressed;
        manager->buttonsOnPressed = 0;
        manager->pressed = nullptr;
        WidgetManager_SendMouseUps(manager, pressed, buttons);
    }
    if (IsShutOut(manager, manager->focus, kFlagKeys)) LoseFocus(*manager);
}
REPLACE_VOID(0x54EC00, 8, WidgetManager_SetModal, ecx, s0, s1)

void WidgetManager_PushModal(WidgetManager* manager, Widget* widget, const FlagChange* flags) {
    Chain_InsertBefore(manager->modals, manager->modals.end, ModalEntry{widget, manager->modal, manager->focus, manager->behindModal});
    WidgetManager_SetModal(manager, widget, flags);
}
REPLACE_VOID(0x54ED90, 8, WidgetManager_PushModal, ecx, s0, s1)

void WidgetManager_AddModal(WidgetManager* manager, Widget* widget) { WidgetManager_PushModal(manager, widget, &manager->usualModal); }
REPLACE_VOID(0x54EE30, 4, WidgetManager_AddModal, ecx, s0)

// Back to what was before; entries whose widget is gone meanwhile are skipped. Only the last one can be closed.
void WidgetManager_PopModal(WidgetManager* manager, Widget* widget) {
    for (bool first = true; manager->modals.count; first = false) {
        const ModalEntry& entry = manager->modals.end->before->value;
        if (first && entry.widget != widget) return;
        const bool last = entry.modalBefore || manager->modals.count == 1;
        WidgetManager_SetModal(manager, entry.modalBefore, &entry.flagsBefore);
        if (!manager->focus) {
            manager->focus = entry.focusBefore;
            if (manager->focus) Tell(manager->focus, &WidgetTable::GotFocus);
        }
        Chain_Take(manager->modals, manager->modals.end->before);  // whichever is the last one now
        if (last) return;
    }
}
REPLACE_VOID(0x54EE60, 4, WidgetManager_PopModal, ecx, s0)

void WidgetManager_Resize(WidgetManager* manager, const Rect* canvas, const Rect* window) {
    manager->root.place.width = canvas->width + 2 * canvas->x;
    manager->root.place.height = canvas->height + 2 * canvas->y;
    manager->canvas = *canvas;
    manager->window = *window;
}
REPLACE_VOID(0x54EF60, 8, WidgetManager_Resize, ecx, s0, s1)

void WidgetManager_SetFocus(WidgetManager* manager, Widget* widget) {
    if (widget == manager->focus) return;
    if (manager->focus) Tell(manager->focus, &WidgetTable::LostFocus);
    if (!widget || widget->manager != manager) {
        manager->focus = nullptr;
        return;
    }
    manager->focus = widget;
    if (manager->windowActive) Tell(widget, &WidgetTable::GotFocus);
}
REPLACE_VOID(0x54EFE0, 4, WidgetManager_SetFocus, ecx, s0)

void WidgetManager_GotFocus(WidgetManager* manager) {
    if (manager->windowActive) return;
    manager->windowActive = true;
    if (manager->focus) Tell(manager->focus, &WidgetTable::GotFocus);
}
REPLACE_VOID(0x54F090, 0, WidgetManager_GotFocus, ecx)

// The window is left: nothing is held any more.
void WidgetManager_LostFocus(WidgetManager* manager) {
    if (!manager->windowActive) return;
    manager->buttons = 0;
    for (int key = 0; key < kKeys; ++key) if (manager->keys[key]) WidgetManager_KeyUp(manager, key);
    manager->windowActive = false;
    if (manager->focus) Tell(manager->focus, &WidgetTable::LostFocus);
}
REPLACE_VOID(0x54F0E0, 0, WidgetManager_LostFocus, ecx)

bool WidgetManager_KeyChar(WidgetManager* manager, char letter) {
    manager->lastInput = manager->root.updates;
    const int code = static_cast<unsigned char>(letter);
    if (code == kKeyTab && manager->keys[kKeyControl]) {
        if (manager->tabWidget) CallVirtual(manager->tabWidget, &WidgetTable::KeyChar, code);
    } else if (manager->focus) CallVirtual(manager->focus, &WidgetTable::KeyChar, code);
    return true;
}
REPLACE(0x54FE20, 4, WidgetManager_KeyChar, ecx, s0)

bool WidgetManager_KeyDown(WidgetManager* manager, int key) {
    manager->lastInput = manager->root.updates;
    if (key >= 0 && key < kKeys) manager->keys[key] = true;
    if (manager->focus) CallVirtual(manager->focus, &WidgetTable::KeyDown, key);
    return true;
}
REPLACE(0x54FEB0, 4, WidgetManager_KeyDown, ecx, s0)

bool WidgetManager_KeyUp(WidgetManager* manager, int key) {
    manager->lastInput = manager->root.updates;
    if (key >= 0 && key < kKeys) manager->keys[key] = false;
    if (key == kKeyTab && manager->keys[kKeyControl]) return true;
    if (manager->focus) CallVirtual(manager->focus, &WidgetTable::KeyUp, key);
    return true;
}
REPLACE(0x54FF20, 4, WidgetManager_KeyUp, ecx, s0)

void WidgetManager_MouseWheel(WidgetManager* manager, int turned) {
    manager->lastInput = manager->root.updates;
    if (manager->focus) CallVirtual(manager->focus, &WidgetTable::MouseWheel, turned);
}
REPLACE_VOID(0x54FDD0, 4, WidgetManager_MouseWheel, ecx, s0)
}  // namespace pvzre
