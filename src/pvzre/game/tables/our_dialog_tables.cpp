#include "game/tables/our_dialog_tables.h"
#include "framework/tables/our_widget_tables.h"

namespace pvzre {
// Defined beside the kinds they belong to. A declaration here that does not fit its function does not link.
struct AvatarTermsDialog;
struct BaseDialog;
struct BoxListener;
struct Button;
struct ContinueDialog;
struct CopySeedDialog;
struct DialogButton;
struct DialogCover;
struct DialogListener;
struct Edit;
struct EditListener;
struct GameOverDialog;
struct Graphics;
struct NameDialog;
struct NameField;
struct OptionsDialog;
struct Picture;
struct PictureButton;
struct Rect;
struct SliderListener;
struct TermsBoxListener;
struct TermsSliderListener;
struct Text;
struct UserDialog;
struct UserListListener;
struct WidgetManager;
struct ZombatarDialog;
Button* Button_Delete(Button* object, int how);
void ButtonFont_DrawText(Button* button, Graphics* g, Picture* picture, const Rect* part, int x, int y);
void ButtonFont_SetFont(Button* button, void* font);
void ButtonFont_SetArea(Button* button, int x, int y, int width, int height);
void Button_SetLabel(Button* button, const Text* text);
void Button_ZeroPair(int* pair);
DialogButton* DialogButton_Delete(DialogButton* button, int how);
void DialogButton_DrawText(DialogButton* button, Graphics* g);
void PictureButton_Draw(PictureButton* button, Graphics* g);
bool PictureButton_IsPointVisible(PictureButton* button, int x, int y);
Edit* EditField_Delete(Edit* field, int how);
void EditField_KeyChar(NameField* field, char letter);
void EditField_KeyDown(NameField* field, int key);
DialogCover* DialogCover_Delete(DialogCover* object, int how);
void DialogCover_Update(DialogCover* cover);
void DialogCover_Draw(DialogCover* cover, Graphics* g);
BaseDialog* BaseDialog_Delete(BaseDialog* object, int how);
void BaseDialog_Added(BaseDialog* dialog, WidgetManager* manager);
void BaseDialog_Removed(void* place, void* manager);
void BaseDialog_Update(BaseDialog* dialog);
void BaseDialog_Draw(BaseDialog* dialog, Graphics* g);
void BaseDialog_Resize(BaseDialog* dialog, int x, int y, int width, int height);
void BaseDialog_KeyDown(BaseDialog* dialog, int key);
void BaseDialog_SetButtonFont(BaseDialog* dialog, int enabledAt);
void GameDialog_ButtonSound(BaseDialog* dialog, int, int);
void BaseDialog_ButtonPress(DialogListener* listenerPart, int);
void BaseDialog_ButtonReleased(DialogListener* listenerPart, int button);
CopySeedDialog* CopySeedDialog_Destruct(CopySeedDialog* dialog, int flags);
void CopySeedDialog_Update(CopySeedDialog* dialog);
void CopySeedDialog_Draw(CopySeedDialog* dialog, Graphics* g);
void CopySeedDialog_MouseDown(CopySeedDialog* dialog, int x, int y, int clicks);
void GameOverDialog_Added(GameOverDialog* dialog, WidgetManager* manager);
void GameOverDialog_Removed(GameOverDialog* dialog, WidgetManager* manager);
void GameOverDialog_MouseDrag(GameOverDialog* dialog, int x, int y);
void GameOverDialog_ButtonReleased(DialogListener* listenerPart, int button);
NameDialog* NameDialog_Delete(NameDialog* object, int how);
void NameDialog_Added(NameDialog* dialog, WidgetManager* manager);
void NameDialog_Removed(NameDialog* dialog, WidgetManager* manager);
void NameDialog_Draw(NameDialog* dialog, Graphics* g);
void NameDialog_Resize(NameDialog* dialog, int x, int y, int width, int height);
int TextDialog_GetPreferredHeight(BaseDialog* dialog, int width);
void NameDialog_TextEntered(EditListener* editPart, int, const Text*);
bool NameDialog_AllowsCharacter(EditListener*, int, char letter);
OptionsDialog* OptionsDialog_Delete(OptionsDialog* object, int how);
void OptionsDialog_Added(OptionsDialog* dialog, WidgetManager* manager);
void OptionsDialog_Removed(OptionsDialog* dialog, WidgetManager* manager);
void OptionsDialog_Draw(OptionsDialog* dialog, Graphics* g);
void OptionsDialog_Resize(OptionsDialog* dialog, int x, int y, int width, int height);
void OptionsDialog_KeyDown(OptionsDialog* dialog, int key);
int OptionsDialog_GetPreferredHeight(OptionsDialog*, int);
void OptionsDialog_ButtonPress(DialogListener* listenerPart, int);
void OptionsDialog_ButtonReleased(DialogListener* listenerPart, int button);
void OptionsDialog_SliderMoved(SliderListener* sliderPart, int slider, double value);
void OptionsDialog_BoxChecked(BoxListener* boxPart, int box, bool checked);
ContinueDialog* ContinueDialog_Delete(ContinueDialog* object, int how);
void ContinueDialog_Added(ContinueDialog* dialog, WidgetManager* manager);
void ContinueDialog_Removed(ContinueDialog* dialog, WidgetManager* manager);
void ContinueDialog_Resize(ContinueDialog* dialog, int x, int y, int width, int height);
void ContinueDialog_ButtonReleased(DialogListener* listenerPart, int button);
AvatarTermsDialog* AvatarTermsDialog_Delete(AvatarTermsDialog* object, int how);
void AvatarTermsDialog_Added(AvatarTermsDialog* dialog, WidgetManager* manager);
void AvatarTermsDialog_Removed(AvatarTermsDialog* dialog, WidgetManager* manager);
void AvatarTermsDialog_Update(AvatarTermsDialog* dialog);
void AvatarTermsDialog_Draw(AvatarTermsDialog* dialog, Graphics* g);
void AvatarTermsDialog_Resize(AvatarTermsDialog* dialog, int x, int y, int width, int height);
void AvatarTermsDialog_MouseUp(AvatarTermsDialog* dialog, int, int, int);
void AvatarTermsDialog_BoxChecked(AvatarTermsDialog* dialog, int box, bool checked);
void AvatarTermsDialog_ButtonPress(DialogListener* listenerPart, int);
void AvatarTermsDialog_ButtonReleased(DialogListener* listenerPart, int button);
void AvatarTermsDialog_BoxCheckedThunk(TermsBoxListener* part, int box, bool checked);
void AvatarTermsDialog_SliderMoved(TermsSliderListener* part, int slider, double value);
UserDialog* UserDialog_Delete(UserDialog* object, int how);
void UserDialog_Added(UserDialog* dialog, WidgetManager* manager);
void UserDialog_Removed(UserDialog* dialog, WidgetManager* manager);
void UserDialog_Draw(UserDialog* dialog, Graphics* g);
void UserDialog_Resize(UserDialog* dialog, int x, int y, int width, int height);
int UserDialog_GetPreferredHeight(UserDialog* dialog, int width);
void UserDialog_ButtonReleased(DialogListener* listenerPart, int button);
void UserDialog_RowClicked(UserListListener* listPart, int, int row, int clicks);
void UserDialog_TextEntered(EditListener* editPart, int, const Text*);
bool UserDialog_AllowsCharacter(EditListener*, int, char letter);
ZombatarDialog* ZombatarDialog_Delete(ZombatarDialog* object, int how);
void ZombatarDialog_Added(ZombatarDialog* dialog, WidgetManager* manager);
void ZombatarDialog_Removed(ZombatarDialog* dialog, WidgetManager* manager);
void ZombatarDialog_Update(ZombatarDialog* dialog);
void ZombatarDialog_Draw(ZombatarDialog* dialog, Graphics* g);

StoneButtonTable MakeStoneButtonTable() {
    StoneButtonTable table{};
    table.Delete = Ours<Button_Delete>;
    table.DrawButtonImage = Ours<ButtonFont_DrawText>;
    table.SetFont = Ours<ButtonFont_SetFont>;
    table.Resize = Ours<ButtonFont_SetArea>;
    table.SetLabel = Ours<Button_SetLabel>;
    table.ZeroPair = Ours<Button_ZeroPair>;
    return table;
}

ButtonTable MakeGameButtonTable() {
    ButtonTable table = kDialogButtonTable.Ours();
    table.Delete = Ours<DialogButton_Delete>;
    table.Draw = Ours<DialogButton_DrawText>;
    return table;
}

ButtonTable MakePictureButtonTable() {
    ButtonTable table = kDialogButtonTable.Ours();
    table.Delete = Ours<DialogButton_Delete>;
    table.Draw = Ours<PictureButton_Draw>;
    table.IsPointVisible = Ours<PictureButton_IsPointVisible>;
    return table;
}

EditTable MakeNameFieldTable() {
    EditTable table = kEditTable.Ours();
    table.Delete = Ours<EditField_Delete>;
    table.KeyChar = Ours<EditField_KeyChar>;
    table.KeyDown = Ours<EditField_KeyDown>;
    return table;
}

WidgetTable MakeDialogCoverTable() {
    WidgetTable table = kWidgetTable.Ours();
    table.Delete = Ours<DialogCover_Delete>;
    table.Update = Ours<DialogCover_Update>;
    table.Draw = Ours<DialogCover_Draw>;
    return table;
}

GameDialogTable MakeBaseDialogTable() {
    GameDialogTable table{kDialogTable.Ours()};
    table.Delete = Ours<BaseDialog_Delete>;
    table.AddedToManager = Ours<BaseDialog_Added>;
    table.RemovedFromManager = Ours<BaseDialog_Removed>;
    table.Update = Ours<BaseDialog_Update>;
    table.Draw = Ours<BaseDialog_Draw>;
    table.Resize = Ours<BaseDialog_Resize>;
    table.KeyDown = Ours<BaseDialog_KeyDown>;
    table.SetButtonsEnabledAt = Ours<BaseDialog_SetButtonFont>;
    table.ButtonSound = Ours<GameDialog_ButtonSound>;
    return table;
}

ButtonListenerTable MakeGameDialogButtonsTable() {
    ButtonListenerTable table = kDialogButtonsTable.Ours();
    table.Press = Ours<BaseDialog_ButtonPress>;
    table.Depress = Ours<BaseDialog_ButtonReleased>;
    return table;
}

GameDialogTable MakeCopySeedDialogTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.Delete = Ours<CopySeedDialog_Destruct>;
    table.Update = Ours<CopySeedDialog_Update>;
    table.Draw = Ours<CopySeedDialog_Draw>;
    table.MouseDownCounted = Ours<CopySeedDialog_MouseDown>;
    table.MouseUpCounted = DoesNothing;
    return table;
}

