// What the player agrees to before making faces (re/dialogs.md).
#include "game/dialogs/dialog_shared.h"

namespace pvzre {
struct TermsBoxListener; struct TermsSliderListener;
struct MainMenu;
void Player_Save(Player* player);
void GameSelector_SlideZombatar(MainMenu* menu);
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
static_assert(offsetof(AvatarTermsDialog, boxListener) == 0x18C && offsetof(AvatarTermsDialog, arrowAlpha) == 0x1A8 && offsetof(AvatarTermsDialog, scrolled) == 0x1B8);
constexpr int kNumber = 52, kAgreed = 500, kAccept = 501, kRefuse = 502, kSlider = 503;
AvatarTermsDialog* From(void* part, std::size_t place) { return reinterpret_cast<AvatarTermsDialog*>(static_cast<char*>(part) - place); }
AvatarTermsDialog* From(DialogListener* part) { return From(part, offsetof(Dialog, buttonListener)); }
void Close(App* app) {
    constexpr int kFind = 0x124, kKill = 0x134;
    if (CallVirtual<Dialog*>(app, kFind, kNumber)) CallVirtual<bool>(app, kKill, kNumber);
}
bool Hit(StoneButton* button) { return FieldAt<bool>(button, 0x20) && !FieldAt<bool>(button, 0x22) && !button->hidden; }
}  // namespace

void AvatarTermsDialog_Destruct(AvatarTermsDialog* dialog) {
    SetTables(dialog, 0x6FAE88, 0x6FAFC0);
    SetTable(dialog, 0x6FAFDC, offsetof(AvatarTermsDialog, boxListener));
    SetTable(dialog, 0x6FAFE0, offsetof(AvatarTermsDialog, sliderListener));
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
