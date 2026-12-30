#pragma once
// The screen for faces itself (re/almanac.md).
#include "game/screens/face_shared.h"

namespace pvzre {
struct FacePart;
constexpr int kChoices = 9, kNothing = -1;       // skin, clothes ... backdrop
constexpr int kMakeFace = 0, kShowFaces = 4;     // steps
struct ItemPlace { int x, y; int rest[5]; };
static_assert(sizeof(ItemPlace) == 0x1C);
struct Zombatar : Widget {
    App* app;
    int unknownA4[2];
    StoneButton* tabs[kChoices];
    int unknownD0;
    StoneButton* finish;
    int unknownD8[5];
    ZombatarColours* colours;
    int page, pages, unknownF8, items, onPage;
    int before;
    ItemPlace places[127];
    int unknownEEC[4], unknownEFC[2];
    int inset, pointed, chosenItem;
    int choice;
    int face[2 * kChoices];  // colour, then part of every choice
    int step, unknownF60, shown, unknownF68;
    bool changed, changedNow, unknownF6E, nameHeld;
    Rect nameRoom;
};
static_assert(offsetof(Zombatar, tabs) == 0xAC && offsetof(Zombatar, finish) == 0xD4 && offsetof(Zombatar, colours) == 0xEC && offsetof(Zombatar, items) == 0xFC);
static_assert(offsetof(Zombatar, inset) == 0xF04 && offsetof(Zombatar, step) == 0xF5C && offsetof(Zombatar, nameRoom) == 0xF70 && sizeof(Zombatar) == 0xF80);
ORIGINAL(0x534690, void, Zombatar_SetStep, (Zombatar* screen, int step), REG(eax, 1) REG(esi, 0))
void Player_DeleteZombatar(Player* player, const int* which);
}  // namespace pvzre
