#pragma once
// The game's own dialogs and buttons: how they lie in memory (re/dialogs.md).
#include "framework/graphics/picture_record.h"
#include "framework/widgets/dialog_record.h"
#include "game/kinds.h"

namespace pvzre {
inline int WidthOf(const Picture* picture) { return reinterpret_cast<const graphics::Image*>(picture)->width; }
inline int HeightOf(const Picture* picture) { return reinterpret_cast<const graphics::Image*>(picture)->height; }
struct ToolTip; struct Animation; struct Zombie; struct Zombatar; struct Edit; struct List; struct Slider; struct Checkbox;
// Lies over a dialog and shows an animation above its upper edge.
struct DialogCover : Widget { App* app; Animation* animation; Dialog* owner; float x, y; };
struct BaseDialog : Dialog {
    App* app;
    int enabledAt;                   // the buttons work from this update on; -1: always
    DialogCover* cover;
    bool draws;
    ButtonWidget *left, *right, *last;
    bool tall, centred;              // a higher lower edge; the lines in the middle of their room
};
static_assert(In32Bits(offsetof(BaseDialog, cover) == 0x174 && offsetof(BaseDialog, left) == 0x17C && offsetof(BaseDialog, centred) == 0x189 && sizeof(BaseDialog) == 0x18C));
// A button drawn from stone, or from pictures. It is no widget: its screen draws it and asks it where the mouse is.
struct Button {
    void* table; int unused;
    App* app;
    Widget* parent;
    Rect place;
    bool pointed, pressed, disabled;
    Colour colours[6];
    int id;
    Text label;
    int align;                       // 0 middle, 1 right, else left
    void* font;
    Picture *picture, *pictureOver, *pictureDown, *pictureDisabled;
    Picture* bright;                 // added on top while the mouse is over it
    Picture* chosen;
    Rect part, partOver, partDown, partDisabled;
    bool turnedRound, hidden, unknown106, isChosen, held;
    double over, fadeOut, fadeIn;    // how much of the picture for the mouse over it shows, and its change each update
    bool ofStone;
    int textX, textY, pictureX, pictureY;
};
static_assert(In32Bits(offsetof(Button, colours) == 0x24 && offsetof(Button, label) == 0x88 && offsetof(Button, part) == 0xC4 && offsetof(Button, over) == 0x110 && offsetof(Button, textX) == 0x12C && sizeof(Button) == 0x140));
// A button with a picture and a text on it, which may have any four corners.
struct Spot { float x, y; };
struct PictureButton : DialogButton {
    void* fontOver;
    int textDownX, textDownY, pictureX, pictureY;
    bool hasCorners;
    Spot corners[4];
    int unknown188, unknown18C;
};
static_assert(In32Bits(offsetof(DialogButton, box) == 0x138 && offsetof(PictureButton, fontOver) == 0x150 && offsetof(PictureButton, corners) == 0x168));
// Dialogs that other parts of the game look into.
struct NameDialog : BaseDialog { void* editListener; App* hears; Edit* edit; };
static_assert(In32Bits(offsetof(NameDialog, edit) == 0x194));
struct UserDialog : BaseDialog {
    void *listListener, *editListener;
    List* names;
    DialogButton *rename, *remove;
    int count;                       // of players; the line behind them is the one for a new player
};
static_assert(In32Bits(offsetof(UserDialog, listListener) == 0x18C && offsetof(UserDialog, count) == 0x1A0));
struct OptionsDialog : Dialog {
    void *sliderListener, *boxListener;
    App* app;
    Slider *music, *sounds;
    Checkbox *wholeScreen, *byCard;
    ButtonWidget *almanac, *menu, *restart, *back;
    bool fromMenu;
    void* labelFont; int lower[4];       // so much the labels lie lower when there are fewer buttons
};
struct ZombatarDialog : BaseDialog {
    App* app;
    Zombie* zombie;
    int zombieX, zombieY;            // from the right edge of the screen; from the top
    Zombatar* screen;
};
static_assert(In32Bits(offsetof(ZombatarDialog, app) == 0x18C && offsetof(ZombatarDialog, screen) == 0x19C));
struct GameOverDialog : BaseDialog { ButtonWidget* menu; };
static_assert(In32Bits(offsetof(GameOverDialog, menu) == 0x18C));
struct ContinueDialog : BaseDialog { ButtonWidget *goOn, *startAnew; };
static_assert(In32Bits(sizeof(ContinueDialog) == 0x194));
struct CopySeedDialog : BaseDialog { ToolTip* toolTip; PlantKind pointed; };
static_assert(In32Bits(offsetof(CopySeedDialog, pointed) == 0x190));
struct AvatarTermsDialog : BaseDialog {
    void *boxListener, *sliderListener;
    App* app;
    Checkbox* agreed;
    Button *accept, *refuse;
    bool arrowShown, arrowBrighter;  // an arrow to the box, after accepting without it
    int arrowAlpha;
    Slider* slider;
    int textTop, textEnd, scrolled;
};
static_assert(In32Bits(offsetof(AvatarTermsDialog, boxListener) == 0x18C && offsetof(AvatarTermsDialog, arrowAlpha) == 0x1A8 && offsetof(AvatarTermsDialog, scrolled) == 0x1B8));
}  // namespace pvzre
