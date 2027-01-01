#pragma once
// Letters that wait to be drawn, one list for straight text (font_draw.cpp) and one for turned text (game/drawing/draw_letters.cpp).
#include "framework/basic_records.h"
#include "game_data.h"
#include "layout.h"

namespace pvzre {
struct LetterDrawing {
    void* picture; int x, y; Rect part; int mode; Colour colour; bool alphaCorrection; LetterDrawing* next;
};
static_assert(In32Bits(sizeof(LetterDrawing) == 0x38));
constexpr int kMostDrawings = 0x1000;
inline LetterDrawing (&g_drawings)[kMostDrawings] = GameVariable<LetterDrawing[kMostDrawings]>(0x7AACC8);
inline LetterDrawing (&g_turnedDrawings)[kMostDrawings] = GameVariable<LetterDrawing[kMostDrawings]>(0x732828);
}  // namespace pvzre
