#pragma once
// The game's own dialogs and buttons (re/dialogs.md, re/zombatar.md).
#include "framework/widgets/widget_shared.h"
#include "game/app/app_originals.h"

namespace pvzre {
constexpr int kPaperAlpha = (0x3C - offsetof(Graphics, look)) / 4;  // of the colour now set
struct BaseDialog; struct DialogListener;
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
static_assert(offsetof(BaseDialog, cover) == 0x174 && offsetof(BaseDialog, left) == 0x17C && offsetof(BaseDialog, centred) == 0x189 && sizeof(BaseDialog) == 0x18C);
// A button drawn from stone, or from pictures. It is no widget: its screen draws it and asks it where the mouse is.
struct StoneButton {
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
    int textX, textY, unknown134, unknown138;
};
static_assert(offsetof(StoneButton, colours) == 0x24 && offsetof(StoneButton, label) == 0x88 && offsetof(StoneButton, part) == 0xC4 && offsetof(StoneButton, over) == 0x110 && offsetof(StoneButton, textX) == 0x12C && sizeof(StoneButton) == 0x140);
// A button with a picture and a text on it, which may have any four corners.
struct Spot { float x, y; };
struct PictureButton : DialogButton {
    void* fontOver;
    int textDownX, textDownY, pictureX, pictureY;
    bool hasCorners;
    Spot corners[4];
    int unknown188, unknown18C;
};
static_assert(offsetof(DialogButton, box) == 0x138 && offsetof(PictureButton, fontOver) == 0x150 && offsetof(PictureButton, corners) == 0x168);

constexpr int kYes = 1000, kNo = 1001;
namespace app_slot { constexpr int AskDialog = 0x120, Dialogs = 0x13C, SetMusicVolume = 0xF0, SetSoundVolume = 0xF4; }

#define VARIABLE(type, name, address) inline type& name = *reinterpret_cast<type*>(address);
// The frame of a dialog: three pictures across and three down, the middle ones repeated.
VARIABLE(Picture*, g_dialogTopLeft, 0x72EFB8)
VARIABLE(Picture*, g_dialogTop, 0x72F1C4)
VARIABLE(Picture*, g_dialogTopRight, 0x72EDB4)
VARIABLE(Picture*, g_dialogLeft, 0x72F4CC)
VARIABLE(Picture*, g_dialogMiddle, 0x72F3D8)
VARIABLE(Picture*, g_dialogRight, 0x72F708)
VARIABLE(Picture*, g_dialogBottomLeft, 0x72F3F8)
VARIABLE(Picture*, g_dialogBottom, 0x72F748)
VARIABLE(Picture*, g_dialogBottomRight, 0x72F2C0)
VARIABLE(Picture*, g_dialogTallLeft, 0x72EFBC)
VARIABLE(Picture*, g_dialogTall, 0x72ED4C)
VARIABLE(Picture*, g_dialogTallRight, 0x72F6DC)
VARIABLE(Picture*, g_dialogHead, 0x72EED4)
VARIABLE(Picture*, g_stoneLeft, 0x72ECA8)
VARIABLE(Picture*, g_stoneMiddle, 0x72F590)
VARIABLE(Picture*, g_stoneRight, 0x72EC4C)
VARIABLE(Picture*, g_stoneDownLeft, 0x72EE10)
VARIABLE(Picture*, g_stoneDownMiddle, 0x72F664)
VARIABLE(Picture*, g_stoneDownRight, 0x72F528)
VARIABLE(void*, g_stoneFont, 0x72F830)
VARIABLE(void*, g_stoneFontOver, 0x72EC38)
VARIABLE(void*, g_dialogHeaderFont, 0x72F760)
VARIABLE(void*, g_dialogLinesFont, 0x72ED08)
VARIABLE(void*, g_pictureButtonFont, 0x72F440)
VARIABLE(int, g_soundGrave, 0x72F258)
VARIABLE(int, g_soundButton, 0x72F0E8)

inline int WidthOf(const Picture* picture) { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(picture) + 0x24); }
inline int HeightOf(const Picture* picture) { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(picture) + 0x28); }
inline int Truncated(double value) { return value > -2147483649.0 && value < 2147483648.0 ? static_cast<int>(value) : -2147483647 - 1; }
inline void SetTable(void* object, std::uint32_t table, int part = 0) { FieldAt<std::uint32_t>(object, part) = table; }
inline void Delete(void* object) { if (object) CallVirtual<void*>(object, slot::Delete, 1); }
// The first of an object's virtual functions: ends it and, if asked, frees its memory.
template <class Kind> Kind* EndAndFree(Kind* object, int how, void (*end)(Kind*)) {
    constexpr int kFree = 1;
    end(object);
    if (how & kFree) Widget_FreeBlock(object);
    return object;
}
inline void Put(Widget* widget, int x, int y, int width, int height) { CallVirtual<void>(widget, slot::Resize, x, y, width, height); }
inline BaseDialog* DialogOf(DialogListener* part) { return reinterpret_cast<BaseDialog*>(reinterpret_cast<char*>(part) - offsetof(Dialog, buttonListener)); }
inline void SetText(Text& text, const Text* to) { String_AssignPart(&text, to, 0, -1); }
// The name in brackets is looked up in the table of texts.
struct TranslatedText : MadeText { explicit TranslatedText(const char* name) { Text_Translate(this, name); } };
struct FoundText : MadeText { explicit FoundText(const Text* text) { Text_Lookup(this, text); } };
// So many whole pieces that they reach over the length.
inline int WholePieces(int length, int piece) {
    if (length <= 0) return 0;
    if (piece > 0 && length % piece != 0) length += piece - length % piece;
    return length;
}

