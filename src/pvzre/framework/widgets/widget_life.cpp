// What all widgets have in common when they are made, and how each kind goes: its own things first, then those of the kind below it.
#include "framework/tables/widget_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/library.h"
#include "framework/widgets/widget_rows.h"
#include "framework/tables/our_widget_tables.h"

namespace pvzre {
void EditWidget_ClearWidthCheckFonts(Edit* edit);
void WidgetContainer_AddWidget(Widget* container, Widget* child);
void WidgetContainer_RemoveWidget(Widget* container, Widget* child);
Scrollbutton* ScrollbuttonWidget_Construct(Scrollbutton* button, int id, void* listener, int arrow);
inline void ListLines_Destruct(Row<Text>* lines) { return Same<void>(containers::StringVector_Destruct, lines); }

namespace {
struct WidthFont { void* font; int width; };
Chain<WidthFont>& WidthFonts(Edit* edit) { return reinterpret_cast<Chain<WidthFont>&>(edit->widthFonts); }
constexpr int kBarColours = 6, kListColours = 6, kEditColours = 5;
constexpr ColourRGB kOfBar[kBarColours] = {{232, 232, 232}, {48, 48, 48}, {212, 212, 212}, {0, 0, 0}, {132, 132, 132}, {255, 255, 255}};
// Ground, frame, text, text under the mouse, ground of the selected line, its text.
constexpr ColourRGB kOfList[kListColours] = {{255, 255, 255}, {255, 255, 255}, {0, 0, 0}, {0, 192, 0}, {0, 0, 128}, {255, 255, 255}};
constexpr ColourRGB kOfEdit[kEditColours] = {{255, 255, 255}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {255, 255, 255}};
}  // namespace

WidgetContainer* WidgetContainer_Construct(WidgetContainer* container) {
    SetTable(container, kContainerTable);
    Chain_Construct(container->children);
    container->flagChange = {0, 0};
    container->place = {0, 0, 0, 0};
    container->parent = nullptr;
    container->manager = nullptr;
    container->childrenChanged = false;
    container->updating = {container->children.owner, container->children.end};
    container->updateSeen = container->updates = 0;
    container->marked = container->seeThrough = false;
    container->cutsToSize = true;
    container->overlayOrder = container->layer = 0;
    return container;
}
REPLACE(0x54BA90, 0, WidgetContainer_Construct, ecx)

void WidgetContainer_Destruct(WidgetContainer* container) {
    SetTable(container, kContainerTable);
    Chain_Destruct(container->children);
}
REPLACE_VOID(0x54BBF0, 0, WidgetContainer_Destruct, ecx)

Widget* WidgetContainer_Delete(Widget* container, int how) { return WidgetContainer_Destruct(container), Gone(container, how); }
REPLACE(0x54BBC0, 4, WidgetContainer_Delete, ecx, s0)

Widget* Widget_Construct(Widget* widget) {
    WidgetContainer_Construct(widget);
    SetTable(widget, kWidgetTable);
    Row_Construct(widget->colours);
    widget->insetLeft = widget->insetTop = widget->insetRight = widget->insetBottom = 0;
    widget->manager = nullptr;
    widget->visible = widget->takesMouse = true;
    widget->disabled = widget->focused = widget->pressed = widget->mouseOver = widget->partlySeeThrough = false;
    widget->hand = widget->wantsFocus = false;
    widget->tabBefore = widget->tabNext = nullptr;
    return widget;
}
REPLACE(0x54FFA0, 0, Widget_Construct, ecx)

Edges* Insets_Construct(Edges* edges) { return *edges = {0, 0, 0, 0}, edges; }
REPLACE(0x555B60, 0, Insets_Construct, ecx)

Colour* Color_Construct4(Colour* colour, int red, int green, int blue, int alpha) { return *colour = {red, green, blue, alpha}, colour; }
REPLACE(0x555BA0, 16, Color_Construct4, ecx, s0, s1, s2, s3)

void Widget_Destruct(Widget* widget) {
    SetTable(widget, kWidgetTable);
    Row_Destruct(widget->colours);
    WidgetContainer_Destruct(widget);
}
REPLACE_VOID(0x5500C0, 0, Widget_Destruct, ecx)

WidgetManager* WidgetManager_Construct(WidgetManager* manager, App* app) {
    WidgetContainer_Construct(&manager->root);
    SetTable(manager, kWidgetManagerTable);
    Row_Construct(manager->overlays);
    manager->inactiveFlags = manager->behindModal = manager->usualModal = {0, 0};
    Chain_Construct(manager->modals);
    manager->canvas = manager->window = {0, 0, 0, 0};
    manager->app = app;
    manager->firstOverlay = kNoOverlay;
    manager->root.manager = manager;
    manager->mouseInside = false;
    manager->tabWidget = nullptr;
    manager->picture = nullptr;
    manager->unknown78 = false;  // what it says is not known
    manager->popup = manager->focus = manager->pressed = manager->under = manager->modal = nullptr;
    manager->usualModal.remove = kFlagMouse | kFlagKeys;
    manager->root.place.width = manager->root.place.height = 0;
    manager->windowActive = true;
    manager->root.updates = 0;
    manager->lastClicks = manager->buttonsOnPressed = manager->buttons = 0;
    manager->flags = kFlagUpdate | kFlagDraw | kFlagCut | kFlagMouse | kFlagKeys;
    for (int key = 0; key < kKeys; ++key) manager->keys[key] = false;
    return manager;
}
REPLACE(0x54E2C0, 4, WidgetManager_Construct, ecx, s0)

void WidgetManager_Destruct(WidgetManager* manager) {
    SetTable(manager, kWidgetManagerTable);
    Chain_Destruct(manager->modals);
    Row_Destruct(manager->overlays);
    WidgetContainer_Destruct(&manager->root);
}
REPLACE_VOID(0x54E500, 0, WidgetManager_Destruct, ecx)

WidgetManager* WidgetManager_Delete(WidgetManager* manager, int how) { return WidgetManager_Destruct(manager), Gone(manager, how); }
REPLACE(0x54E4D0, 4, WidgetManager_Delete, ecx, s0)

Slider* Slider_Delete(Slider* slider, int how) { return Widget_Destruct(slider), Gone(slider, how); }
REPLACE(0x5514B0, 4, Slider_Delete, ecx, s0)

void ButtonWidget_Destruct(ButtonWidget* button) {
    SetTable(button, kButtonTable);
    DeleteObject(button->font);
    String_Free(&button->label);
    Widget_Destruct(button);
}
REPLACE_VOID(0x559C20, 0, ButtonWidget_Destruct, ecx)

DialogButton* DialogButton_DeleteBase(DialogButton* button, int how) { return ButtonWidget_Destruct(button), Gone(button, how); }
REPLACE(0x55CBF0, 4, DialogButton_DeleteBase, ecx, s0)

ButtonWidget* ButtonWidget_Delete(ButtonWidget* button, int how) { return ButtonWidget_Destruct(button), Gone(button, how); }
REPLACE(0x559BF0, 4, ButtonWidget_Delete, ecx, s0)

void ScrollbuttonWidget_Destruct(Scrollbutton* button) {
    SetTable(button, kScrollbuttonTable);
    ButtonWidget_Destruct(button);
}
REPLACE_VOID(0x551EE0, 0, ScrollbuttonWidget_Destruct, ecx)

Scrollbutton* ScrollbuttonWidget_Delete(Scrollbutton* button, int how) { return ScrollbuttonWidget_Destruct(button), Gone(button, how); }
REPLACE(0x551EB0, 4, ScrollbuttonWidget_Delete, ecx, s0)

Scrollbar* ScrollbarWidget_Construct(Scrollbar* bar, int id, void* listener) {
    constexpr int kFirst = 0, kSecond = 1, kUsualArrow = 0;
    Widget_Construct(bar);
    SetTable(bar, kScrollbarTable);
    SetTable(&bar->buttonListener, kScrollbarButtonsTable);
    bar->id = id;
    bar->listener = listener;
    Widget_SetDisabled(bar, true);
    const auto button = [=](int which) { return ScrollbuttonWidget_Construct(static_cast<Scrollbutton*>(Library_New(sizeof(Scrollbutton))), which, &bar->buttonListener, kUsualArrow); };
    bar->first = button(kFirst);
    CallVirtual(bar->first, &WidgetTable::SetDisabled, true);
    bar->second = button(kSecond);
    CallVirtual(bar->second, &WidgetTable::SetDisabled, true);
    bar->hides = bar->pulled = bar->lying = false;
    bar->value = bar->most = bar->page = 0;
    bar->paging = bar->pagingUpdates = bar->buttonUpdates = 0;
    bar->thumb = bar->track = bar->trackHeld = nullptr;
    bar->buttonLength = 0;
    WidgetContainer_AddWidget(bar, bar->first);
    WidgetContainer_AddWidget(bar, bar->second);
    Widget_SetColorsRGB(bar, kOfBar, kBarColours);
    return bar;
}
REPLACE(0x5523D0, 8, ScrollbarWidget_Construct, ecx, s0, s1)

void ScrollbarWidget_Destruct(Scrollbar* bar) {
    SetTable(bar, kScrollbarTable);
    SetTable(&bar->buttonListener, kScrollbarButtonsTable);
    for (ButtonWidget** button : {&bar->first, &bar->second}) {
        if (!*button) continue;
        WidgetContainer_RemoveWidget(bar, *button);
        DeleteObject(*button);
    }
    Widget_Destruct(bar);
}
REPLACE_VOID(0x552670, 0, ScrollbarWidget_Destruct, ecx)

Scrollbar* ScrollbarWidget_Delete(Scrollbar* bar, int how) { return ScrollbarWidget_Destruct(bar), Gone(bar, how); }
REPLACE(0x552640, 4, ScrollbarWidget_Delete, ecx, s0)

List* ListWidget_Construct(List* list, int id, void* maybeFont, void* listener) {
    Widget_Construct(list);
    SetTable(list, kListTable);
    SetTable(&list->scrollListener, kListScrollTable);
    Row_Construct(list->lines);
    Row_Construct(list->lineColours);
    list->align = 0;
    list->hovered = list->selected = -1;
    list->lineHeight = maybeFont ? FontSays(maybeFont, &FontTable::GetHeight) : -1;
    Widget_SetColorsRGB(list, kOfList, kListColours);
    list->id = id;
    list->font = maybeFont;
    list->listener = listener;
    list->before = list->next = nullptr;
    list->bar = nullptr;
    list->top = list->linesSeen = 0;
    list->sortsBackwards = list->fillsHovered = false;
    list->framed = list->handOnLines = true;
    list->keyLength = 0;
    return list;
}
REPLACE(0x553D20, 12, ListWidget_Construct, ecx, s0, s1, s2)

void ListWidget_Destruct(List* list) {
    SetTable(list, kListTable);
    SetTable(&list->scrollListener, kListScrollTable);
    Row_Destruct(list->lineColours);
    ListLines_Destruct(&list->lines);
    Widget_Destruct(list);
}
REPLACE_VOID(0x553F40, 0, ListWidget_Destruct, ecx)

List* ListWidget_Delete(List* list, int how) { return ListWidget_Destruct(list), Gone(list, how); }
REPLACE(0x553F10, 4, ListWidget_Delete, ecx, s0)

Edit* EditWidget_Construct(Edit* edit, int id, void* listener) {
    constexpr int kUsualBlinkTime = 40;
    auto* whole = static_cast<EditWhole*>(edit);
    Widget_Construct(edit);
    SetTable(edit, kEditTable);
    MakeEmpty(edit->text);
    MakeEmpty(edit->dots);
    Chain_Construct(WidthFonts(edit));
    MakeEmpty(whole->textBefore);
    edit->id = id;
    edit->listener = listener;
    edit->font = nullptr;
    edit->caretSeen = edit->unused = edit->twiceClicked = false;
    edit->caret = edit->firstSeen = edit->blink = 0;
    edit->otherEnd = edit->mostLetters = edit->widest = -1;
    whole->caretBefore = whole->otherEndBefore = whole->lastEdit = 0;
    edit->dot = 0;
    edit->blinkTime = kUsualBlinkTime;
    Widget_SetColorsRGB(edit, kOfEdit, kEditColours);
    return edit;
}
REPLACE(0x555EB0, 8, EditWidget_Construct, ecx, s0, s1)

void EditWidget_Destruct(Edit* edit) {
    auto* whole = static_cast<EditWhole*>(edit);
    SetTable(edit, kEditTable);
    DeleteObject(edit->font);
    EditWidget_ClearWidthCheckFonts(edit);
    String_Free(&whole->textBefore);
    Chain_Destruct(WidthFonts(edit));
    String_Free(&edit->dots);
    String_Free(&edit->text);
    Widget_Destruct(edit);
}
REPLACE_VOID(0x556070, 0, EditWidget_Destruct, ecx)

Edit* EditWidget_Delete(Edit* edit, int how) { return EditWidget_Destruct(edit), Gone(edit, how); }
REPLACE(0x556040, 4, EditWidget_Delete, ecx, s0)
}  // namespace pvzre
