#pragma once
// What the game asks the licence client, which is not looked at. The program of its own plays only when Steam says that the game is owned, so there it is never a trial.
#include "replace.h"

namespace pvzre {
struct App;
#ifdef PVZRE_OWN_PROGRAM
inline bool App_IsTrial(App*) { return false; }
inline void App_ReportIngame(App*) {}  // the way to buy the whole game
inline void Service_Destruct(void*) {}
#else
ORIGINAL(0x45B570, bool, App_IsTrial, (App* app), REG(esi, 0))
ORIGINAL(0x45B550, void, App_ReportIngame, (App* app), REG(eax, 0))
ORIGINAL(0x63E130, void, Service_Destruct, (void* service), REG(ecx, 0))
#endif
}  // namespace pvzre
