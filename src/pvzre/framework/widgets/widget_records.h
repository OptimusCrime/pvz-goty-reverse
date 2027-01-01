#pragma once
// A widget and the manager that hands them the mouse, the keys and the canvas: how both lie in memory (re/framework_widgets.md).
#include <cstddef>
#include <cstdint>

#include "layout.h"
#include "framework/basic_records.h"

namespace pvzre {
struct App; struct Widget; struct WidgetManager;

// A list of the original's: a ring through a node that stands for the end.
template <class T> struct ChainNode { ChainNode* next; ChainNode* before; T value; };
template <class T> struct Chain {
    void* owner; int unused[4]; ChainNode<T>* end; std::uint32_t count;
    ChainNode<T>* First() const { return end->next; }
};
template <class T> struct ChainPlace { void* owner; ChainNode<T>* node; };  // a place in a list; owner is the list's

struct FlagChange { int add, remove; int On(int flags) const { return (flags | add) & ~remove; } };
enum WidgetFlag : int { kFlagUpdate = 1, kFlagMark = 2, kFlagDraw = 4, kFlagCut = 8, kFlagMouse = 0x10, kFlagKeys = 0x20 };
// What the widgets of a round may do: those behind the modal one and, from it on, all others.
struct RoundFlags {
    int inFront, behind; bool reachedModal;
    int Now() const { return reachedModal ? inFront : behind; }
};
struct KeptFlags { RoundFlags* flags; int inFront, behind; };  // what they were before a widget changed them

// What a widget and the manager of all have in common.
struct WidgetContainer {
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
};
static_assert(In32Bits(sizeof(WidgetContainer) == 0x64));
struct Widget : WidgetContainer {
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
    WidgetContainer root;                     // 0x0
    Widget* tabWidget;                        // 0x64
    Graphics* drawingOn;                      // 0x68
    App* app;                                 // 0x6c
    void* picture;                            // 0x70
    char unknown74[0x4];
    bool unknown78;                           // 0x78
    Widget* popup;                            // 0x7c
    Row<Overlay> overlays;                    // 0x80
    int firstOverlay;                         // 0x98
    bool windowActive;                        // 0x9c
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
}  // namespace pvzre
