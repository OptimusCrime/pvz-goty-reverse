// See left_out.h: what takes the place of the parts that we do not rewrite. Empty in pvzre.dll.
#ifdef PVZRE_OWN_PROGRAM
#include "framework/app/left_out.h"

namespace pvzre {
void SexyAppBase_ReadRegistry(Program* program);

// No adverts and no test login: whoever asks for them finds none.
void* Internet_Construct(void* internet) {
    Library_Delete(internet);
    return nullptr;
}
void Internet_LoadAdverts(void*) {}
void Internet_UpdateAdverts(void*) {}
void* TestLogin_Construct(void* room, Program*) {
    Library_Delete(room);
    return nullptr;
}
void DumpProgramInfo(Program*) {}

void Licence_Keep(Program*, Text name, Text code, int, int) {
    misc::String_Free(&code);
    misc::String_Free(&name);
}

// Three places in the app's table of functions that lead to the licence client or the test login.
void App_ReadSettings(Program* program) { SexyAppBase_ReadRegistry(program); }  // without what belongs to the licence
void App_StartService(Program*) {}
void App_CheckTestLogin(Program*) {}
REPLACE_OWN(0x4541A0, App_ReadSettings, ecx)
REPLACE_OWN(0x45B5A0, App_StartService, ecx)
REPLACE_OWN(0x458580, App_CheckTestLogin, ecx)
}  // namespace pvzre
#endif  // PVZRE_OWN_PROGRAM