Dialog* Dialog_Construct(Dialog* dialog, Picture* box, Picture* maybeButtons, int id, bool modal, const Text* header, const Text* lines, const Text* footer, int kind);
void Dialog_Destruct(Dialog* dialog);
void Widget_Destruct(Widget* widget);
THIS_AND(0x59EAC0, void, Paper_SetMode, (Graphics* paper, int mode), STACK(1))
void Dialog_SetHeaderFont(Dialog* dialog, void* font);
void Dialog_SetLinesFont(Dialog* dialog, void* font);
void Dialog_SetColor(Dialog* dialog, int index, const Colour* colour);
void Dialog_AddedToManager(Dialog* dialog, WidgetManager* manager);
void Dialog_RemovedFromManager(Dialog* dialog, WidgetManager* manager);
void Dialog_Resize(Dialog* dialog, int x, int y, int width, int height);
void Dialog_ButtonDepress(DialogListener* listenerPart, int button);
void Dialog_MouseDrag(Dialog* dialog, int x, int y);
DialogButton* DialogButton_ConstructBase(DialogButton* button, Picture* box, int id, void* listener);
ORIGINAL(0x521BD0, bool, Point_InFourCorners, (const Spot* point, const Spot* corners), REG(esi, 0) REG(edx, 1))
void Dialog_Update(Dialog* dialog);
bool Reanim_HasTrack(Animation* animation, const char* track);
void Reanim_DrawAll(Animation* animation, Graphics* g);
void Reanim_RemoveFromPool(Pool<Animation>* pool, Animation* animation);

bool Widget_IsPointVisible(Widget*, int, int);
DialogButton* DialogButton_Construct(int id, void* listener, const Text* text);
DialogCover* DialogCover_Construct(DialogCover* cover);
void DialogCover_SetAnimation(DialogCover* cover, float x, float y);
void Dialog_LayOut(BaseDialog* dialog, int moreWidth, int moreHeight, bool wider);
void BaseDialog_Destruct(BaseDialog* dialog);
void BaseDialog_Added(BaseDialog* dialog, WidgetManager* manager);
void BaseDialog_Resize(BaseDialog* dialog, int x, int y, int width, int height);
void BaseDialog_Draw(BaseDialog* dialog, Graphics* g);
void BaseDialog_Update(BaseDialog* dialog);
void BaseDialog_SetButtonFont(BaseDialog* dialog, int enabledAt);
inline void Add(Widget* to, void* child) { CallVirtual<void>(to, slot::Add, child); }
inline void Remove(Widget* from, void* child) { CallVirtual<void>(from, slot::Remove, child); }
inline void* ListenerOf(Dialog* dialog) { return &dialog->buttonListener; }
inline const char* Name(std::uint32_t address) { return reinterpret_cast<const char*>(address); }  // of a text, in the original's own data
constexpr int kScreenWidth = 800, kScreenHeight = 600;
inline void SetTables(Dialog* dialog, std::uint32_t own, std::uint32_t listener) {
    SetTable(dialog, own);
    SetTable(dialog, listener, offsetof(Dialog, buttonListener));
}
inline DialogButton* NamedButton(Dialog* dialog, int id, const char* name) {
    OwnText text(name);
    return DialogButton_Construct(id, ListenerOf(dialog), &text);
}
// Asks in a dialog of its own, with one or two buttons.
inline BaseDialog* AskWith(App* app, int number, const Text& heading, const Text& words, const Text& foot, int buttons) {
    return static_cast<BaseDialog*>(CallVirtual<void*>(app, app_slot::AskDialog, number, 1, &heading, &words, &foot, buttons));
}
inline void Rename(ButtonWidget* button, const char* name) {
    TranslatedText text(name);
    SetText(button->label, &text);
}
void App_RemoveBoard(App* app);
void App_NewLevel(App* app);
bool App_IsPuzzle(App* app);
void Button_DrawText(Graphics* g, int x, int y, int width, int height, bool pressed, bool over, const Text* text);
}  // namespace pvzre
