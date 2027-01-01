#include "game/tables/our_app_tables.h"
#include "framework/tables/our_program_tables.h"

namespace pvzre {
// Defined beside the kinds they belong to. A declaration here that does not fit its function does not link.
struct App;
struct DataReader;
struct DataWriter;
struct PlayerFile;
struct PlayerList;
struct Program;
struct Text;
void GameApp_ButtonReleased(App* app, int button);
void App_UpdateFrame(App* app);
void GameApp_UpdatePointer(App* app);
void GameApp_ReadRegistry(App* app);
App* GameApp_Delete(App* app, int how);
void GameApp_LoadingThread(App* app);
void GameApp_WriteRegistry(App* app);
void App_ReadSettings(Program* program);
void* GameApp_NewDialog(App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons);
void GameApp_OpenBrowser(App* app, const Text* page);
void GameApp_BrowserOpened(App* app, const Text* address);
bool GameApp_ShowOpeningBrowser(App* app, const Text* page, bool ends);
void GameApp_Shutdown(App* app);
void GameApp_CommandLineArgument(App* app, Text* name, Text* value);
void GameApp_Start(App* app);
void GameApp_Init(App* app);
void GameApp_PlaySample(App* app, int sound);
void GameApp_SwitchWindowMode(App* app, bool window, bool in3D, bool force);
void* GameApp_ShowDialogText(App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons);
bool GameApp_CloseDialog(App* app, int number);
void GameApp_DialogAdded(App* app);
void GameApp_PauseOnFocusLoss(App* app);
bool GameApp_DebugKey(App* app, int key);
bool GameApp_CloseAsked(App* app);
bool GameApp_LoopStep(App* app);
void App_LeaveTitle(App* app);
void GameApp_ResourceError(App* app, bool ends);
DataReader* DataReader_Delete(DataReader* reader, int way);
DataWriter* FileWriter_Delete(DataWriter* writer, int way);
PlayerFile* DataWriter_Delete(PlayerFile* file, int way);
PlayerList* PlayerList_DeleteObject(PlayerList* list, int way);

AppTable MakeAppTable() {
    AppTable table{kOwnProgramTable.Ours()};
    table.Depress = Ours<GameApp_ButtonReleased>;
    table.UpdateFrame = Hooked<0x4577A0, App_UpdateFrame>;
    table.UpdatePointer = Ours<GameApp_UpdatePointer>;
    table.LoadingCompleted = Ours<GameApp_ReadRegistry>;
    table.Delete = Ours<GameApp_Delete>;
    table.LoadingThread = Ours<GameApp_LoadingThread>;
    table.WriteRegistry = Ours<GameApp_WriteRegistry>;
    table.ReadRegistry = Ours<App_ReadSettings>;
    table.NewDialog = Ours<GameApp_NewDialog>;
    table.DeveloperSlot26 = DoesNothing;
    table.OpenBrowser = Ours<GameApp_OpenBrowser>;
    table.BrowserOpened = Ours<GameApp_BrowserOpened>;
    table.ShowOpeningBrowser = Ours<GameApp_ShowOpeningBrowser>;
    table.Shutdown = Ours<GameApp_Shutdown>;
    table.CommandLineArgument = Ours<GameApp_CommandLineArgument>;
    table.Start = Ours<GameApp_Start>;
    table.Init = Ours<GameApp_Init>;
    table.PlaySample = Ours<GameApp_PlaySample>;
    table.SwitchWindowMode = Ours<GameApp_SwitchWindowMode>;
    table.ShowDialogText = Ours<GameApp_ShowDialogText>;
    table.CloseDialog = Ours<GameApp_CloseDialog>;
    table.DialogAdded = Ours<GameApp_DialogAdded>;
    table.PauseOnFocusLoss = Ours<GameApp_PauseOnFocusLoss>;
    table.DebugKey = Ours<GameApp_DebugKey>;
    table.CloseAsked = Ours<GameApp_CloseAsked>;
    table.Loop = Ours<GameApp_LoopStep>;
    table.LeaveTitle = Ours<App_LeaveTitle>;
    table.ResourceError = Ours<GameApp_ResourceError>;
    return table;
}

DialogListenerTable MakeAppDialogsTable() {
    DialogListenerTable table = kOwnProgramDialogsTable.Ours();
    return table;
}

DeletableTable MakeDataReaderTable() {
    DeletableTable table{};
    table.Delete = Ours<DataReader_Delete>;
    return table;
}

DeletableTable MakeDataWriterTable() {
    DeletableTable table{};
    table.Delete = Ours<FileWriter_Delete>;
    return table;
}

DeletableTable MakePlayerFileTable() {
    DeletableTable table{};
    table.Delete = Ours<DataWriter_Delete>;
    return table;
}

DeletableTable MakePlayerListTable() {
    DeletableTable table{};
    table.Delete = Ours<PlayerList_DeleteObject>;
    return table;
}

void FillAppTables() {
    kAppTable.Fill();
    kAppDialogsTable.Fill();
    kDataReaderTable.Fill();
    kDataWriterTable.Fill();
    kPlayerFileTable.Fill();
    kPlayerListTable.Fill();
}
}  // namespace pvzre
