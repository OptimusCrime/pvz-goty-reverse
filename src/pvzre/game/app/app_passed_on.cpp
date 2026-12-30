// Places of the game's tables that only pass on to the framework, each a function of its own in the original (re/small_functions.md).
#include "game/app/app_originals.h"

namespace pvzre {
ORIGINAL(0x5DDDA0, void, SexyAppBase_ResourceError, (App* app, const Text* words), STACK(1) REG(ecx, 0))
ORIGINAL(0x63A610, void, SexyApp_URLOpenSucceeded, (App* app, const Text* address), REG(ecx, 0) STACK(1))

void GameApp_ResourceError(App* app, const Text* words) { SexyAppBase_ResourceError(app, words); }
REPLACE_VOID(0x456940, 4, GameApp_ResourceError, ecx, s0)

// The browser is there: the dialog that said so goes.
void GameApp_BrowserOpened(App* app, const Text* address) {
    constexpr int kCloseDialog = 0x134, kOpeningBrowser = 11;
    SexyApp_URLOpenSucceeded(app, address);
    CallVirtual<void>(app, kCloseDialog, kOpeningBrowser);
}
REPLACE_VOID(0x458290, 4, GameApp_BrowserOpened, ecx, s0)
}  // namespace pvzre
