// Places of the game's tables that only pass on to the framework, each a function of its own in the original (re/small_functions.md).
#include "game_data.h"
#include "game/app/app_originals.h"

namespace pvzre {  // written elsewhere
void SexyApp_URLOpenSucceeded(Program* program, const Text* page);
}  // namespace pvzre

namespace pvzre {
struct Program; void SexyAppBase_ResourceError(Program* program, bool ends);
inline void SexyApp_URLOpenSucceeded(App* app, const Text* address) { return Same<void>(static_cast<void (*)(Program*, const Text*)>(pvzre::SexyApp_URLOpenSucceeded), app, address); }

void GameApp_ResourceError(App* app, bool ends) { SexyAppBase_ResourceError(reinterpret_cast<Program*>(app), ends); }
REPLACE_VOID(0x456940, 4, GameApp_ResourceError, ecx, s0)

// The browser is there: the dialog that said so goes.
void GameApp_BrowserOpened(App* app, const Text* address) {
    constexpr int kCloseDialog = 0x134, kOpeningBrowser = 11;
    SexyApp_URLOpenSucceeded(app, address);
    CallVirtual<void>(app, kCloseDialog, kOpeningBrowser);
}
REPLACE_VOID(0x458290, 4, GameApp_BrowserOpened, ecx, s0)

// Before the game has a window of its own the message belongs to the one that is active.
void App_ErrorBox(const char* words, const char* heading) {
    void* const activeWindow = WindowsFunction(0x6D53DC);  // both the system's
    void* const showMessage = WindowsFunction(0x6D52A4);
    constexpr int kWindow = 0x374, kExclamation = 0x30;
    void* window = g_newRecordsApp ? FieldAt<void*>(g_newRecordsApp, kWindow) : nullptr;
    if (!window) window = CallLibrary<void*>(activeWindow, 0);
    CallLibrary<int>(showMessage, 0, window, words, heading, kExclamation);
}
REPLACE_VOID(0x523630, 0, App_ErrorBox, s0, s1)
}  // namespace pvzre
