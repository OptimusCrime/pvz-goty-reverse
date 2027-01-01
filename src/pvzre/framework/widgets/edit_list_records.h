#pragma once
// The field for typing and the list of lines: how they lie in memory.
#include "framework/widgets/widget_records.h"

namespace pvzre {
struct Scrollbar;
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
}  // namespace pvzre
