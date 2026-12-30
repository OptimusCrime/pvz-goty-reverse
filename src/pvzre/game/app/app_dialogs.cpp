// The program's own questions: quitting, a new, renamed or deleted player, and what a button of a dialog does (re/dialogs.md).
#include "game/app/app_originals.h"

namespace pvzre {
void* NameDialog_Construct(void* place, App* app, bool renames);
ORIGINAL(0x463D20, void, Text_TrimName, (void* dialog, Text* result), STACK(1) STACK(0))
ORIGINAL(0x473040, Player*, Player_New, (void* list, const Text* name), STACK(1) REG(edi, 0))
ORIGINAL(0x472800, void, PlayerList_Save, (void* list), STACK(0))
ORIGINAL(0x472B00, void, PlayerList_Delete, (void* list, const Text* name), REG(ebx, 0) REG(eax, 1))
ORIGINAL(0x472B50, bool, PlayerList_Rename, (void* list, const Text* from, const Text* to), STACK(2) REG(edx, 0) REG(ecx, 1))
ORIGINAL(0x471D30, Player*, PlayerList_First, (void* list), REG(esi, 0))
ORIGINAL(0x52B6B0, void, UserDialog_RowDeleted, (void* dialog), REG(edi, 0))
ORIGINAL(0x69FD92, void*, Dialog_NewBlock, (int size), STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatLetters, (Text* result, const char* pattern, const char* letters), STACK(2) STACK(1) STACK(0))
void GameSelector_SyncPlayer(void* screen, bool changed);

ORIGINAL(0x536040, void*, AvatarTermsDialog_Construct, (void* place, App* app), STACK(1) STACK(0))
namespace {
enum Dialog_ { kQuit = 13, kLeaveGame = 22, kUsers = 29, kNewUser = 30, kDeleteUser = 31, kRenameUser = 32, kNewUserWrong = 33, kRenameWrong = 34, kCloudUpload = 56 };
enum Buttons { kYesNo = 1, kOkCancel = 2, kOkOnly = 4 };
constexpr int kFirstButton = 0x17C, kSecondButton = 0x180, kButtonWords = 0xA4, kField = 0x194, kPlayers = 0x948;
constexpr int kNameDialogSize = 0x198, kPageWidth = 800, kPageHeight = 600;
const char* const kOk = "[DIALOG_BUTTON_OK]";

void* Ask(App* app, int number, const Text& heading, const Text& words, const Text& foot, int buttons) { return CallVirtual<void*>(app, 0x120, number, 1, &heading, &words, &foot, buttons); }
void NameButton(void* dialog, int button, const char* name) {
    MadeText words;
    Text_Translate(&words, name);
    String_AssignPart(&FieldAt<Text>(FieldAt<void*>(dialog, button), kButtonWords), &words, 0, -1);
}
void PutInMiddle(void* dialog) {
    const int width = FieldAt<int>(dialog, 0x48), height = FieldAt<int>(dialog, 0x4C);
    CallVirtual<void>(dialog, 0xA0, (kPageWidth - width) / 2, (kPageHeight - height) / 2, width, height);
}
void Complain(App* app, int number, const char* headingName, const char* wordsName) {
    const OwnText foot(kOk), words(wordsName), heading(headingName);
    Ask(app, number, heading, words, foot, kOkOnly);
}
void* NewNameDialog(App* app, bool renames) {
    void* const room = Dialog_NewBlock(kNameDialogSize);
    void* const dialog = room ? NameDialog_Construct(room, app, renames) : nullptr;
    PutInMiddle(dialog);
    return dialog;
}
void* PlayersOf(App* app) { return FieldAt<void*>(app, kPlayers); }
void Focus(App* app, void* widget) { CallVirtual<void>(app->keys, 0x20, widget); }
void PlayerChanged(App* app) {
    CallVirtual<void>(app->keys, 0x28);
    if (app->mainMenu) GameSelector_SyncPlayer(app->mainMenu, true);
}
}  // namespace

void App_ShowCreateUserDialog(App* app) {
    CloseDialog(app, kNewUser);
    void* const dialog = NewNameDialog(app, false);
    CallVirtual<void>(app, 0x12C, kNewUser, dialog);
}
REPLACE_VOID(0x455A80, 0, App_ShowCreateUserDialog, edi)

// The terms for the maker of faces: three quarters of the window, in its middle.
void GameApp_ShowAvatarTermsDialog(App* app) {
    constexpr int kTerms = 0x34, kTermsDialogSize = 0x1BC;
    void* const room = Dialog_NewBlock(kTermsDialogSize);
    void* const dialog = room ? AvatarTermsDialog_Construct(room, app) : nullptr;
    const int width = FieldAt<int>(app, 0xC0), height = FieldAt<int>(app, 0xC4);
    CallVirtual<void>(dialog, 0xA0, width / 8, height / 8, width - width / 4, height - height / 4);
    CallVirtual<void>(app, 0x12C, kTerms, dialog);
    Focus(app, dialog);
}
REPLACE_VOID(0x454F70, 0, GameApp_ShowAvatarTermsDialog, esi)

// The name so far stands in the field, all of it chosen.
void App_ShowRenameUserDialog(App* app, const Text* name) {
    CloseDialog(app, kRenameUser);
    void* const dialog = NewNameDialog(app, true);
    CallVirtual<void>(FieldAt<void*>(dialog, kField), 0x124, name, 1);
    FieldAt<int>(FieldAt<void*>(dialog, kField), 0x104) = name->size;
    FieldAt<int>(FieldAt<void*>(dialog, kField), 0x108) = 0;
    CallVirtual<void>(app, 0x12C, kRenameUser, dialog);
}
REPLACE_VOID(0x456250, 4, App_ShowRenameUserDialog, edi, s0)

void App_AskQuit(App* app) {
    MadeText words, heading;
    Text_Translate(&words, "[QUIT_MESSAGE]");
    Text_Translate(&heading, "[QUIT_HEADER]");
    void* dialog;
    {
        const OwnText foot(g_textNothing);
        dialog = Ask(app, kQuit, heading, words, foot, kOkCancel);
    }
    NameButton(dialog, kFirstButton, "[QUIT_BUTTON]");
    PutInMiddle(dialog);
}
REPLACE_VOID(0x4583F0, 0, App_AskQuit, ecx)

void App_AskLeaveGame(App* app) {
    void* dialog;
    {
        const OwnText foot(g_textNothing), words("[LEAVE_GAME]"), heading("[LEAVE_GAME_HEADER]");
        dialog = Ask(app, kLeaveGame, heading, words, foot, kYesNo);
    }
    NameButton(dialog, kFirstButton, "[LEAVE_BUTTON]");
    NameButton(dialog, kSecondButton, "[DIALOG_BUTTON_CANCEL]");
}
REPLACE_VOID(0x454C40, 0, App_AskLeaveGame, ecx)

void App_AskDeleteUser(App* app, const Text* name) {
    CloseDialog(app, kDeleteUser);
    const OwnText foot(g_textNothing), heading("[ARE_YOU_SURE]");
    MadeText pattern, words;
    Text_Translate(&pattern, "[DELETE_USER_WARNING]");
    Text_FormatLetters(&words, Letters(&pattern), Letters(name));
    Ask(app, kDeleteUser, heading, words, foot, kYesNo);
}
REPLACE_VOID(0x455E90, 4, App_AskDeleteUser, ecx, s0)

void App_AskCloudUpload(App* app) {
    void* dialog;
    {
        const OwnText foot(g_textNothing);
        MadeText words, heading;
        Text_Translate(&words, "[STEAM_CLOUD_UPLOAD_MESSAGE]");
        Text_Translate(&heading, "[STEAM_CLOUD_UPLOAD_HEADER]");
        dialog = Ask(app, kCloudUpload, heading, words, foot, kYesNo);
    }
    NameButton(dialog, kFirstButton, "[STEAM_CLOUD_UPLOAD_OKAY_BUTTON]");
    NameButton(dialog, kSecondButton, "[STEAM_CLOUD_UPLOAD_CANCEL_BUTTON]");
}
REPLACE_VOID(0x458A40, 0, App_AskCloudUpload, ecx)

// The dialog for a new name is answered. Without any player it can not be left without a name.
void App_FinishUserDialog(App* app, bool accepted) {
    void* const dialog = OpenDialog(app, kNewUser);
    if (!dialog) return;
    MadeText name;
    Text_TrimName(dialog, &name);
    if ((accepted && name.size == 0) || (!app->player && (!accepted || name.size == 0))) {
        Complain(app, kNewUserWrong, "[ENTER_YOUR_NAME]", "[USER_ERROR_MESSAGE]");
        return;
    }
    if (!accepted) { CloseDialog(app, kNewUser); return; }
    Player* const player = Player_New(PlayersOf(app), &name);
    if (!player) { Complain(app, kNewUserWrong, "[NAME_CONFLICT]", "[ENTER_UNIQUE_PLAYER_NAME]"); return; }
    PlayerList_Save(PlayersOf(app));
    Player_Save(player);
    app->player = player;
    CloseDialog(app, kUsers);
    CloseDialog(app, kNewUser);
    PlayerChanged(app);
}
REPLACE_VOID(0x455B30, 4, App_FinishUserDialog, ecx, s0)

// Whether to delete a player is answered. Another one takes the place of the deleted one, or a name is asked for.
void App_DeleteUser(App* app, bool accepted) {
    CloseDialog(app, kDeleteUser);
    void* const users = OpenDialog(app, kUsers);
    if (!users) return;
    Focus(app, users);
    if (!accepted) return;
    OwnText before(g_textNothing);
    if (app->player) String_AssignPart(&before, reinterpret_cast<const Text*>(app->player), 0, -1);
    MadeText chosen;
    UserDialog_SelectedName(users, &chosen);
    if (String_Compare(&chosen, 0, chosen.size, Letters(&before), before.size) == 0) app->player = nullptr;
    PlayerList_Delete(PlayersOf(app), &chosen);
    UserDialog_RowDeleted(users);
    if (!app->player) {
        MadeText next;
        UserDialog_SelectedName(users, &next);
        app->player = PlayerList_ByName(PlayersOf(app), &next);
    }
    if (!app->player) app->player = PlayerList_First(PlayersOf(app));
    PlayerList_Save(PlayersOf(app));
    if (!app->player) App_ShowCreateUserDialog(app);
    PlayerChanged(app);
}
REPLACE_VOID(0x456010, 8, App_DeleteUser, s0, s1)

void App_RenameUser(App* app, bool accepted) {
    void* const users = OpenDialog(app, kUsers);
    if (!accepted) {
        CloseDialog(app, kRenameUser);
        Focus(app, users);
        return;
    }
    void* const dialog = OpenDialog(app, kRenameUser);
    if (!users || !dialog) return;
    MadeText before, name;
    UserDialog_SelectedName(users, &before);
    Text_TrimName(dialog, &name);
    if (name.size == 0) return;
    const bool plays = PlayerList_ByName(PlayersOf(app), &before) == app->player;
    if (!PlayerList_Rename(PlayersOf(app), &before, &name)) { Complain(app, kRenameWrong, "[NAME_CONFLICT]", "[ENTER_UNIQUE_PLAYER_NAME]"); return; }
    PlayerList_Save(PlayersOf(app));
    if (plays) app->player = PlayerList_ByName(PlayersOf(app), &name);
    void* const rows = FieldAt<void*>(users, kField);
    const int row = FieldAt<int>(rows, 0xFC);
    if (row < FieldAt<int>(users, 0x1A0)) CallVirtual<void>(rows, 0x128, row, static_cast<const Text*>(&name));
    CallVirtual<void>(app->keys, 0x28);
    CloseDialog(app, kRenameUser);
    Focus(app, users);
}
REPLACE_VOID(0x456330, 4, App_RenameUser, edi, s0)
}  // namespace pvzre
