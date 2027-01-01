// Buttons with a picture and a text on it, as in the menu, the shop and the garden (re/dialogs.md).
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"
#include "game/tables/our_dialog_tables.h"

namespace pvzre {
namespace {
constexpr int kText = 0, kTextOver = 1, kPicture = 5;  // the colours
const Colour& g_plainWhite = GameVariable<const Colour>(0x7AACA8);
bool ShowIfThere(PictureButton* button, Graphics* g, Picture* picture, const Rect& part, int x, int y) {
    if (!ButtonWidget_HaveButtonImage(button, picture, &part)) return false;
    CallVirtual(button, &ButtonTable::DrawButtonImage, g, picture, &part, x, y);
    return true;
}
void WriteLabel(PictureButton* button, Graphics* g, void* font, int colour, int x, int y) {
    Graphics_SetColorizeImages(g, 0);
    Graphics_SetFont(g, font);
    Graphics_SetColor(g, &button->colours.first[colour]);
    Graphics_DrawString(g, &button->label, x, y);
}
}  // namespace

PictureButton* PictureButton_Construct(PictureButton* button, int id, void* listener) {
    DialogButton_ConstructBase(button, nullptr, id, listener);
    SetTable(button, kPictureButtonTable);
    for (Spot& corner : button->corners) corner = {0, 0};
    button->fontOver = nullptr;
    button->textDownX = button->textDownY = button->pictureX = button->pictureY = 0;
    button->hasCorners = false;
    Widget_SetColor(button, kPicture, &g_plainWhite);
    return button;
}
REPLACE(0x44CBD0, 8, PictureButton_Construct, s0, ecx, s1)

PictureButton* PictureButton_Make(int id, void* listener, const Text* text, void* font, Picture* over, Picture* picture, Picture* down) {
    static_assert(In32Bits(sizeof(PictureButton) == 0x190));
    PictureButton* const button = PictureButton_Construct(static_cast<PictureButton*>(Library_New(sizeof(PictureButton))), id, listener);
    CallVirtual(button, &ButtonTable::SetFont, font ? font : g_pictureButtonFont);
    Button_SetText(button, text);
    button->place.width = WidthOf(picture);
    button->place.height = HeightOf(picture);
    button->seeThrough = button->partlySeeThrough = true;
    button->pushedX = button->pushedY = 1;
    button->picture = picture;
    button->pictureOver = over;
    button->pictureDown = down;
    return button;
}
REPLACE(0x44D130, 0, PictureButton_Make, s0, s1, s2, s3, s4, edi, ebx)

bool PictureButton_IsPointVisible(PictureButton* button, int x, int y) {
    if (!button->hasCorners) return Widget_IsPointVisible(button, x, y);
    const Spot point{static_cast<float>(x), static_cast<float>(y)};
    return Point_InFourCorners(&point, button->corners);
}
REPLACE(0x44D0E0, 8, PictureButton_IsPointVisible, ecx, s0, s1)

void PictureButton_Draw(PictureButton* button, Graphics* g) {
    if (button->hidden) return;
    const bool down = (button->pressed && button->mouseOver && !button->disabled) != button->turnedRound;
    int x = button->textX + button->pushedX, y = button->textY + button->pushedY;
    if (button->font) {
        if (button->align == 0) x += (button->place.width - TextWidth(button->font, &button->label)) / 2;
        else if (button->align == 1) x += button->place.width - TextWidth(button->font, &button->label);
        const int above = button->place.height - FontSays(button->font, &FontTable::GetAscent) / 6 - 1;
        y += (FontSays(button->font, &FontTable::GetAscent) + above) / 2;
    }
    Graphics_SetColorizeImages(g, 1);
    Graphics_SetColor(g, &button->colours.first[kPicture]);
    if (down) {
        const int by = button->pictureX + button->pushedX, below = button->pictureY + button->pushedY;
        ShowIfThere(button, g, button->pictureDown, button->partDown, by, below) || ShowIfThere(button, g, button->pictureOver, button->partOver, by, below) ||
            ShowIfThere(button, g, button->picture, button->part, by, below);
        return WriteLabel(button, g, button->fontOver ? button->fontOver : button->font, kTextOver, x + button->textDownX, y + button->textDownY);
    }
    const auto Shown = [&](Picture* picture, const Rect& part) { return ShowIfThere(button, g, picture, part, button->pictureX, button->pictureY); };
    if (!button->disabled || !Shown(button->pictureDisabled, button->partDisabled)) {
        if (button->over > 0 && ButtonWidget_HaveButtonImage(button, button->pictureOver, &button->partOver)) {
            if (button->over < 1) Shown(button->picture, button->part);
            g->look[kPaperAlpha] = Truncated(button->over * 255);
            CallVirtual(button, &ButtonTable::DrawButtonImage, g, button->pictureOver, &button->partOver, button->pictureX, button->pictureY);
        } else if (!((button->mouseOver || button->pressed) && Shown(button->pictureOver, button->partOver))) {
            Shown(button->picture, button->part);
        }
    }
    if (button->mouseOver) WriteLabel(button, g, button->fontOver ? button->fontOver : button->font, kTextOver, x, y);
    else WriteLabel(button, g, button->font, kText, x, y);
}
REPLACE_VOID(0x44CCA0, 4, PictureButton_Draw, ecx, s0)
}  // namespace pvzre