GameDialogTable MakeLostDialogTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.AddedToManager = Ours<GameOverDialog_Added>;
    table.RemovedFromManager = Ours<GameOverDialog_Removed>;
    table.MouseDrag = Ours<GameOverDialog_MouseDrag>;
    return table;
}

ButtonListenerTable MakeLostDialogButtonsTable() {
    ButtonListenerTable table = kGameDialogButtonsTable.Ours();
    table.Depress = Ours<GameOverDialog_ButtonReleased>;
    return table;
}

GameDialogTable MakeNameDialogTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.Delete = Ours<NameDialog_Delete>;
    table.AddedToManager = Ours<NameDialog_Added>;
    table.RemovedFromManager = Ours<NameDialog_Removed>;
    table.Draw = Ours<NameDialog_Draw>;
    table.Resize = Ours<NameDialog_Resize>;
    table.GetPreferredHeight = Ours<TextDialog_GetPreferredHeight>;
    return table;
}

EditListenerTable MakeNameDialogEditTable() {
    EditListenerTable table{};
    table.TextEntered = Ours<NameDialog_TextEntered>;
    table.AllowsKey = SaysYes;
    table.AllowsLetter = Ours<NameDialog_AllowsCharacter>;
    table.AllowsText = SaysYes;
    return table;
}

