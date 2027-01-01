// What every widget can do: place, colours, visibility, focus, clicks (re/framework_input.md).
#include "framework/tables/widget_tables.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/widgets/widget_shared.h"

namespace pvzre {
namespace {
constexpr Colour kBlack{0, 0, 0, 255};
// Longer, filled up with black. A list of the original's grows by half, or to what is needed.
void MakeLonger(Row<Colour>& colours, int count) {
    const int before = colours.Count(), room = colours.first ? static_cast<int>(colours.room - colours.first) : 0;
    if (room < count) {
        const int bigger = room + room / 2 < count ? count : room + room / 2;
        auto* block = static_cast<Colour*>(Library_New(bigger * sizeof(Colour)));
        for (int i = 0; i < before; ++i) block[i] = colours.first[i];
        if (colours.first) Library_Delete(colours.first);
        colours.first = block;
        colours.room = block + bigger;
    }
    for (int i = before; i < count; ++i) colours.first[i] = kBlack;
    colours.behind = colours.first + count;
}
void SetColour(Widget* widget, int index, const Colour& colour) { CallVirtual(widget, &WidgetTable::SetColor, index, &colour); }
// A click by its number: 3 the middle button, below 0 the right one, else the left one.
void TellButton(Widget* widget, Entry<void(int x, int y, int button, int clicks)> WidgetTable::*entry, int x, int y, int clicks) {
    if (clicks == 3) CallVirtual(widget, entry, x, y, 2, 1);
    else if (clicks >= 0) CallVirtual(widget, entry, x, y, 0, clicks);
    else CallVirtual(widget, entry, x, y, 1, -clicks);
}
Colour& g_noColour = GameVariable<Colour>(0x7E4F18);
int& g_noColourMade = GameVariable<int>(0x7E4F28);
}  // namespace

bool Widget_IsPointVisible(Widget*, int, int) { return true; }
REPLACE(0x550320, 8, Widget_IsPointVisible, ecx, s0, s1)

void Widget_SetVisible(Widget* widget, bool visible) {
    if (widget->visible == visible) return;
    widget->visible = visible;
    Tell(widget, visible ? &ContainerTable::MarkDirty : &ContainerTable::MarkDirtyFull);
    if (widget->manager) WidgetManager_RefreshMouse(widget->manager);
}
REPLACE_VOID(0x550330, 4, Widget_SetVisible, ecx, s0)

void Widget_DrawOverlayWithPriority(Widget* widget, Graphics* paper, int) { CallVirtual(widget, &WidgetTable::DrawOverlay, paper); }
REPLACE_VOID(0x5503A0, 8, Widget_DrawOverlayWithPriority, ecx, s0, s1)

void Widget_SetColorsRGB(Widget* widget, const ColourRGB* colours, int count) {
    widget->colours.behind = widget->colours.first;
    for (int i = 0; i < count; ++i) SetColour(widget, i, {colours[i].red, colours[i].green, colours[i].blue, 255});
    Tell(widget, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x5503D0, 8, Widget_SetColorsRGB, ecx, s0, s1)

void Widget_SetColors(Widget* widget, const Colour* colours, int count) {
    widget->colours.behind = widget->colours.first;
    for (int i = 0; i < count; ++i) SetColour(widget, i, colours[i]);
    Tell(widget, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x5504D0, 8, Widget_SetColors, ecx, s0, s1)

void Widget_SetColor(Widget* widget, int index, const Colour* colour) {
    if (index >= widget->colours.Count()) MakeLonger(widget->colours, index + 1);
    widget->colours.first[index] = *colour;
    Tell(widget, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x5505D0, 8, Widget_SetColor, ecx, s0, s1)

// Black if there is none; the original makes that colour when it is first asked for one.
Colour* Widget_GetColorOr(Widget* widget, int index) {
    if (!(g_noColourMade & 1)) {
        g_noColourMade |= 1;
        g_noColour = kBlack;
    }
    return index < widget->colours.Count() ? &widget->colours.first[index] : &g_noColour;
}
REPLACE(0x550680, 4, Widget_GetColorOr, ecx, s0)

Colour* Widget_GetColor(Widget* widget, Colour* result, int index, const Colour* otherwise) {
    *result = index < widget->colours.Count() ? widget->colours.first[index] : *otherwise;
    return result;
}
REPLACE(0x5506E0, 12, Widget_GetColor, ecx, s0, s1, s2)

void Widget_Resize(Widget* widget, int x, int y, int width, int height) {
    const Rect& p = widget->place;
    if (p.x == x && p.y == y && p.width == width && p.height == height) return;
    Tell(widget, &ContainerTable::MarkDirtyFull);
    widget->place = {x, y, width, height};
    Tell(widget, &ContainerTable::MarkDirty);
    if (widget->manager) WidgetManager_RefreshMouse(widget->manager);
}
REPLACE_VOID(0x550750, 16, Widget_Resize, ecx, s0, s1, s2, s3)

void Widget_ResizeTo(Widget* widget, const Rect* place) { CallVirtual(widget, &WidgetTable::Resize, place->x, place->y, place->width, place->height); }
REPLACE_VOID(0x5507E0, 4, Widget_ResizeTo, ecx, s0)

void Widget_Move(Widget* widget, int x, int y) { CallVirtual(widget, &WidgetTable::Resize, x, y, widget->place.width, widget->place.height); }
REPLACE_VOID(0x550820, 8, Widget_Move, ecx, s0, s1)

bool Widget_WantsFocus(Widget* widget) { return widget->wantsFocus; }
REPLACE(0x550860, 0, Widget_WantsFocus, ecx)

// The mouse is looked at again if it is over the widget. That place is the screen's, the widget's one its parent's.
void Widget_SetDisabled(Widget* widget, bool disabled) {
    if (widget->disabled == disabled) return;
    widget->disabled = disabled;
    if (disabled && widget->manager) CallVirtual(widget->manager, &ContainerTable::ForgetWidget, widget);
    Tell(widget, &ContainerTable::MarkDirty);
    if (disabled || !widget->manager || !CallVirtual(widget, &WidgetTable::Contains, widget->manager->mouseX, widget->manager->mouseY)) return;
    WidgetManager_SetMousePosition(widget->manager, widget->manager->mouseX, widget->manager->mouseY);
}
REPLACE_VOID(0x550880, 4, Widget_SetDisabled, ecx, s0)

void Widget_GotFocus(Widget* widget) { widget->focused = true; }
REPLACE_VOID(0x550950, 0, Widget_GotFocus, ecx)

void Widget_LostFocus(Widget* widget) { widget->focused = false; }
REPLACE_VOID(0x550970, 0, Widget_LostFocus, ecx)


void Widget_KeyDown(Widget* widget, int key) {
    if (key != kKeyTab) return;
    WidgetManager* manager = widget->manager;
    Widget* next = manager->keys[kKeyShift] ? widget->tabBefore : widget->tabNext;
    if (next) CallVirtual(manager, &ContainerTable::SetFocus, next);
}
REPLACE_VOID(0x5509B0, 4, Widget_KeyDown, ecx, s0)

void Widget_ShowFinger(Widget* widget, bool hand) {
    if (widget->manager) Program_SetPointer(widget->manager->app, hand ? Pointer::Hand : Pointer::Arrow);
}
REPLACE_VOID(0x550A30, 4, Widget_ShowFinger, ecx, s0)

void Widget_MouseDownCounted(Widget* widget, int x, int y, int clicks) { TellButton(widget, &WidgetTable::MouseDownButton, x, y, clicks); }
REPLACE_VOID(0x550A80, 12, Widget_MouseDownCounted, ecx, s0, s1, s2)

void Widget_MouseUpCounted(Widget* widget, int x, int y, int clicks) {
    CallVirtual(widget, &WidgetTable::MouseUp, x, y);
    TellButton(widget, &WidgetTable::MouseUpButton, x, y, clicks);
}
REPLACE_VOID(0x550B00, 12, Widget_MouseUpCounted, ecx, s0, s1, s2)

bool Widget_Contains(Widget* widget, int x, int y) { return Inside(widget->place, x, y); }
REPLACE(0x550FC0, 8, Widget_Contains, ecx, s0, s1)

Rect* Widget_GetInsetRect(Widget* widget, Rect* result) {
    const Rect& p = widget->place;
    *result = {p.x + widget->insetLeft, p.y + widget->insetTop, p.width - widget->insetLeft - widget->insetRight, p.height - widget->insetTop - widget->insetBottom};
    return result;
}
REPLACE(0x551020, 4, Widget_GetInsetRect, ecx, s0)

Shift* Point_Add(Shift* point, int x, int y) {
    point->x += x;
    point->y += y;
    return point;
}
REPLACE(0x54BA50, 0, Point_Add, eax, ecx, edx)

// Screens call it, too, whose records know only their own fields.
void Widget_Update(void* widget) { WidgetContainer_Update(static_cast<Widget*>(widget)); }
REPLACE_VOID(0x550990, 0, Widget_Update, ecx)

void Dialog_Update(Dialog* dialog) { Widget_Update(dialog); }
REPLACE_VOID(0x55C9D0, 0, Dialog_Update, ecx)
}  // namespace pvzre
