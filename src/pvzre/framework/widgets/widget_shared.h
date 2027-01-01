#pragma once
// The widgets of the framework: their fields, their table of functions, the lists they hang in (re/framework.md, re/framework_widgets.md).
#include <cstddef>

#include "layout.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/drawing.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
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

// A list of the original's: a ring through a node that stands for the end.
template <class T> struct ChainNode { ChainNode* next; ChainNode* before; T value; };
template <class T> struct Chain {
    void* owner; int unused[4]; ChainNode<T>* end; std::uint32_t count;
    ChainNode<T>* First() const { return end->next; }
};
template <class T> struct ChainPlace { void* owner; ChainNode<T>* node; };  // a place in a list; owner is the list's

// Growing lists of the original's.
template <class T> struct Row {
    void* owner; int unused[2]; T* first; T* behind; T* room;
    int Count() const { return static_cast<int>(behind - first); }
};

struct FlagChange { int add, remove; int On(int flags) const { return (flags | add) & ~remove; } };
enum WidgetFlag : int { kFlagUpdate = 1, kFlagMark = 2, kFlagDraw = 4, kFlagCut = 8, kFlagMouse = 0x10, kFlagKeys = 0x20 };
// What the widgets of a round may do: those behind the modal one and, from it on, all others.
struct RoundFlags {
    int inFront, behind; bool reachedModal;
    int Now() const { return reachedModal ? inFront : behind; }
};
struct KeptFlags { RoundFlags* flags; int inFront, behind; };  // what they were before a widget changed them

struct Widget {
    void* table;
    Chain<Widget*> children;         // from back to front, by layer
    WidgetManager* manager;
    Widget* parent;
    bool childrenChanged;            // while they are updated
    ChainPlace<Widget*> updating;    // the child whose turn it is
    int updateSeen, updates;         // the manager's count at the last update; own count
    bool marked;                     // has to be drawn
    Rect place;
    bool seeThrough, cutsToSize;
    FlagChange flagChange;
    int overlayOrder, layer;
    bool visible, takesMouse, disabled, focused, pressed, mouseOver, partlySeeThrough;
    Row<Colour> colours;
    int insetLeft, insetTop, insetRight, insetBottom;
    bool hand, wantsFocus;
    Widget* tabBefore; Widget* tabNext;
};
static_assert(In32Bits(offsetof(Widget, manager) == 0x20 && offsetof(Widget, updating) == 0x2C && offsetof(Widget, place) == 0x40 && offsetof(Widget, layer) == 0x60));
static_assert(In32Bits(offsetof(Widget, colours) == 0x6C && offsetof(Widget, insetLeft) == 0x84 && offsetof(Widget, tabBefore) == 0x98 && sizeof(Widget) == 0xA0));

struct ColourRGB { int red, green, blue; };
struct ModalEntry { Widget* widget; Widget* modalBefore; Widget* focusBefore; FlagChange flagsBefore; };
struct Overlay { Widget* widget; int order; };
constexpr int kKeys = 0xFF, kKeyTab = 9, kKeyShift = 0x10, kKeyControl = 0x11;
constexpr int kNoOverlay = 0x7FFFFFFF;

struct WidgetManager {
    union {
        Widget root;                          // 0x0: only the fields before 0x64 are the same
        struct {
            char unknown0[0x64];
            Widget* tabWidget;                // 0x64
            Graphics* drawingOn;              // 0x68
            App* app;                         // 0x6c
            void* picture;                    // 0x70
            char unknown74[0x8];
            Widget* popup;                    // 0x7c
            Row<Overlay> overlays;            // 0x80
            int firstOverlay;                 // 0x98
            bool windowActive;                // 0x9c
        };
    };
    Widget* focus;                            // 0xa0
    Widget* pressed;                          // 0xa4
    Widget* under;                            // 0xa8
    Widget* modal;                            // 0xac
    FlagChange inactiveFlags;                 // 0xb0
    FlagChange behindModal;                   // 0xb8
    FlagChange usualModal;                    // 0xc0
    Chain<ModalEntry> modals;                 // 0xc8
    Rect canvas;                              // 0xe4
    Rect window;                              // 0xf4
    bool mouseInside;                         // 0x104
    int mouseX;                               // 0x108
    int mouseY;                               // 0x10c
    int buttonsOnPressed;                     // 0x110
    int buttons;                              // 0x114
    int lastInput;                            // 0x118
    bool keys[kKeys];                         // 0x11c
    int lastClicks;                           // 0x21c
    int flags;                                // 0x220
};
static_assert(In32Bits(sizeof(WidgetManager) == 0x224));

