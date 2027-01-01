// Buttons, links and check boxes (re/framework_input.md).
#include "framework/library.h"
#include "framework/widgets/widget_shared.h"
#include "game/object_calls.h"
#include "framework/graphics/font_shared.h"

namespace pvzre {
void Widget_MouseMove(void*, int, int) {}
REPLACE_VOID(0x550B90, 8, Widget_MouseMove, ecx, s0, s1)

namespace {
namespace tells { constexpr int Press = 0, Release = 8, Held = 0xC, Entered = 0x10, Left = 0x14, Moved = 0x18; }  // the listener's table
template <class... Arguments> void TellListener(ButtonWidget* button, int what, Arguments... arguments) { CallVirtual<void>(button->listener, what, button->id, arguments...); }
bool Differ(const Colour& a, const Colour& b) { return a.red != b.red || a.green != b.green || a.blue != b.blue || a.alpha != b.alpha; }
bool LooksOtherUnderMouse(ButtonWidget* button) { return ButtonWidget_HaveButtonImage(button, button->pictureOver, &button->partOver) || Differ(button->colours.first[1], button->colours.first[0]); }
bool IsDown(const Widget& w) { return w.pressed && w.mouseOver && !w.disabled; }
void DrawPicture(ButtonWidget* button, Graphics* paper, Picture* picture, const Rect& part, int by) { CallVirtual<void>(button, slot::DrawButtonPicture, paper, picture, &part, by, by); }
Colour Seen(double part) { return {255, 255, 255, static_cast<int>(part * 255)}; }
}  // namespace

void ReplaceFont(void*& own, void* font) {
    if (own) CallVirtual<void>(own, font_slot::Delete, 1);
    own = CallVirtual<void*>(font, font_slot::Copy);
}
// A font of the system, for what was given none.
void* FallbackFont(App* app, int size, bool bold) {
    void* room = Library_New(sizeof(graphics::SysFont));
    if (!room) return nullptr;
    Text name;
    String_FromC(&name, g_fallbackFont);
    void* font = SystemFont_Construct(room, app, &name, size, bold, 0, 0, 0);
    String_Free(&name);
    return font;
}

void ButtonWidget_SetFont(ButtonWidget* button, void* font) { ReplaceFont(button->font, font); }
REPLACE_VOID(0x559CC0, 4, ButtonWidget_SetFont, ecx, s0)

bool ButtonWidget_IsButtonDown(ButtonWidget* button) { return IsDown(*button); }
REPLACE(0x559D20, 0, ButtonWidget_IsButtonDown, ecx)

bool ButtonWidget_HaveButtonImage(ButtonWidget*, Picture* picture, const Rect* part) { return picture || part->width; }
REPLACE(0x559D70, 8, ButtonWidget_HaveButtonImage, ecx, s0, s1)

// Either a picture of its own or a part of the normal one.
void ButtonWidget_DrawButtonImage(ButtonWidget* button, Graphics* paper, Picture* picture, const Rect* part, int x, int y) {
    if (part->width) Graphics_DrawImagePart(paper, button->picture ? button->picture : picture, x, y, part);
    else Graphics_DrawImage(paper, picture, x, y);
}
REPLACE_VOID(0x559DB0, 20, ButtonWidget_DrawButtonImage, ecx, s0, s1, s2, s3, s4)

void ButtonWidget_SetDisabled(ButtonWidget* button, bool disabled) {
    Widget_SetDisabled(button, disabled);
    if (ButtonWidget_HaveButtonImage(button, button->pictureDisabled, &button->partDisabled)) Tell(button, slot::Mark);
}
REPLACE_VOID(0x55A730, 4, ButtonWidget_SetDisabled, ecx, s0)

void ButtonWidget_MouseEnter(ButtonWidget* button) {
    if (button->fadeIn == 0 && button->over > 0) button->over = 0;
    if (button->pressed || LooksOtherUnderMouse(button)) Tell(button, slot::Mark);
    TellListener(button, tells::Entered);
}
REPLACE_VOID(0x55A780, 0, ButtonWidget_MouseEnter, ecx)

void ButtonWidget_MouseLeave(ButtonWidget* button) {
    if (button->fadeOut == 0 && button->over > 0) button->over = 0;
    else if (button->fadeOut > 0 && button->over == 0) button->over = 1;
    if (button->pressed || LooksOtherUnderMouse(button)) Tell(button, slot::Mark);
    TellListener(button, tells::Left);
}
REPLACE_VOID(0x55A860, 0, ButtonWidget_MouseLeave, ecx)

void ButtonWidget_MouseMove(ButtonWidget* button, int x, int y) { TellListener(button, tells::Moved, x, y); }
REPLACE_VOID(0x55A970, 8, ButtonWidget_MouseMove, ecx, s0, s1)

void ButtonWidget_MouseDown(ButtonWidget* button, int, int, int, int clicks) {
    TellListener(button, tells::Press, clicks);
    Tell(button, slot::Mark);
}
REPLACE_VOID(0x55A9C0, 16, ButtonWidget_MouseDown, ecx, s0, s1, s2, s3)

// Only if the mouse is still on it.
void ButtonWidget_MouseUp(ButtonWidget* button, int, int, int, int) {
    if (button->mouseOver && button->manager->windowActive) TellListener(button, tells::Release);
    Tell(button, slot::Mark);
}
REPLACE_VOID(0x55AA20, 16, ButtonWidget_MouseUp, ecx, s0, s1, s2, s3)

void ButtonWidget_Update(ButtonWidget* button) {
    WidgetContainer_Update(button);
    if (button->pressed && button->mouseOver) TellListener(button, tells::Held);
    if (!button->pressed && !button->mouseOver && button->over > 0) {
        if (button->fadeOut > 0) {
            button->over -= button->fadeOut;
            if (button->over < 0) button->over = 0;
        } else button->over = 0;
        Tell(button, slot::Mark);
    } else if (button->mouseOver && button->fadeIn > 0 && button->over < 1) {
        button->over += button->fadeIn;
        if (button->over > 1) button->over = 1;
        Tell(button, slot::Mark);
    }
}
REPLACE_VOID(0x55AAA0, 0, ButtonWidget_Update, ecx)

// Without pictures: a grey box with edges. With them: disabled, down, over (fading in and out) or normal; what is missing is taken from the others.
void ButtonWidget_Draw(ButtonWidget* button, Graphics* paper) {
    if (button->hidden) return;
    if (!button->font && button->label.size) button->font = FallbackFont(button->manager->app, 10, false);
    const bool down = IsDown(*button) != button->turnedRound;
    const int width = button->place.width, height = button->place.height;
    int x = 0, y = 0;
    if (button->font) {
        if (button->align == 0) x = (width - TextWidth(button->font, &button->label)) / 2;
        else if (button->align == 1) x = width - TextWidth(button->font, &button->label);
        const int ascent = FontSays(button->font, font_slot::Ascent);
        y = (height + ascent - FontSays(button->font, font_slot::Ascent) / 6 - 1) / 2;
    }
    Graphics_SetFont(paper, button->font);
    const auto colour = [button](int index) { return &button->colours.first[index]; };
    if (!button->picture && !button->pictureDown) {
        if (!button->noFrame) {
            const Colour &topLeft = *colour(down ? 2 : 3), &bottomRight = *colour(down ? 3 : 2);
            Graphics_SetColor(paper, colour(5));
            Graphics_FillRect(paper, 0, 0, width, height);
            Graphics_SetColor(paper, &topLeft);
            Graphics_FillRect(paper, 0, 0, width - 1, 1);
            Graphics_FillRect(paper, 0, 0, 1, height - 1);
            Graphics_SetColor(paper, &bottomRight);
            Graphics_FillRect(paper, 0, height - 1, width, 1);
            Graphics_FillRect(paper, width - 1, 0, 1, height);
            Graphics_SetColor(paper, colour(4));
            if (down) {
                Graphics_FillRect(paper, 1, 1, width - 3, 1);
                Graphics_FillRect(paper, 1, 1, 1, height - 3);
            } else {
                Graphics_FillRect(paper, 1, height - 2, width - 2, 1);
                Graphics_FillRect(paper, width - 2, 1, 1, height - 2);
            }
        }
        Graphics_SetColor(paper, colour(button->mouseOver ? 1 : 0));
        return Graphics_DrawString(paper, &button->label, x + down, y + down);
    }
    const auto have = [button](Picture* picture, const Rect& part) { return ButtonWidget_HaveButtonImage(button, picture, &part); };
    if (down) {
        if (have(button->pictureDown, button->partDown)) DrawPicture(button, paper, button->pictureDown, button->partDown, 0);
        else if (have(button->pictureOver, button->partOver)) DrawPicture(button, paper, button->pictureOver, button->partOver, 1);
        else DrawPicture(button, paper, button->picture, button->part, 1);
        Graphics_SetColor(paper, colour(1));
        return Graphics_DrawString(paper, &button->label, x + 1, y + 1);
    }
    if (button->disabled && have(button->pictureDisabled, button->partDisabled)) DrawPicture(button, paper, button->pictureDisabled, button->partDisabled, 0);
    else if (button->over > 0 && have(button->pictureOver, button->partOver)) {
        if (have(button->picture, button->part) && button->over < 1) DrawPicture(button, paper, button->picture, button->part, 0);
        const Colour seen = Seen(button->over);
        Graphics_SetColorizeImages(paper, true);
        Graphics_SetColor(paper, &seen);
        DrawPicture(button, paper, button->pictureOver, button->partOver, 0);
        Graphics_SetColorizeImages(paper, false);
    } else if ((button->mouseOver || button->pressed) && have(button->pictureOver, button->partOver)) DrawPicture(button, paper, button->pictureOver, button->partOver, 0);
    else if (have(button->picture, button->part)) DrawPicture(button, paper, button->picture, button->part, 0);
    Graphics_SetColor(paper, colour(button->mouseOver ? 1 : 0));
    Graphics_DrawString(paper, &button->label, x, y);
}
REPLACE_VOID(0x559E20, 4, ButtonWidget_Draw, ecx, s0)

// From one picture whose edges keep their size.
void DialogButton_Draw(DialogButton* button, Graphics* paper) {
    if (button->hidden) return;
    if (!button->box) return ButtonWidget_Draw(button, paper);
    if (!button->font && button->label.size) button->font = FallbackFont(button->manager->app, 12, true);
    const bool down = CallVirtual<bool>(button, slot::IsButtonDown);
    const auto whole = [button] { return Rect{0, 0, button->place.width, button->place.height}; };
    const auto box = [&](const Rect& part) {
        const Rect place = whole();
        Paper_BoxPart(paper, &part, &place, button->box);
    };
    const auto push = [&](int way) { if (down) Graphics_Translate(paper, way * button->pushedX, way * button->pushedY); };
    if (!button->part.width) {
        push(1);
        const Rect place = whole();
        Paper_Box(paper, &place, button->box);
    } else {
        if (button->disabled && button->partDisabled.width > 0 && button->partDisabled.height > 0) box(button->partDisabled);
        else if (CallVirtual<bool>(button, slot::IsButtonDown)) box(button->partDown);
        else if (button->over > 0) {
            if (button->over < 1) box(button->part);
            const Colour colour = Seen(button->over);
            Graphics_SetColorizeImages(paper, true);
            Graphics_SetColor(paper, &colour);
            box(button->partOver);
            Graphics_SetColorizeImages(paper, false);
        } else box(button->mouseOver ? button->partOver : button->part);
        push(1);
    }
    if (button->font) {
        Graphics_SetFont(paper, button->font);
        Graphics_SetColor(paper, &button->colours.first[button->mouseOver ? 1 : 0]);
        const int x = (whole().width - TextWidth(button->font, &button->label)) / 2;
        const int ascent = FontSays(button->font, font_slot::Ascent), above = FontSays(button->font, font_slot::AboveLetters);
        const int y = (whole().height + ascent - above - FontSays(button->font, font_slot::Ascent) / 6 - 1) / 2;
        Graphics_DrawString(paper, &button->label, x + button->textX, y + button->textY);
    }
    push(-1);
}
REPLACE_VOID(0x55CC20, 4, DialogButton_Draw, ecx, s0)

void HyperlinkWidget_Draw(Hyperlink* link, Graphics* paper) {
    if (!link->font) link->font = FallbackFont(link->manager->app, 10, false);
    const int x = (link->place.width - TextWidth(link->font, &link->label)) / 2, y = (FontSays(link->font, font_slot::Ascent) + link->place.height) / 2 - 1;
    Graphics_SetColor(paper, link->mouseOver ? &link->colourOver : &link->colour);
    Graphics_SetFont(paper, link->font);
    Graphics_DrawString(paper, &link->label, x, y);
    for (int i = 0; i < link->lineHeight; ++i) Graphics_FillRect(paper, x, y + link->lineBelow + i, TextWidth(link->font, &link->label), 1);
}
REPLACE_VOID(0x555C70, 4, HyperlinkWidget_Draw, ecx, s0)

void HyperlinkWidget_MouseEnter(Hyperlink* link) {
    ButtonWidget_MouseEnter(link);
    Tell(link, slot::MarkFull);
}
REPLACE_VOID(0x555E70, 0, HyperlinkWidget_MouseEnter, ecx)

void HyperlinkWidget_MouseLeave(Hyperlink* link) {
    ButtonWidget_MouseLeave(link);
    Tell(link, slot::MarkFull);
}
REPLACE_VOID(0x555E90, 0, HyperlinkWidget_MouseLeave, ecx)

void Checkbox_SetChecked(Checkbox* box, bool checked, bool tell) {
    box->checked = checked;
    if (tell && box->listener) CallVirtual<void>(box->listener, kListenerFirst, box->id, static_cast<int>(checked));
    Tell(box, slot::Mark);
}
REPLACE_VOID(0x5597A0, 8, Checkbox_SetChecked, ecx, s0, s1)

bool Checkbox_IsChecked(Checkbox* box) { return box->checked; }
REPLACE(0x559810, 0, Checkbox_IsChecked, ecx)

void Checkbox_MouseDown(Checkbox* box, int, int, int, int) { Checkbox_SetChecked(box, !box->checked, true); }
REPLACE_VOID(0x559A00, 16, Checkbox_MouseDown, ecx, s0, s1, s2, s3)

// Two pictures, two parts of one, or none: then a cross in a box.
void Checkbox_Draw(Checkbox* box, Graphics* paper) {
    const bool checked = box->checked;
    if (!box->partChecked.width && box->picture && box->pictureChecked) return Graphics_DrawImage(paper, checked ? box->pictureChecked : box->picture, 0, 0);
    if (box->partChecked.width && box->picture) return Graphics_DrawImagePart(paper, box->picture, 0, 0, checked ? &box->partChecked : &box->partFree);
    if (box->picture || box->pictureChecked) return;
    const int width = box->place.width, height = box->place.height;
    Graphics_SetColor(paper, &box->frame);
    Graphics_FillRect(paper, 0, 0, width, height);
    Graphics_SetColor(paper, &box->ground);
    Graphics_FillRect(paper, 1, 1, width - 2, height - 2);
    if (!checked) return;
    Graphics_SetColor(paper, &box->tick);
    Graphics_DrawLine(paper, 1, 1, width - 2, height - 2);
    Graphics_DrawLine(paper, width - 1, 1, 1, height - 2);
}
REPLACE_VOID(0x559830, 4, Checkbox_Draw, ecx, s0)
}  // namespace pvzre
