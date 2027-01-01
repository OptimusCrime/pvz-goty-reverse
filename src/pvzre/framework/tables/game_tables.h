#pragma once
// Objects of the game that add entries of their own. See virtual_call.h.
#include <cstdint>
#include "framework/tables/widget_tables.h"
#include "framework/tables/virtual_call.h"

namespace pvzre {
struct Graphics;
struct Picture;
struct Rect;
struct Text;

struct StoneButtonTable {
    Entry<void*(int how)> Delete;                                                                // 0x0
    Entry<void(Graphics* g, Picture* picture, const Rect* part, int x, int y)> DrawButtonImage;  // 0x4
    Entry<void(void* font)> SetFont;                                                             // 0x8
    Entry<void(int x, int y, int width, int height)> Resize;                                     // 0xc
    Entry<void(const Text* text)> SetLabel;                                                      // 0x10
    Entry<void()> ZeroPair;                                                                      // 0x14
};

struct GameDialogTable : DialogTable {
    Entry<void(int enabledAt)> SetButtonsEnabledAt;   // 0x130
    Entry<void(int button, int clicks)> ButtonSound;  // 0x134
};

struct SeedChooserTable : WidgetTable {
    Entry<void(int button)> ButtonPressed;   // 0x118
    Entry<void(int button)> ButtonReleased;  // 0x11c
};

struct ZombatarTable : WidgetTable {
    Entry<void(int button)> ButtonReleased;  // 0x118
};
}  // namespace pvzre