DialogTable MakeOptionsDialogTable() {
    DialogTable table = kDialogTable.Ours();
    table.Delete = Ours<OptionsDialog_Delete>;
    table.AddedToManager = Ours<OptionsDialog_Added>;
    table.RemovedFromManager = Ours<OptionsDialog_Removed>;
    table.Draw = Ours<OptionsDialog_Draw>;
    table.Resize = Ours<OptionsDialog_Resize>;
    table.KeyDown = Ours<OptionsDialog_KeyDown>;
    table.GetPreferredHeight = Ours<OptionsDialog_GetPreferredHeight>;
    return table;
}

ButtonListenerTable MakeOptionsDialogButtonsTable() {
    ButtonListenerTable table = kDialogButtonsTable.Ours();
    table.Press = Ours<OptionsDialog_ButtonPress>;
    table.Depress = Ours<OptionsDialog_ButtonReleased>;
    return table;
}

SliderListenerTable MakeOptionsDialogSlidersTable() {
    SliderListenerTable table{};
    table.SliderMoved = Ours<OptionsDialog_SliderMoved>;
    return table;
}

CheckboxListenerTable MakeOptionsDialogBoxesTable() {
    CheckboxListenerTable table{};
    table.CheckboxChecked = Ours<OptionsDialog_BoxChecked>;
    return table;
}

GameDialogTable MakeContinueDialogTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.Delete = Ours<ContinueDialog_Delete>;
    table.AddedToManager = Ours<ContinueDialog_Added>;
    table.RemovedFromManager = Ours<ContinueDialog_Removed>;
    table.Resize = Ours<ContinueDialog_Resize>;
    table.GetPreferredHeight = Ours<TextDialog_GetPreferredHeight>;
    return table;
}

