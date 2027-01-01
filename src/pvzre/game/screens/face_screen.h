#pragma once
// The screen for faces itself (re/almanac.md).
#include "game_data.h"
#include "game/screens/face_part.h"
#include "game/screens/face_shared.h"

namespace pvzre {
constexpr int kChoices = 9, kNothing = -1;
enum FaceChoice : int { kSkin = 0, kClothes = 1, kTrinkets = 2, kExtras = 3, kBeard = 4, kHair = 5, kGlasses = 6, kHat = 7, kBackdrop = 8 };
enum FaceStep : int { kMakeFace = 0, kToQuestion = 1, kBackToFace = 2, kQuestion = 3, kShowFaces = 4 };
constexpr int kColourless = 4;       // a kind of colours: the part has only its own
constexpr int kPlainColour = 47;     // the last one, white
constexpr int kStraight = 1;         // course of the finish button on its way
// Where a piece lies on the pages, and its picture in the frame.
struct ItemPlace { const FacePart* part; int x, y, left, top, width, height; };
static_assert(sizeof(ItemPlace) == 0x1C);
struct Zombatar : Widget {
    App* app;
    StoneButton *pageBefore, *pageAfter;
    StoneButton* tabs[kChoices];
    StoneButton *back, *finish, *newFace;
    StoneButton *faceAfter, *faceBefore;
    StoneButton *menu, *look;        // look: at the faces made before
    ZombatarColours* colours;
    int page, pages, gap, items, onPage;
    ItemPlace places[128];
    int inset, pointed, chosenItem;
    int choice;
    int face[2 * kChoices];          // colour, then part of every choice
    int step, stepTime, shown, faceGap;
    bool changed, changedNow, savesPicture, nameHeld;
    Rect nameRoom;
};
static_assert(offsetof(Zombatar, tabs) == 0xAC && offsetof(Zombatar, finish) == 0xD4 && offsetof(Zombatar, colours) == 0xEC && offsetof(Zombatar, items) == 0xFC);
static_assert(offsetof(Zombatar, inset) == 0xF04 && offsetof(Zombatar, step) == 0xF5C && offsetof(Zombatar, nameRoom) == 0xF70 && sizeof(Zombatar) == 0xF80);
// What its buttons say; the tabs follow each other.
enum FaceButton : int {
    kPageAfter = 1000, kPageBefore = 1001, kBack = 1002, kFinish = 1003, kNewFace = 1004, kFaceAfter = 1005, kFaceBefore = 1006, kToMenu = 1007, kLook = 1008, kFirstTab = 1009, kLastTab = 1017
};
VARIABLE(Picture*, g_itemFrame, 0x72F044)
VARIABLE(Picture*, g_finishPicture, 0x72EEE0)
VARIABLE(Picture*, g_faceSize, 0x72F8C4)       // the backdrop of a face: as large as a whole picture of one
VARIABLE(Picture*, g_skinPicture, 0x72ED58)
VARIABLE(Picture*, g_skinOutline, 0x72F730)
inline Colour& FaceColour(int number) { return (&GameVariable<Colour>(0x7AA898))[number == kNothing ? kPlainColour : number]; }
THIS_AND(0x59F790, void, Paper_PictureStretched, (Graphics* paper, Picture* picture, int x, int y, int width, int height), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1))
struct Graphics; void Graphics_SetClipRect(Graphics* g, int x, int y, int width, int height);
inline void Paper_SetClip(Graphics* paper, int x, int y, int width, int height) { return Same<void>(static_cast<void (*)(Graphics*, int, int, int, int)>(pvzre::Graphics_SetClipRect), paper, x, y, width, height); }
struct Graphics; struct Rect; void Graphics_ClipRectOf(Graphics* g, const Rect* rect);
inline void Paper_SetClipRect(Graphics* paper, const Rect* place) { return Same<void>(static_cast<void (*)(Graphics*, const Rect*)>(pvzre::Graphics_ClipRectOf), paper, place); }
struct Graphics; void Graphics_ClearClipRect(Graphics* g);
inline void Paper_ClearClip(Graphics* paper) { return Same<void>(static_cast<void (*)(Graphics*)>(pvzre::Graphics_ClearClipRect), paper); }
FacePart* Zombatar_ChosenPart(const int* face, const int* choice);
void Zombatar_SyncColours(Zombatar* screen);
int Zombatar_ItemAt(Zombatar* screen, const int* x, const int* y);
void Zombatar_NewFace(Zombatar* screen);
void Zombatar_SetStep(Zombatar* screen, int step);
void Zombatar_DrawTabs(Zombatar* screen, Graphics* g);
void Zombatar_DrawParts(Graphics* g, const int* face, const int* x, const int* y);
void Zombatar_SavePicture(Zombatar* screen);
inline void Disable(StoneButton* button, bool disabled) { button->disabled = disabled; }
inline void Place(StoneButton* button, int x, int y, int width, int height) {
    constexpr int kResize = 0xC;
    CallVirtual<void>(button, kResize, x, y, width, height);
}
inline int FacesMade(const App* app) { return app->player ? app->player->madeFaces : 0; }
void Player_DeleteZombatar(Player* player, const int* which);
}  // namespace pvzre
