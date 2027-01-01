// The game's buttons: of stone, or with pictures (re/dialogs.md).
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"
#include "game/object_calls.h"

namespace pvzre {
void ButtonWidget_Destruct(ButtonWidget* button);
namespace {
constexpr std::uint32_t kStoneTable = 0x6EE668, kDialogTable = 0x6EE7A8;
constexpr GamePlace<const ColourRGB> g_buttonColours{0x7291D0};
const Colour& g_plainWhite = GameVariable<const Colour>(0x7AACA8);
bool Has(const Picture* picture, const Rect& part) { return picture || part.width; }
void Show(StoneButton* button, Graphics* g, Picture* picture, const Rect& part, int by) { CallVirtual<void>(button, kStoneShow, g, picture, &part, by, by); }
// The upper edge of a line of letters in the middle of this height.
int LineIn(void* font, int height) {
    const int above = height - FontSays(font, font_slot::Ascent) / 6 - 1;
    return (FontSays(font, font_slot::Ascent) + above) / 2;
}
}  // namespace

// Its places are cleared, whatever is asked.
void Button_ZeroPair(int* pair) { pair[0] = pair[1] = 0; }
REPLACE_VOID(0x44CA40, 12, Button_ZeroPair, s0)

void Button_SetLabel(StoneButton* button, const Text* text) {
    FoundText found(text);
    SetText(button->label, &found);
}
REPLACE_VOID(0x44C9D0, 4, Button_SetLabel, ecx, s0)

void Button_SetText(void* button, const Text* text) {
    FoundText found(text);
    SetText(static_cast<ButtonWidget*>(button)->label, &found);
}
REPLACE_VOID(0x44CA60, 4, Button_SetText, s0, edx)

// A stone with a text in its middle; pressed it lies one lower.
void Button_DrawText(Graphics* g, int x, int y, int width, int height, bool pressed, bool over, const Text* text) {
    Picture *left = g_stoneLeft, *middle = g_stoneMiddle, *right = g_stoneRight;
    int textY = y;
    if (pressed) {
        left = g_stoneDownLeft;
        middle = g_stoneDownMiddle;
        right = g_stoneDownRight;
        ++x;
        ++textY;
    }
    const float exact = static_cast<float>(static_cast<double>(width - WidthOf(right) - WidthOf(left)) / WidthOf(middle));
    const int pieces = Truncated(exact > 0 ? exact + 0.5 : exact - 0.5);
    Graphics_DrawImage(g, left, x, y);
    int at = x + WidthOf(left);
    for (int i = 0; i < pieces; ++i, at += WidthOf(middle)) Graphics_DrawImage(g, middle, at, y);
    Graphics_DrawImage(g, right, at, y);

    Graphics_SetFont(g, over ? g_stoneFontOver : g_stoneFont);
    const int textX = (width - TextWidth(g_stoneFont, text)) / 2 + x + 1;
    textY += LineIn(g_stoneFont, height) - 4;
    Graphics_SetColor(g, &g_plainWhite);
    Graphics_DrawString(g, text, textX, textY);
}
REPLACE_VOID(0x44BF50, 0, Button_DrawText, edi, ecx, eax, s0, s1, s2, s3, s4)

StoneButton* Button_Construct(StoneButton* button, int id) {
    SetTable(button, kStoneTable);
    button->label.capacity = sizeof button->label.inside - 1;
    button->label.size = 0;
    button->label.inside[0] = 0;
    button->app = g_program;
    button->parent = nullptr;
    button->place = {0, 0, 0, 0};
    button->pointed = button->pressed = button->disabled = false;
    button->id = id;
    button->align = 0;
    button->font = nullptr;
    button->picture = button->pictureOver = button->pictureDown = button->pictureDisabled = nullptr;
    button->bright = button->chosen = nullptr;
    button->part = button->partOver = button->partDown = button->partDisabled = {0, 0, 0, 0};
    button->turnedRound = button->hidden = button->unknown106 = button->isChosen = button->held = false;
    button->over = button->fadeOut = button->fadeIn = 0;
    button->ofStone = false;
    button->textX = button->textY = button->pictureX = button->pictureY = 0;
    for (int i = 0; i < 6; ++i) button->colours[i] = {g_buttonColours[i].red, g_buttonColours[i].green, g_buttonColours[i].blue, 255};
    return button;
}
REPLACE(0x44C0E0, 4, Button_Construct, esi, s0)

void Button_Destruct(StoneButton* button) {
    SetTable(button, kStoneTable);
    Delete(button->font);
    Text& label = button->label;
    if (label.capacity >= sizeof label.inside) Library_Delete(label.elsewhere);
    label.capacity = sizeof label.inside - 1;
    label.size = 0;
    label.inside[0] = 0;
}
REPLACE_VOID(0x44C2A0, 0, Button_Destruct, ecx)

void Button_UpdateMouse(Button* record) {
    StoneButton* const button = reinterpret_cast<StoneButton*>(record);
    App* const app = button->app;
    const WidgetManager* manager = reinterpret_cast<WidgetManager*>(app->keys);
    int x = manager->mouseX, y = manager->mouseY;
    Widget* const parent = button->parent;
    if (parent) {
        x -= parent->place.x;
        y -= parent->place.y;
    }
    button->pointed = Inside(button->place, x, y);
    constexpr int kLeftButtons = 5;
    if (manager->buttonsOnPressed & kLeftButtons) {
        button->pressed = true;
        button->held = button->pointed;
        if (!button->pointed) button->isChosen = false;
    } else {
        if (button->held) {
            button->held = false;
            button->isChosen = true;
        }
        button->pressed = false;
    }
    const Widget* const focus = manager->focus;
    if ((!focus || focus != parent) && CallVirtual<int>(app, app_slot::Dialogs) > 0) button->pressed = button->pointed = button->held = button->isChosen = false;  // a dialog is before it

    if (!button->pointed) {
        if (button->pressed || !(button->over > 0)) return;
        if (button->fadeOut > 0) {
            button->over -= button->fadeOut;
            if (button->over < 0) button->over = 0;
        } else {
            button->over = 0;
        }
    } else if (button->fadeIn > 0 && button->over < 1) {
        button->over += button->fadeIn;
        if (button->over > 1) button->over = 1;
    }
}
REPLACE_VOID(0x44C830, 0, Button_UpdateMouse, esi)

void Button_Draw(Button* record, Graphics* g) {
    StoneButton* const button = reinterpret_cast<StoneButton*>(record);
    button->app = g_program;
    if (button->hidden) return;
    const bool pressed = (button->pressed && button->pointed && !button->disabled) != button->turnedRound, over = button->pointed && !button->disabled;
    if (button->ofStone) return Button_DrawText(g, button->place.x, button->place.y, button->place.width, button->place.height, pressed, over, &button->label);
    g->x = static_cast<float>(button->place.x + static_cast<double>(g->x));
    g->y = static_cast<float>(button->place.y + static_cast<double>(g->y));
    if (!button->font && button->label.size) button->font = FallbackFont(button->app, 10, false);
    int x = button->textX, y = button->textY;
    if (button->font) {
        if (button->align == 0) x += (button->place.width - TextWidth(button->font, &button->label)) / 2;
        else if (button->align == 1) x += button->place.width - TextWidth(button->font, &button->label);
        y += LineIn(button->font, button->place.height);
    }
    Graphics_SetFont(g, button->font);
    if (!pressed) {
        if (button->isChosen && button->chosen) {
            Show(button, g, button->chosen, button->partDown, 0);
        } else if (button->disabled && Has(button->pictureDisabled, button->partDisabled)) {
            Show(button, g, button->pictureDisabled, button->partDisabled, 0);
        } else if (button->over > 0 && Has(button->pictureOver, button->partOver)) {
            if (Has(button->picture, button->part) && button->over < 1) Show(button, g, button->picture, button->part, 0);
            Graphics_SetColorizeImages(g, 1);
            const Colour seen{255, 255, 255, Truncated(button->over * 255)};
            Graphics_SetColor(g, &seen);
            Show(button, g, button->pictureOver, button->partOver, 0);
            Graphics_SetColorizeImages(g, 0);
        } else if (over && Has(button->pictureOver, button->partOver)) {
            Show(button, g, button->pictureOver, button->partOver, 0);
        } else if (Has(button->picture, button->part)) {
            Show(button, g, button->picture, button->part, 0);
        }
        Graphics_SetColor(g, &button->colours[over ? 1 : 0]);
    } else {
        if (Has(button->pictureDown, button->partDown)) Show(button, g, button->pictureDown, button->partDown, 0);
        else if (Has(button->pictureOver, button->partOver)) Show(button, g, button->pictureOver, button->partOver, 1);
        else Show(button, g, button->picture, button->part, 1);
        Graphics_SetColor(g, &button->colours[1]);
        ++x;
        ++y;
    }
    Graphics_DrawString(g, &button->label, x, y);
    if (over && button->bright) {
        Graphics_SetDrawMode(g, 1);  // added
        Show(button, g, button->bright, button->part, 0);
        Graphics_SetDrawMode(g, 0);
    }
    g->x = static_cast<float>(static_cast<double>(g->x) - button->place.x);
    g->y = static_cast<float>(static_cast<double>(g->y) - button->place.y);
}
REPLACE_VOID(0x44C3B0, 0, Button_Draw, esi, ecx)

// Of a dialog: 33 high.
DialogButton* DialogButton_Construct(int id, void* listener, const Text* text) {
    static_assert(In32Bits(sizeof(DialogButton) == 0x150));
    DialogButton* const button = static_cast<DialogButton*>(Library_New(sizeof(DialogButton)));
    DialogButton_ConstructBase(button, nullptr, id, listener);
    SetTable(button, kDialogTable);
    Button_SetText(button, text);
    button->pushedX = button->pushedY = 1;
    button->seeThrough = button->partlySeeThrough = true;
    button->place.height = 33;
    return button;
}
REPLACE(0x44CB30, 0, DialogButton_Construct, s0, s1, s2)

StoneButton* Button_Delete(StoneButton* object, int how) { return EndAndFree(object, how, Button_Destruct); }
REPLACE(0x44C280, 4, Button_Delete, ecx, s0)

// Three of the stone button's virtual functions
void ButtonFont_SetFont(StoneButton* button, void* font) {
    Delete(button->font);
    button->font = CallVirtual<void*>(font, font_slot::Copy);
}
REPLACE_VOID(0x44C320, 4, ButtonFont_SetFont, ecx, s0)

void ButtonFont_DrawText(StoneButton* button, Graphics* g, Picture* picture, const Rect* part, int x, int y) {
    x += button->pictureX;
    y += button->pictureY;
    if (part->width != 0) Graphics_DrawImagePart(g, button->picture, x, y, part);
    else Graphics_DrawImage(g, picture, x, y);
}
REPLACE_VOID(0x44C350, 20, ButtonFont_DrawText, ecx, s0, s1, s2, s3, s4)

void ButtonFont_SetArea(StoneButton* button, int x, int y, int width, int height) { button->place = {x, y, width, height}; }
REPLACE_VOID(0x44C9B0, 16, ButtonFont_SetArea, ecx, s0, s1, s2, s3)

// The stone button that is a widget
void DialogButton_DrawText(DialogButton* button, Graphics* g) {
    if (button->hidden) return;
    const bool down = button->pressed && button->mouseOver && !button->disabled;
    Button_DrawText(g, 0, 0, button->place.width, button->place.height, button->turnedRound != down, button->mouseOver, &button->label);
}
REPLACE_VOID(0x44CAD0, 4, DialogButton_DrawText, ecx, s0)

DialogButton* DialogButton_Delete(DialogButton* button, int how) {
    ButtonWidget_Destruct(button);
    if (how & 1) Library_Delete(button);
    return button;
}
REPLACE(0x44CC80, 4, DialogButton_Delete, ecx, s0)
}  // namespace pvzre
