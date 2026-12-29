#pragma once
// The widgets of the framework: their fields, their table of functions, the lists they hang in (re/framework.md, re/framework_widgets.md).
#include <cstddef>

#include "game/records.h"
#include "game/tables.h"
#include "replace.h"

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
static_assert(offsetof(Widget, manager) == 0x20 && offsetof(Widget, updating) == 0x2C && offsetof(Widget, place) == 0x40 && offsetof(Widget, layer) == 0x60);
static_assert(offsetof(Widget, colours) == 0x6C && offsetof(Widget, insetLeft) == 0x84 && offsetof(Widget, tabBefore) == 0x98 && sizeof(Widget) == 0xA0);

struct ColourRGB { int red, green, blue; };
struct ModalEntry { Widget* widget; Widget* modalBefore; Widget* focusBefore; FlagChange flagsBefore; };
struct Overlay { Widget* widget; int order; };
constexpr int kKeys = 0xFF, kKeyTab = 9, kKeyShift = 0x10, kKeyControl = 0x11;
constexpr int kNoOverlay = 0x7FFFFFFF;

struct WidgetManager { union { Widget root;  // only the fields before 0x64 are the same
    AT(0x64, Widget*, tabWidget);
    AT(0x68, Graphics*, drawingOn);
    AT(0x6C, App*, app);
    AT(0x70, void*, picture);
    AT(0x7C, Widget*, popup);
    AT(0x80, Row<Overlay>, overlays);
    AT(0x98, int, firstOverlay);
    AT(0x9C, bool, windowActive);
    AT(0xA0, Widget*, focus);
    AT(0xA4, Widget*, pressed);
    AT(0xA8, Widget*, under);
    AT(0xAC, Widget*, modal);
    AT(0xB0, FlagChange, inactiveFlags);
    AT(0xB8, FlagChange, behindModal);
    AT(0xC0, FlagChange, usualModal);
    AT(0xC8, Chain<ModalEntry>, modals);
    AT(0xE4, Rect, canvas);
    AT(0xF4, Rect, window);
    AT(0x104, bool, mouseInside);
    AT(0x108, int, mouseX);
    AT(0x10C, int, mouseY);
    AT(0x110, int, buttonsOnPressed);
    AT(0x114, int, buttons);
    AT(0x118, int, lastInput);
    AT_LIST(0x11C, bool, keys, [kKeys]);
    AT(0x21C, int, lastClicks);
    AT(0x220, int, flags);
}; };

// Places in the table of functions, in bytes.
namespace slot {
constexpr int Delete = 0, GetRect = 4, Intersects = 8, Add = 0xC, Remove = 0x10, Forget = 0x18, RemoveAll = 0x1C, SetFocus = 0x20, IsBelow = 0x24, MarkAll = 0x28, ScreenPlace = 0x3C, MarkChild = 0x40, Mark = 0x44,
    MarkFullChild = 0x48, MarkFull = 0x4C, Joined = 0x50, Left = 0x54, Update = 0x58, UpdateAll = 0x5C, UpdateF = 0x60, UpdateAllF = 0x64, Draw = 0x68, DrawAll = 0x6C, ColoursChangedAll = 0x70, ColoursChanged = 0x74, OrderChanged = 0x78,
    SetColour = 0x88, ShowHand = 0x98, Resize = 0xA0, WantsFocus = 0xA8, DrawOverlayOf = 0xAC, DrawOverlay = 0xB0, GotFocus = 0xB4, LostFocus = 0xB8, Letter = 0xBC, KeyDown = 0xC0, KeyUp = 0xC4, MouseIn = 0xC8, MouseOut = 0xCC, MouseMove = 0xD0,
    MouseDownButton = 0xD4, MouseDown = 0xD8, MouseUpButton = 0xDC, MouseUp = 0xE0, MouseUpPlain = 0xE4, MouseDrag = 0xE8, MouseWheel = 0xEC, IsPointVisible = 0xF0, Contains = 0x110, InsetRect = 0x114;
}
inline void Tell(Widget* w, int place) { CallVirtual<void>(w, place); }
inline void Tell(WidgetManager* m, int place) { CallVirtual<void>(m, place); }

