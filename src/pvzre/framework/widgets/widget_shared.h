#pragma once
// The widgets of the framework: their fields, their table of functions, the lists they hang in (re/framework.md, re/framework_widgets.md).
#include <cstddef>

#include "framework/tables/widget_tables.h"
#include "framework/tables/font_tables.h"
#include "layout.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/drawing.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/widgets/dialog_record.h"
#include "framework/widgets/edit_list_records.h"
#include "framework/widgets/widget_records.h"
#include "game/records.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {  // written elsewhere
struct App; namespace graphics { struct SysFont; SysFont* SysFont_ConstructForApp(SysFont* font, App* program, const Text* name, int points, int letterSet, bool bold, bool slanted, bool underlined); }
struct Program; void SexyAppBase_SetCursor(Program* program, int cursor);
struct Program; bool SexyAppBase_Is3D(Program* program);
}  // namespace pvzre

namespace pvzre {
struct Widget; struct WidgetManager;


template <class Table> void Tell(Widget* w, Entry<void()> Table::*entry) { CallVirtual(w, entry); }
template <class Table> void Tell(WidgetManager* m, Entry<void()> Table::*entry) { CallVirtual(m, entry); }

inline int& g_widgetsDepth = GameVariable<int>(0x7E3E7C);  // raised for every widget with children when the colours of the system change
struct Picture;
enum class Pointer : int { Arrow = 0, Hand = 1, Pulling = 2, Text = 3 };
// The framework's drawing and the program's pointer, not rewritten yet.
#define THIS_AND(address, result, name, parameters, places) ORIGINAL(address, result, name, parameters, places REG(ecx, 0))
inline void Paper_Box(Graphics* paper, const Rect* place, Picture* picture) { return Same<void>(graphics::Graphics_DrawImageBox, paper, place, picture); }
inline void Paper_BoxPart(Graphics* paper, const Rect* part, const Rect* place, Picture* picture) { return Same<void>(graphics::Graphics_DrawImageBoxPart, paper, part, place, picture); }
inline constexpr GamePlace<const void> g_pictureKind{0x72D2B4}, g_cardPictureKind{0x72D2D4};
inline bool Program_DrawsByCard(App* app) { return Same<bool>(SexyAppBase_Is3D, app); }
Widget* Widget_Construct(Widget* widget);
inline void* SystemFont_Construct(void* room, App* app, const Text* name, int size, int bold, bool script, bool slanted, bool underlined) { return Same<void*>(graphics::SysFont_ConstructForApp, room, app, name, size, bold, script, slanted, underlined); }
inline constexpr GameTextAt g_fallbackFont{0x6EBC74};  // name of a font of the system
inline App*& g_program = GameVariable<App*>(0x731CDC);
inline void Program_SetPointer(App* app, Pointer kind) { return Same<void>(SexyAppBase_SetCursor, app, kind); }
struct PaperCopy : Graphics {  // drawing on it leaves the state of the first one alone
    int rest[3];
    explicit PaperCopy(const Graphics* from) { Graphics_ConstructCopy(this, from); }
    PaperCopy() { Graphics_Construct(this, nullptr); }
    explicit PaperCopy(void* picture) { Graphics_Construct(this, static_cast<Picture*>(picture)); }
    ~PaperCopy() { Graphics_Destruct(this); }
    PaperCopy(const PaperCopy&) = delete; PaperCopy& operator=(const PaperCopy&) = delete;
    bool& Flag(int at) { return reinterpret_cast<bool*>(this)[at]; }
};
inline constexpr int kDrawnByCard = 0x4C;

inline bool Inside(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height; }
Rect CommonPart(const Rect& a, const Rect& b);

// Lists
template <class T> void Chain_InsertBefore(Chain<T>& chain, ChainNode<T>* behind, const T& value) {
    auto* node = static_cast<ChainNode<T>*>(Library_New(sizeof(ChainNode<T>)));
    node->next = behind;
    node->before = behind->before;
    node->value = value;
    ++chain.count;
    behind->before = node;
    node->before->next = node;
}
template <class T> void Chain_Take(Chain<T>& chain, ChainNode<T>* node) {
    if (node == chain.end) return;
    node->before->next = node->next;
    node->next->before = node->before;
    Library_Delete(node);
    --chain.count;
}

// The kinds of widgets
struct Hyperlink : ButtonWidget { Colour colour, colourOver; int lineHeight, lineBelow; };
struct Slider : Widget {
    void* listener;
    double value;
    int id;
    Picture *track, *thumb;
    bool pulled;
    int gripX, gripY;
    bool lying;
};
static_assert(In32Bits(offsetof(Slider, value) == 0xA8 && offsetof(Slider, track) == 0xB4 && offsetof(Slider, lying) == 0xC8));
struct Checkbox : Widget {
    void* listener;
    int id;
    bool checked;
    Picture *picture, *pictureChecked;  // with only the first one, both looks are parts of it
    Rect partChecked, partFree;
    Colour frame, ground, tick;
};
static_assert(In32Bits(offsetof(Checkbox, partChecked) == 0xB4 && offsetof(Checkbox, tick) == 0xF4));
struct Scrollbar : Widget {
    void* buttonListener;                // the table for what its buttons tell it
    ButtonWidget *first, *second;        // up or left, down or right
    bool hides;                          // when there is nothing to scroll
    int id;
    double value, most, page;
    bool lying;
    int buttonLength;                    // 0: square
    bool pulled;
    int startOfPull, gripX, gripY;
    int paging, pagingUpdates, buttonUpdates;  // the mouse is held before (1) or behind (2) the thumb, or on a button
    int mouseX, mouseY;
    void* listener;
    Picture *thumb, *track, *trackHeld;
};
static_assert(In32Bits(offsetof(Scrollbar, value) == 0xB8 && offsetof(Scrollbar, lying) == 0xD0 && offsetof(Scrollbar, mouseX) == 0xF4 && offsetof(Scrollbar, trackHeld) == 0x108));
struct Scrollbutton : ButtonWidget { bool lying; int arrow; };  // arrow: 1 up, 2 down, 3 left, 4 right, 0 as its number says
static_assert(In32Bits(offsetof(Scrollbutton, arrow) == 0x13C));
inline int TextWidth(void* font, const Text* text) { return CallVirtual(font, &FontTable::StringWidth, text); }
inline int FontSays(void* font, Entry<int()> FontTable::*entry) { return CallVirtual(font, entry); }
void ReplaceFont(void*& own, void* font);
void* FallbackFont(App* app, int size, bool bold);
inline void SetPointer(Widget* widget, Pointer kind) { Program_SetPointer(widget->manager->app, kind); }
void WidgetContainer_MarkDirty(Widget* widget);
void WidgetContainer_MarkDirtyFull(Widget* widget);
void Widget_KeyDown(Widget* widget, int key);
void Widget_MouseDownCounted(Widget* widget, int x, int y, int clicks);
void Widget_SetColorsRGB(Widget* widget, const ColourRGB* colours, int count);
void WidgetContainer_RemoveAll(Widget* container, bool andDelete, bool andInside);
void WidgetContainer_AddedToManager(Widget* widget, WidgetManager* manager);
void WidgetContainer_RemovedFromManager(Widget* widget, WidgetManager* manager);
void Widget_SetDisabled(Widget* widget, bool disabled);
void Widget_SetColor(Widget* widget, int index, const Colour* colour);
void Widget_Resize(Widget* widget, int x, int y, int width, int height);
bool ButtonWidget_HaveButtonImage(ButtonWidget* button, Picture* picture, const Rect* part);
void ButtonWidget_Draw(ButtonWidget* button, Graphics* paper);

// Functions of these files that call each other
void WidgetContainer_InsertByLayer(Widget* container, const ChainPlace<Widget*>* at, Widget* widget);
void WidgetContainer_RemovedForGood(Widget* widget);
void WidgetContainer_Update(Widget* widget);
Widget* Widgets_FindAt(Widget* container, int x, int y, int flags, bool* found, int* insideX, int* insideY);
int WidgetManager_ModalFlags(WidgetManager* manager);
Widget* WidgetManager_FindAnyWidget(WidgetManager* manager, int x, int y, int* insideX, int* insideY);
Widget* WidgetManager_FindWidget(WidgetManager* manager, int x, int y, int* insideX, int* insideY);
void WidgetManager_DrawOverlays(WidgetManager* manager, int upTo);
void WidgetManager_SendMouseUps(WidgetManager* manager, Widget* widget, int buttons);
void WidgetManager_MouseEnter(WidgetManager* manager, Widget* widget);
void WidgetManager_MouseLeave(WidgetManager* manager, Widget* widget);
void WidgetManager_SetModal(WidgetManager* manager, Widget* widget, const FlagChange* flags);
void WidgetManager_PushModal(WidgetManager* manager, Widget* widget, const FlagChange* flags);
void WidgetManager_StartFlags(WidgetManager* manager, RoundFlags* flags);
void WidgetManager_RemovePopup(WidgetManager* manager);
void WidgetManager_SetMousePosition(WidgetManager* manager, int x, int y);
void WidgetManager_RefreshMouse(WidgetManager* manager);
bool WidgetManager_MouseDrag(WidgetManager* manager, int x, int y);
bool WidgetManager_KeyUp(WidgetManager* manager, int key);
inline void LoseMouse(WidgetManager* manager) {  // it is forgotten before it is told
    Widget* widget = manager->under;
    manager->under = nullptr;
    WidgetManager_MouseLeave(manager, widget);
}
}  // namespace pvzre