// Places in the table of functions, in bytes.
namespace slot {
constexpr int Delete = 0, GetRect = 4, Intersects = 8, Add = 0xC, Remove = 0x10, Forget = 0x18, RemoveAll = 0x1C, SetFocus = 0x20, IsBelow = 0x24, MarkAll = 0x28, ScreenPlace = 0x3C, MarkChild = 0x40, Mark = 0x44,
    MarkFullChild = 0x48, MarkFull = 0x4C, Joined = 0x50, Left = 0x54, Update = 0x58, UpdateAll = 0x5C, UpdateF = 0x60, UpdateAllF = 0x64, Draw = 0x68, DrawAll = 0x6C, ColoursChangedAll = 0x70, ColoursChanged = 0x74, OrderChanged = 0x78,
    SetColour = 0x88, ShowHand = 0x98, Resize = 0xA0, WantsFocus = 0xA8, DrawOverlayOf = 0xAC, DrawOverlay = 0xB0, GotFocus = 0xB4, LostFocus = 0xB8, Letter = 0xBC, KeyDown = 0xC0, KeyUp = 0xC4, MouseIn = 0xC8, MouseOut = 0xCC, MouseMove = 0xD0,
    MouseDownButton = 0xD4, MouseDown = 0xD8, MouseUpButton = 0xDC, MouseUp = 0xE0, MouseUpPlain = 0xE4, MouseDrag = 0xE8, MouseWheel = 0xEC, IsPointVisible = 0xF0, Contains = 0x110, InsetRect = 0x114;
}
inline void Tell(Widget* w, int place) { CallVirtual<void>(w, place); }
inline void Tell(WidgetManager* m, int place) { CallVirtual<void>(m, place); }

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
struct ButtonWidget : Widget {
    int id;
    Text label;
    int align;                      // 0 middle, 1 right, else left
    void* font;
    Picture *picture, *pictureOver, *pictureDown, *pictureDisabled;
    Rect part, partOver, partDown, partDisabled;
    bool turnedRound, hidden, noFrame;
    void* listener;
    double over, fadeOut, fadeIn;   // how much of the picture for the mouse over it shows, and its change each update
};
static_assert(In32Bits(offsetof(ButtonWidget, picture) == 0xC8 && offsetof(ButtonWidget, turnedRound) == 0x118 && offsetof(ButtonWidget, over) == 0x120 && sizeof(ButtonWidget) == 0x138));
struct DialogButton : ButtonWidget { Picture* box; int pushedX, pushedY, textX, textY; };  // drawn from one picture stretched in the middle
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
struct Edges { int left, top, right, bottom; };
struct Dialog : Widget {
    void *buttonListener, *listener;  // the first is the table for what its buttons tell it
    Picture* box;
    ButtonWidget *yes, *no, *third;
    int unused;
    Text header, footer, lines;
    int kind;                        // which buttons it has
    void *headerFont, *linesFont;
    int linesAlign, lineSpacing, buttonHeight;
    Edges border, inside;
    int belowHeader;
    bool pulled;
    int gripX, gripY, id;
    bool modal;
    int result, betweenButtons, besideButtons;
};
static_assert(In32Bits(offsetof(Dialog, box) == 0xA8 && offsetof(Dialog, header) == 0xBC && offsetof(Dialog, kind) == 0x110 && offsetof(Dialog, border) == 0x128 && offsetof(Dialog, id) == 0x158 && offsetof(Dialog, besideButtons) == 0x168));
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
struct Edit : Widget {
    int id;
    Text text, dots;                     // dots: what is seen instead when the text is secret
    void* font;
    int widthFonts[7];                   // a list of fonts the text has to fit in
    void* listener;
    bool caretSeen, unused, twiceClicked;
    int caret, otherEnd;                 // of the marked part; -1: nothing is marked
    int blink, blinkTime, firstSeen, mostLetters, widest;
    char dot;
};
static_assert(In32Bits(offsetof(Edit, font) == 0xDC && offsetof(Edit, listener) == 0xFC && offsetof(Edit, caret) == 0x104 && offsetof(Edit, dot) == 0x120));
struct List : Widget {  // several beside each other are the columns of one table
    void* scrollListener;                // the table for what its bar tells it
    int id;
    void* font;
    Scrollbar* bar;
    int align;                           // 0 left, 1 middle, else right
    Row<Text> lines;
    Row<Colour> lineColours;
    double top, linesSeen;
    int hovered, selected;               // -1: none
    void* listener;
    List *before, *next;
    bool sortsBackwards, framed;
    int keyLength, lineHeight;           // -1: that of the font
    bool fillsHovered, handOnLines;
};
static_assert(In32Bits(offsetof(List, lines) == 0xB4 && offsetof(List, lineColours) == 0xCC && offsetof(List, top) == 0xE8 && offsetof(List, before) == 0x104 && offsetof(List, lineHeight) == 0x114));
namespace slot {
constexpr int EditIsPartOfWord = 0x128, EditKey = 0x118, EditMarkWord = 0x11C, EditLetterAt = 0x12C, EditShowCaret = 0x130;
constexpr int BarSetPage = 0x120, ListFind = 0x130, ListSetLineColour = 0x138;
constexpr int SetVisible = 0x7C, SetColours = 0x80, SetColoursRGB = 0x84, ColourOr = 0x90, SetDisabled = 0x94;
constexpr int BarSetValue = 0x124, BarDrawThumb = 0x150, BarDrawThumbAt = 0x154, BarTrack = 0x158, BarThumb = 0x15C, BarThumbPlace = 0x160, BarKeepInside = 0x164, BarSetThumbPlace = 0x168, BarCompare = 0x16C;
constexpr int PutInFront = 0x38, Move = 0xA4, SetFont = 0x11C, IsButtonDown = 0x120, DrawButtonPicture = 0x118, SetValue = 0x118, GetColour = 0x8C, WriteCentred = 0xF8, WriteWrapped = 0x100, WrappedHeight = 0x104;
}
namespace font_slot { constexpr int Delete = 0, Ascent = 4, AboveLetters = 8, Height = 0x10, LineHeight = 0x18, Width = 0x1C, Copy = 0x2C; }
inline int TextWidth(void* font, const Text* text) { return CallVirtual<int>(font, font_slot::Width, text); }
inline int FontSays(void* font, int place) { return CallVirtual<int>(font, place); }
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
