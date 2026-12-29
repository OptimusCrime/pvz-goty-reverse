// New sliders, buttons and check boxes. What all widgets have in common is still made by the original (its lists have a head from its heap).
#include "game/widget_shared.h"

namespace pvzre {
namespace {
constexpr int kButtonColours = 6;
// Text, text under the mouse, dark edge, light edge, inner edge, ground.
constexpr ColourRGB kUsual[kButtonColours] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {255, 255, 255}, {132, 132, 132}, {212, 212, 212}};
constexpr ColourRGB kOfDialog[kButtonColours] = {{255, 255, 255}, {255, 255, 255}, {0, 0, 0}, {255, 255, 255}, {132, 132, 132}, {212, 212, 212}};
const Colour& g_widgetWhite = *reinterpret_cast<const Colour*>(0x7AACA8);
void SetTable(Widget* widget, std::uint32_t table) { widget->table = reinterpret_cast<void*>(table); }  // the original's functions of this kind
void MakeEmpty(Text& text) {
    text.capacity = sizeof text.inside - 1;
    text.size = 0;
    text.inside[0] = 0;
}
}  // namespace

Slider* Slider_Construct(Slider* slider, Picture* track, Picture* thumb, int id, void* listener) {
    Widget_MakeNew(slider);
    SetTable(slider, 0x6FC8A4);
    slider->listener = listener;
    slider->value = 0;
    slider->id = id;
    slider->track = track;
    slider->thumb = thumb;
    slider->pulled = false;
    slider->lying = true;
    slider->gripX = slider->gripY = 0;
    return slider;
}
REPLACE(0x551420, 16, Slider_Construct, ecx, s0, s1, s2, s3)

Checkbox* Checkbox_Construct(Checkbox* box, Picture* picture, Picture* checked, int id, void* listener) {
    Widget_MakeNew(box);
    SetTable(box, 0x6FCD8C);
    box->listener = listener;
    box->id = id;
    box->checked = false;
    box->picture = picture;
    box->pictureChecked = checked;
    box->partChecked = box->partFree = {0, 0, 0, 0};
    box->frame = g_widgetWhite;
    box->ground = {80, 80, 80, 255};
    box->tick = {255, 255, 0, 255};
    box->hand = true;
    return box;
}
REPLACE(0x5596C0, 16, Checkbox_Construct, ecx, s0, s1, s2, s3)

ButtonWidget* ButtonWidget_Construct(ButtonWidget* button, int id, void* listener) {
    Widget_MakeNew(button);
    SetTable(button, 0x6FC38C);
    MakeEmpty(button->label);
    button->part = button->partOver = button->partDown = button->partDisabled = {0, 0, 0, 0};
    button->id = id;
    button->font = nullptr;
    button->align = 0;
    button->picture = button->pictureOver = button->pictureDown = button->pictureDisabled = nullptr;
    button->turnedRound = button->hidden = button->noFrame = false;
    button->listener = listener;
    button->seeThrough = true;
    button->over = button->fadeOut = button->fadeIn = 0;
    Widget_SetColorsRGB(button, kUsual, kButtonColours);
    return button;
}
REPLACE(0x559A90, 8, ButtonWidget_Construct, ecx, s0, s1)

DialogButton* DialogButton_ConstructBase(DialogButton* button, Picture* box, int id, void* listener) {
    ButtonWidget_Construct(button, id, listener);
    SetTable(button, 0x6FC4B4);
    button->box = box;
    button->textX = button->textY = 0;
    button->pushedX = button->pushedY = 1;
    button->hand = true;
    Widget_SetColorsRGB(button, kOfDialog, kButtonColours);
    return button;
}
REPLACE(0x55CB30, 12, DialogButton_ConstructBase, ecx, s0, s1, s2)

Scrollbutton* ScrollbuttonWidget_Construct(Scrollbutton* button, int id, void* listener, int arrow) {
    ButtonWidget_Construct(button, id, listener);
    SetTable(button, 0x6FC77C);
    button->lying = false;
    button->arrow = arrow;
    return button;
}
REPLACE(0x551E70, 12, ScrollbuttonWidget_Construct, ecx, s0, s1, s2)

Hyperlink* HyperlinkWidget_Construct(Hyperlink* link, int id, void* listener) {
    ButtonWidget_Construct(link, id, listener);
    SetTable(link, 0x6FCB2C);
    link->colour = link->colourOver = {255, 255, 255, 255};
    link->hand = true;
    link->lineBelow = 3;
    link->lineHeight = 1;
    return link;
}
REPLACE(0x555BE0, 8, HyperlinkWidget_Construct, ecx, s0, s1)
}  // namespace pvzre
