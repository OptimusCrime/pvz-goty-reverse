// What the player agrees to before making faces (re/dialogs.md).
#include "layout.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"

namespace pvzre {  // written elsewhere
namespace definitions { struct ResourceManager; bool Pictures_LoadGroup(ResourceManager* manager, const Text* group); }
}  // namespace pvzre

namespace pvzre {
struct TermsBoxListener; struct TermsSliderListener;
struct MainMenu;
void Player_Save(Player* player);
void Button_Draw(Button* record, Graphics* g);
StoneButton* Button_Construct(StoneButton* button, int id);
Checkbox* Checkbox_Make(int id, void* listener, bool checked);
Slider* Slider_Construct(Slider* slider, Picture* track, Picture* thumb, int id, void* listener);
int Dialog_GetPreferredHeight(Dialog* dialog, int width);
int Text_DrawLines(Graphics* g, const Text* text, const Rect* frame, void* font, int how, bool draws, bool all, int red, int green, int blue, int alpha);
void GameSelector_SlideZombatar(MainMenu* menu);
void Graphics_SetClipRectOf(Graphics* g, const Rect* rect);
namespace {
struct AvatarTermsDialog : BaseDialog {
    void *boxListener, *sliderListener;
    App* app;
    Checkbox* agreed;
    StoneButton *accept, *refuse;
    bool arrowShown, arrowBrighter;  // an arrow to the box, after accepting without it
    int arrowAlpha;
    Slider* slider;
    int textTop, textEnd, scrolled;
};
static_assert(In32Bits(offsetof(AvatarTermsDialog, boxListener) == 0x18C && offsetof(AvatarTermsDialog, arrowAlpha) == 0x1A8 && offsetof(AvatarTermsDialog, scrolled) == 0x1B8));
constexpr int kNumber = 52, kAgreed = 500, kAccept = 501, kRefuse = 502, kSlider = 503;
constexpr std::uint32_t kTable = 0x6FAE88, kListenerTable = 0x6FAFC0, kBoxTable = 0x6FAFDC, kSliderTable = 0x6FAFE0;
constexpr Rect kFrame{50, 130, 435, 160};  // through which the terms are seen
VARIABLE(Picture*, g_accept, 0x72F398)
VARIABLE(Picture*, g_acceptLit, 0x72F584)
VARIABLE(Picture*, g_refuse, 0x72F080)
VARIABLE(Picture*, g_refuseLit, 0x72F774)
VARIABLE(Picture*, g_arrow, 0x72ECCC)
VARIABLE(Picture*, g_track, 0x72F6CC)
VARIABLE(Picture*, g_thumb, 0x72F6B8)
VARIABLE(void*, g_termsFont, 0x72EF74)
inline void Pictures_LoadGroup(void* resources, const Text* name) { return Same<void>(static_cast<bool (*)(definitions::ResourceManager*, const Text*)>(pvzre::definitions::Pictures_LoadGroup), resources, name); }
void Place(StoneButton* button, int x, const Picture* picture) {
    constexpr int kResize = 0xC;
    CallVirtual<void>(button, kResize, x, 344, Image_GetWidth(const_cast<Picture*>(picture)), Image_GetHeight(const_cast<Picture*>(picture)));
}
StoneButton* NewStone(AvatarTermsDialog* dialog, int id, Picture* picture, Picture* lit) {
    StoneButton* const button = Button_Construct(static_cast<StoneButton*>(Library_New(sizeof(StoneButton))), id);
    button->picture = picture;
    button->pictureOver = lit;
    button->pictureDown = nullptr;
    Place(button, 450, picture);
    button->parent = dialog;
    return button;
}
void SetTermsTables(AvatarTermsDialog* dialog) {
    SetTables(dialog, kTable, kListenerTable);
    SetTable(dialog, kBoxTable, offsetof(AvatarTermsDialog, boxListener));
    SetTable(dialog, kSliderTable, offsetof(AvatarTermsDialog, sliderListener));
}
AvatarTermsDialog* From(void* part, std::size_t place) { return reinterpret_cast<AvatarTermsDialog*>(static_cast<char*>(part) - place); }
AvatarTermsDialog* From(DialogListener* part) { return From(part, offsetof(Dialog, buttonListener)); }
void Close(App* app) {
    constexpr int kFind = 0x124, kKill = 0x134;
    if (CallVirtual<Dialog*>(app, kFind, kNumber)) CallVirtual<bool>(app, kKill, kNumber);
}
bool Hit(StoneButton* button) { return FieldAt<bool>(button, 0x20) && !FieldAt<bool>(button, 0x22) && !button->hidden; }
}  // namespace

void* AvatarTermsDialog_Construct(void* place, App* app) {
    AvatarTermsDialog* const dialog = static_cast<AvatarTermsDialog*>(place);
    {
        OwnText foot(g_textNothing), words(g_textNothing), heading(GameText(0x6FAE5C));
        BaseDialog_Construct(dialog, app, kNumber, true, &heading, &words, &foot, 0);
    }
    SetTermsTables(dialog);
    dialog->app = app;
    {
        OwnText group(GameText(0x6EE8CC));
        Pictures_LoadGroup(g_program->resources, &group);
    }
    dialog->agreed = Checkbox_Make(kAgreed, &dialog->boxListener, app->windowed);
    Put(dialog->agreed, 400, 340, 45, 45);
    CallVirtual<void>(dialog->agreed, slot::SetValue, false, false);
    dialog->accept = NewStone(dialog, kAccept, g_accept, g_acceptLit);
    dialog->refuse = NewStone(dialog, kRefuse, g_refuse, g_refuseLit);
    dialog->slider = Slider_Construct(static_cast<Slider*>(Library_New(sizeof(Slider))), g_track, g_thumb, kSlider, &dialog->sliderListener);
    CallVirtual<void>(dialog->slider, slot::SetValue, 0.0);
    dialog->slider->lying = false;
    Put(dialog->slider, 500, 140, Image_GetWidth(g_thumb), Image_GetHeight(g_track));
    dialog->textTop = dialog->scrolled = kFrame.y;
    dialog->arrowShown = false;
    dialog->arrowAlpha = 0;
    dialog->arrowBrighter = true;
    return dialog;
}
REPLACE(0x536040, 8, AvatarTermsDialog_Construct, s0, s1)

void AvatarTermsDialog_Resize(AvatarTermsDialog* dialog, int x, int y, int width, int height) { BaseDialog_Resize(dialog, x, y, width, height); }
REPLACE_VOID(0x5365A0, 16, AvatarTermsDialog_Resize, ecx, s0, s1, s2, s3)

int TextDialog_GetPreferredHeight(BaseDialog* dialog, int width) { return Dialog_GetPreferredHeight(dialog, width) + 40; }
REPLACE(0x5365B0, 4, TextDialog_GetPreferredHeight, ecx, s0)

void AvatarTermsDialog_Draw(AvatarTermsDialog* dialog, Graphics* g) {
    BaseDialog_Draw(dialog, g);
    Place(dialog->refuse, 40, g_refuse);
    Button_Draw(reinterpret_cast<Button*>(dialog->accept), g);
    Button_Draw(reinterpret_cast<Button*>(dialog->refuse), g);
    if (dialog->arrowShown) {
        const Colour fading{255, 255, 255, dialog->arrowAlpha};
        Graphics_SetColor(g, &fading);
        Graphics_SetColorizeImages(g, true);
        Graphics_DrawImage(g, g_arrow, 420, 290);
        Graphics_SetColorizeImages(g, false);
    }
    Graphics_SetClipRectOf(g, &kFrame);
    constexpr int kEndsAt = 260, kWhite = 255;
    const Rect room{kFrame.x, dialog->scrolled, kFrame.width, 1200};
    TranslatedText terms(GameText(0x6FAE74));
    dialog->textEnd = kEndsAt - Text_DrawLines(g, &terms, &room, g_termsFont, 0, true, false, kWhite, kWhite, kWhite, kWhite);
}
REPLACE_VOID(0x536640, 4, AvatarTermsDialog_Draw, ecx, s0)

// The value comes as the two halves of a double.
void AvatarTermsDialog_SliderMoved(TermsSliderListener* part, int slider, std::uint32_t lowWord, std::uint32_t highWord) {
    if (slider != kSlider) return;
    AvatarTermsDialog* const dialog = From(part, offsetof(AvatarTermsDialog, sliderListener));
    const std::uint64_t both = static_cast<std::uint64_t>(highWord) << 32 | lowWord;
    dialog->scrolled = Truncated(dialog->textTop - (dialog->textTop - dialog->textEnd) * *reinterpret_cast<const double*>(&both));
}
REPLACE_VOID(0x536A40, 12, AvatarTermsDialog_SliderMoved, ecx, s0, s1, s2)

void AvatarTermsDialog_Destruct(AvatarTermsDialog* dialog) {
    SetTermsTables(dialog);
    Delete(dialog->agreed);
    Delete(dialog->accept);
    Delete(dialog->refuse);
    Delete(dialog->slider);
    WidgetContainer_RemoveAll(dialog, true, false);
    BaseDialog_Destruct(dialog);
}
REPLACE_VOID(0x536480, 0, AvatarTermsDialog_Destruct, ecx)

AvatarTermsDialog* AvatarTermsDialog_Delete(AvatarTermsDialog* object, int how) { return EndAndFree(object, how, AvatarTermsDialog_Destruct); }
REPLACE(0x536460, 4, AvatarTermsDialog_Delete, ecx, s0)

void AvatarTermsDialog_Added(AvatarTermsDialog* dialog, WidgetManager* manager) {
    Dialog_AddedToManager(dialog, manager);
    Add(dialog, dialog->agreed);
    Add(dialog, dialog->slider);
}
REPLACE_VOID(0x5365C0, 4, AvatarTermsDialog_Added, ecx, s0)

void AvatarTermsDialog_Removed(AvatarTermsDialog* dialog, WidgetManager* manager) {
    Dialog_RemovedFromManager(dialog, manager);
    Remove(dialog, dialog->agreed);
    Remove(dialog, dialog->slider);
}
REPLACE_VOID(0x536600, 4, AvatarTermsDialog_Removed, ecx, s0)

void AvatarTermsDialog_Update(AvatarTermsDialog* dialog) {
    constexpr int kFull = 255, kStep = 3;
    Button_UpdateMouse(reinterpret_cast<Button*>(dialog->accept));
    Button_UpdateMouse(reinterpret_cast<Button*>(dialog->refuse));
    if (!dialog->arrowShown) return;
    if (dialog->arrowBrighter) {
        dialog->arrowAlpha += kStep;
        if (dialog->arrowAlpha < kFull) return;
        dialog->arrowAlpha = kFull;
        dialog->arrowBrighter = false;
    } else {
        dialog->arrowAlpha -= kStep;
        if (dialog->arrowAlpha > 0) return;
        dialog->arrowAlpha = 0;
        dialog->arrowBrighter = true;
    }
}
REPLACE_VOID(0x536860, 0, AvatarTermsDialog_Update, ecx)

void AvatarTermsDialog_ButtonPress(DialogListener* listenerPart, int) { PlaySample(FieldAt<App*>(From(listenerPart), 0x16C), g_soundButton); }
REPLACE_VOID(0x5368E0, 4, AvatarTermsDialog_ButtonPress, ecx, s0)

void AvatarTermsDialog_ButtonReleased(DialogListener* listenerPart, int button) {
    AvatarTermsDialog* const dialog = From(listenerPart);
    if (button == kRefuse) return Close(dialog->app);
    if (button != kAccept) return;
    constexpr int kIsChecked = 0x11C;
    if (CallVirtual<unsigned char>(dialog->agreed, kIsChecked) != 1) {
        dialog->arrowShown = true;
        return;
    }
    dialog->app->player->unused381 = true;
    Player_Save(dialog->app->player);
    Close(dialog->app);
    GameSelector_SlideZombatar(FieldAt<MainMenu*>(dialog->app, 0x870));
}
REPLACE_VOID(0x536900, 4, AvatarTermsDialog_ButtonReleased, ecx, s0)

void AvatarTermsDialog_MouseUp(AvatarTermsDialog* dialog, int, int, int) {
    constexpr int kButtonDepress = 8;
    const int button = Hit(dialog->accept) ? kAccept : Hit(dialog->refuse) ? kRefuse : 0;
    if (button) CallVirtual<void>(ListenerOf(dialog), kButtonDepress, button);
}
REPLACE_VOID(0x5369D0, 12, AvatarTermsDialog_MouseUp, ecx, s0, s1, s2)

void AvatarTermsDialog_BoxChecked(AvatarTermsDialog* dialog, int box, bool checked) {
    PlaySample(dialog->app, g_soundButton);
    if (box != kAgreed || !checked) return;
    dialog->arrowShown = false;
    dialog->arrowBrighter = true;
    dialog->arrowAlpha = 0;
    CallVirtual<void>(dialog->agreed, slot::SetValue, 1, 0);
}
REPLACE_VOID(0x536540, 8, AvatarTermsDialog_BoxChecked, ecx, s0, s1)

void AvatarTermsDialog_BoxCheckedThunk(TermsBoxListener* part, int box, bool checked) { AvatarTermsDialog_BoxChecked(From(part, offsetof(AvatarTermsDialog, boxListener)), box, checked); }
REPLACE_VOID(0x536A80, 8, AvatarTermsDialog_BoxCheckedThunk, ecx, s0, s1)
}  // namespace pvzre