ButtonListenerTable MakeContinueDialogButtonsTable() {
    ButtonListenerTable table = kGameDialogButtonsTable.Ours();
    table.Depress = Ours<ContinueDialog_ButtonReleased>;
    return table;
}

GameDialogTable MakeTermsDialogTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.Delete = Ours<AvatarTermsDialog_Delete>;
    table.AddedToManager = Ours<AvatarTermsDialog_Added>;
    table.RemovedFromManager = Ours<AvatarTermsDialog_Removed>;
    table.Update = Ours<AvatarTermsDialog_Update>;
    table.Draw = Ours<AvatarTermsDialog_Draw>;
    table.Resize = Ours<AvatarTermsDialog_Resize>;
    table.MouseUpCounted = Ours<AvatarTermsDialog_MouseUp>;
    table.GetPreferredHeight = Ours<TextDialog_GetPreferredHeight>;
    table.ButtonSound = Ours<AvatarTermsDialog_BoxChecked>;
    return table;
}

ButtonListenerTable MakeTermsDialogButtonsTable() {
    ButtonListenerTable table = kGameDialogButtonsTable.Ours();
    table.Press = Ours<AvatarTermsDialog_ButtonPress>;
    table.Depress = Ours<AvatarTermsDialog_ButtonReleased>;
    return table;
}

CheckboxListenerTable MakeTermsDialogBoxTable() {
    CheckboxListenerTable table{};
    table.CheckboxChecked = Ours<AvatarTermsDialog_BoxCheckedThunk>;
    return table;
}

SliderListenerTable MakeTermsDialogSliderTable() {
    SliderListenerTable table{};
    table.SliderMoved = Ours<AvatarTermsDialog_SliderMoved>;
    return table;
}

GameDialogTable MakeUserDialogTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.Delete = Ours<UserDialog_Delete>;
    table.AddedToManager = Ours<UserDialog_Added>;
    table.RemovedFromManager = Ours<UserDialog_Removed>;
    table.Draw = Ours<UserDialog_Draw>;
    table.Resize = Ours<UserDialog_Resize>;
    table.GetPreferredHeight = Ours<UserDialog_GetPreferredHeight>;
    return table;
}

ButtonListenerTable MakeUserDialogButtonsTable() {
    ButtonListenerTable table = kGameDialogButtonsTable.Ours();
    table.Depress = Ours<UserDialog_ButtonReleased>;
    return table;
}

ListListenerTable MakeUserDialogListTable() {
    ListListenerTable table{};
    table.ListClicked = Ours<UserDialog_RowClicked>;
    table.ListClosed = DoesNothing;
    table.ListHovered = DoesNothing;
    return table;
}

EditListenerTable MakeUserDialogEditTable() {
    EditListenerTable table{};
    table.TextEntered = Ours<UserDialog_TextEntered>;
    table.AllowsKey = SaysYes;
    table.AllowsLetter = Ours<UserDialog_AllowsCharacter>;
    table.AllowsText = SaysYes;
    return table;
}

GameDialogTable MakeZombatarDialogTable() {
    GameDialogTable table = kBaseDialogTable.Ours();
    table.Delete = Ours<ZombatarDialog_Delete>;
    table.AddedToManager = Ours<ZombatarDialog_Added>;
    table.RemovedFromManager = Ours<ZombatarDialog_Removed>;
    table.Update = Ours<ZombatarDialog_Update>;
    table.Draw = Ours<ZombatarDialog_Draw>;
    table.MouseDownCounted = DoesNothing;
    table.MouseUpCounted = DoesNothing;
    return table;
}

void FillDialogTables() {
    kStoneButtonTable.Fill();
    kGameButtonTable.Fill();
    kPictureButtonTable.Fill();
    kNameFieldTable.Fill();
    kDialogCoverTable.Fill();
    kBaseDialogTable.Fill();
    kGameDialogButtonsTable.Fill();
    kCopySeedDialogTable.Fill();
    kLostDialogTable.Fill();
    kLostDialogButtonsTable.Fill();
    kNameDialogTable.Fill();
    kNameDialogEditTable.Fill();
    kOptionsDialogTable.Fill();
    kOptionsDialogButtonsTable.Fill();
    kOptionsDialogSlidersTable.Fill();
    kOptionsDialogBoxesTable.Fill();
    kContinueDialogTable.Fill();
    kContinueDialogButtonsTable.Fill();
    kTermsDialogTable.Fill();
    kTermsDialogButtonsTable.Fill();
    kTermsDialogBoxTable.Fill();
    kTermsDialogSliderTable.Fill();
    kUserDialogTable.Fill();
    kUserDialogButtonsTable.Fill();
    kUserDialogListTable.Fill();
    kUserDialogEditTable.Fill();
    kZombatarDialogTable.Fill();
}
}  // namespace pvzre
