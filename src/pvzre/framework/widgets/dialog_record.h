#pragma once
// A button and a dialog of the framework: how they lie in memory.
#include "framework/widgets/widget_records.h"

namespace pvzre {
struct Picture;
struct Edges { int left, top, right, bottom; };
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
}  // namespace pvzre
