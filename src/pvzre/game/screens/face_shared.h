#pragma once
// The screen on which the player makes a zombie's face (re/almanac.md).
#include "layout.h"
#include "game/dialogs/dialog_shared.h"

namespace pvzre {
// The colours below the parts: a part has one of them.
struct ZombatarColours : Widget {
    App* app;
    int inRow, gap, count;
    int left, top, fromLeft, fromTop;  // of the first colour: on the screen, in this widget
    int plainAlpha, pointedAlpha, chosenAlpha;
    int first, pointed, chosen, kind;  // kind 0 skin, 1 hair, 2 bright ones, 3 and 4 have none, only a text
    bool changed, changedBefore;
};
static_assert(In32Bits(offsetof(ZombatarColours, inRow) == 0xA4 && offsetof(ZombatarColours, left) == 0xB0 && offsetof(ZombatarColours, first) == 0xCC && offsetof(ZombatarColours, changed) == 0xDC));
VARIABLE(Picture*, g_coloursPicture, 0x72F20C)
VARIABLE(Picture*, g_colourPicture, 0x72EBE8)
VARIABLE(Picture*, g_noColourPicture, 0x72F14C)
int Text_DrawWrapped(const Text* text, const Rect* frame, const Colour* colour, Graphics* g, void* font, int how, bool all);
void ZombatarColours_SetKind(ZombatarColours* colours, const int* chosen);
}  // namespace pvzre