inline int& g_widgetsDepth = *reinterpret_cast<int*>(0x7E3E7C);  // raised for every widget with children when the colours of the system change
struct Picture;
enum class Pointer : int { Arrow = 0, Hand = 1, Pulling = 2, Text = 3 };
// The framework's drawing and the program's pointer, not rewritten yet.
#define THIS_AND(address, result, name, parameters, places) ORIGINAL(address, result, name, parameters, places REG(ecx, 0))
ORIGINAL(0x69FD92, void*, Widget_NewBlock, (std::size_t size), STACK(0))
ORIGINAL(0x69FD0A, void, Widget_FreeBlock, (void* block), STACK(0))
THIS_AND(0x59E6C0, Graphics*, Paper_Copy, (Graphics* copy, const Graphics* from), STACK(1))
THIS_AND(0x59E8C0, void, Paper_Destruct, (Graphics* paper), )
THIS_AND(0x59E8F0, void, Paper_Push, (Graphics* paper), )
THIS_AND(0x59E970, void, Paper_Pop, (Graphics* paper), )
THIS_AND(0x59EB40, void, Paper_SetFastStretch, (Graphics* paper, int fast), STACK(1))
THIS_AND(0x59EB60, void, Paper_SetSmooth, (Graphics* paper, int smooth), STACK(1))
THIS_AND(0x59FBE0, void, Paper_Cut, (Graphics* paper, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x59FC90, void, Paper_Move, (Graphics* paper, int x, int y), STACK(2) STACK(1))
THIS_AND(0x59EA70, void, Paper_SetColour, (Graphics* paper, const Colour* colour), STACK(1))
THIS_AND(0x59EA50, void, Paper_SetFont, (Graphics* paper, void* font), STACK(1))
THIS_AND(0x59F130, void, Paper_Write, (Graphics* paper, const Text* text, int x, int y), STACK(3) STACK(2) STACK(1))
THIS_AND(0x5A0470, int, Paper_WriteString, (Graphics* paper, const Text* text, int x, int y, int width, int align, int draws, int from, int letters, int firstWidth), STACK(9) STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x5A08F0, int, Paper_WriteWrapped, (Graphics* paper, const Rect* place, const Text* text, int lineHeight, int align, int* widest, int rest, int* letters, int* lastWidth), STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x5A0E90, int, Paper_WrappedHeight, (Graphics* paper, int width, const Text* text, int lineHeight, int* widest), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x59E9B0, Graphics*, Paper_New, (Graphics* paper), )
THIS_AND(0x59F180, void, Paper_Picture, (Graphics* paper, Picture* picture, int x, int y), STACK(3) STACK(2) STACK(1))
THIS_AND(0x59F2C0, void, Paper_PicturePart, (Graphics* paper, Picture* picture, int x, int y, const Rect* part), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x5A12C0, int, Picture_Width, (Picture* picture), )
THIS_AND(0x5A12E0, int, Picture_Height, (Picture* picture), )
THIS_AND(0x59EB00, void, Paper_SetColoured, (Graphics* paper, int coloured), STACK(1))
THIS_AND(0x59EB80, void, Paper_Fill, (Graphics* paper, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x59EC40, void, Paper_Frame, (Graphics* paper, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x59EC10, void, Paper_FillRect, (Graphics* paper, const Rect* place), STACK(1))
THIS_AND(0x5A03A0, void, Paper_PictureCell, (Graphics* paper, Picture* picture, int x, int y, int cell), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x59F080, void, Paper_Line, (Graphics* paper, int x, int y, int toX, int toY), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x59FD00, void, Paper_Box, (Graphics* paper, const Rect* place, Picture* picture), STACK(2) STACK(1))
THIS_AND(0x59FD40, void, Paper_BoxPart, (Graphics* paper, const Rect* part, const Rect* place, Picture* picture), STACK(3) STACK(2) STACK(1))
THIS_AND(0x59E760, Graphics*, Paper_Construct, (Graphics* paper, Picture* picture), STACK(1))
ORIGINAL(0x6C0C00, void*, Library_AsKind, (void* object, int offset, const void* from, const void* to, int throws), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
inline const void *const g_pictureKind = reinterpret_cast<const void*>(0x72D2B4), *const g_cardPictureKind = reinterpret_cast<const void*>(0x72D2D4);
THIS_AND(0x5E0E00, bool, Program_DrawsByCard, (App* app), )
THIS_AND(0x54FFA0, Widget*, Widget_MakeNew, (Widget* room), )
THIS_AND(0x5BAF20, void*, SystemFont_Construct, (void* room, App* app, const Text* name, int size, int bold, int script, int slanted, int underlined), STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x405F00, void, Label_FromLetters, (Text* text, const char* from), STACK(1))
THIS_AND(0x401AE0, void, Label_Free, (Text* text), )
inline const char* const g_fallbackFont = reinterpret_cast<const char*>(0x6EBC74);  // name of a font of the system
inline App*& g_program = *reinterpret_cast<App**>(0x731CDC);
THIS_AND(0x5E0480, void, Program_SetPointer, (App* app, Pointer kind), STACK(1))
struct PaperCopy : Graphics {  // drawing on it leaves the state of the first one alone
    int rest[3];
    explicit PaperCopy(const Graphics* from) { Paper_Copy(this, from); }
    PaperCopy() { Paper_Construct(this, nullptr); }
    explicit PaperCopy(void* picture) { Paper_Construct(this, static_cast<Picture*>(picture)); }
    ~PaperCopy() { Paper_Destruct(this); }
    PaperCopy(const PaperCopy&) = delete; PaperCopy& operator=(const PaperCopy&) = delete;
    bool& Flag(int at) { return reinterpret_cast<bool*>(this)[at]; }
};
inline constexpr int kDrawnByCard = 0x4C;

inline bool Inside(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height; }
Rect CommonPart(const Rect& a, const Rect& b);

// Lists
template <class T> void Chain_InsertBefore(Chain<T>& chain, ChainNode<T>* behind, const T& value) {
    auto* node = static_cast<ChainNode<T>*>(Widget_NewBlock(sizeof(ChainNode<T>)));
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
    Widget_FreeBlock(node);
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
static_assert(offsetof(ButtonWidget, picture) == 0xC8 && offsetof(ButtonWidget, turnedRound) == 0x118 && offsetof(ButtonWidget, over) == 0x120 && sizeof(ButtonWidget) == 0x138);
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
static_assert(offsetof(Slider, value) == 0xA8 && offsetof(Slider, track) == 0xB4 && offsetof(Slider, lying) == 0xC8);
struct Checkbox : Widget {
    void* listener;
    int id;
    bool checked;
    Picture *picture, *pictureChecked;  // with only the first one, both looks are parts of it
    Rect partChecked, partFree;
    Colour frame, ground, tick;
};
static_assert(offsetof(Checkbox, partChecked) == 0xB4 && offsetof(Checkbox, tick) == 0xF4);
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
static_assert(offsetof(Dialog, box) == 0xA8 && offsetof(Dialog, header) == 0xBC && offsetof(Dialog, kind) == 0x110 && offsetof(Dialog, border) == 0x128 && offsetof(Dialog, id) == 0x158 && offsetof(Dialog, besideButtons) == 0x168);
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
static_assert(offsetof(Scrollbar, value) == 0xB8 && offsetof(Scrollbar, lying) == 0xD0 && offsetof(Scrollbar, mouseX) == 0xF4 && offsetof(Scrollbar, trackHeld) == 0x108);
struct Scrollbutton : ButtonWidget { bool lying; int arrow; };  // arrow: 1 up, 2 down, 3 left, 4 right, 0 as its number says
static_assert(offsetof(Scrollbutton, arrow) == 0x13C);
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
static_assert(offsetof(Edit, font) == 0xDC && offsetof(Edit, listener) == 0xFC && offsetof(Edit, caret) == 0x104 && offsetof(Edit, dot) == 0x120);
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
static_assert(offsetof(List, lines) == 0xB4 && offsetof(List, lineColours) == 0xCC && offsetof(List, top) == 0xE8 && offsetof(List, before) == 0x104 && offsetof(List, lineHeight) == 0x114);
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
