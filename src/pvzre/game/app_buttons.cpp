// What answering a dialog of the program does (re/dialogs.md). A button's number: 2000 and the dialog for yes, 3000 and the dialog for no.
#include "game/app_originals.h"

namespace pvzre {
void App_AskCloudUpload(App* app);
void App_FinishUserDialog(App* app, bool accepted);
void App_DeleteUser(App* app, bool accepted);
void App_RenameUser(App* app, bool accepted);
void App_SelectUser(App* app, bool chosen);
bool App_ApplyOptions(App* app);
void App_BackToNameField(App* app, int complaint);
void App_DeleteFaceConfirmed(App* app);
void App_FacesNoticeRead(App* app);
void App_RestartLevel(App* app);
void App_LeaveToMenu(App* app);
void GameApp_ShowMainMenu(App* app);
void Board_AddSun(Board* board, int amount);
void Music_Stop(Music* music);
ORIGINAL(0x40C110, void, Board_TrySave, (Board* board), STACK(0))
ORIGINAL(0x433990, bool, App_FinishJumpDialog, (void* dialog), STACK(0))
ORIGINAL(0x455160, void, App_MoveUsersToCloud, (App* app), REG(ebx, 0))

namespace {
enum Dialog_ {
    kNewGame = 0, kOptions = 2, kFive = 5, kSix = 6, kSeven = 7, kEight = 8, kQuit = 13, kFifteen = 15, kSixteen = 16, kNineteen = 19, kLessSun = 20, kTwentyOne = 21, kLeaveLevel = 22,
    kUsers = 29, kNewUser = 30, kDeleteUser = 31, kRenameUser = 32, kNewUserWrong = 33, kRenameWrong = 34, kJump = 35, kRestart = 39, kFortyTwo = 42, kDeleteFace = 54, kFacesNotice = 55, kCloudUpload = 56,
    kNoticeYes = 20008, kNoticeNo = 10008
};
constexpr int kRound = 10000, kYes = 2000, kNo = 3000, kNoEnd = 4000, kSunGiven = 100, kLeft = 4, kJumped = 6, kCloseMessage = 0x10;
inline void* const g_postMessage = reinterpret_cast<void*>(0x6D53D4);  // the library's: asks the window to close

void AnswerYes(App* app, int dialog) {
    switch (dialog) {
        case kNewGame: CloseDialog(app, dialog); GameApp_ShowMainMenu(app); return;
        case kOptions: App_ApplyOptions(app); return;
        case kFive: case kSix: return;
        case kQuit: CloseDialog(app, dialog); CallLibrary<int>(g_postMessage, 0, FieldAt<void*>(app, 0x374), kCloseMessage, 0, 0); return;
        case kLessSun: CloseDialog(app, dialog); Board_AddSun(app->board, kSunGiven); return;
        case kLeaveLevel:
            CloseDialog(app, dialog);
            app->levelEnded = kLeft;
            Board_TrySave(app->board);
            App_LeaveToMenu(app);
            return;
        case kUsers: App_SelectUser(app, true); return;
        case kNewUser: App_FinishUserDialog(app, true); return;
        case kDeleteUser: App_DeleteUser(app, true); return;
        case kRenameUser: App_RenameUser(app, true); return;
        case kNewUserWrong: case kRenameWrong: App_BackToNameField(app, dialog); return;
        case kJump: {
            void* const jump = OpenDialog(app, dialog);
            if (!jump || !App_FinishJumpDialog(jump)) return;
            CloseDialog(app, dialog);
            Music_Stop(app->music);
            const Mode mode = app->mode;
            app->levelEnded = kJumped;
            App_StartMode(app, mode, false);
            return;
        }
        case kRestart: App_RestartLevel(app); return;
        case kDeleteFace: App_DeleteFaceConfirmed(app); return;
        case kFacesNotice: App_FacesNoticeRead(app); return;
        case kCloudUpload: App_MoveUsersToCloud(app); return;
        case kNoticeYes: CloseDialog(app, dialog); CloseDialog(app, kEight); return;
        default: CloseDialog(app, dialog); return;
    }
}
void AnswerNo(App* app, int dialog) {
    switch (dialog) {
        case kFive: CloseDialog(app, dialog); CallVirtual<void>(app, 0xA8); return;
        case kUsers: case kJump: if (OpenDialog(app, dialog)) CloseDialog(app, dialog); return;
        case kNewUser: App_FinishUserDialog(app, false); return;
        case kDeleteUser: App_DeleteUser(app, false); return;
        case kRenameUser: App_RenameUser(app, false); return;
        case kCloudUpload: FieldAt<bool>(app, 0xA14) = true; CloseDialog(app, dialog); return;
        case kNoticeNo: CloseDialog(app, dialog); CloseDialog(app, kEight); return;
        default: CloseDialog(app, dialog); return;
    }
}
}  // namespace

void GameApp_ButtonReleased(App* app, int button) {
    const int kind = button % kRound;
    if (kind >= kYes && kind < kNo) AnswerYes(app, button - kYes);
    else if (kind >= kNo && kind < kNoEnd) AnswerNo(app, button - kNo);
}
REPLACE_VOID(0x458590, 4, GameApp_ButtonReleased, ecx, s0)
}  // namespace pvzre
