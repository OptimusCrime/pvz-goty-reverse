// See left_out.h: what takes the place of the parts that we do not rewrite. Empty in pvzre.dll.
#ifdef PVZRE_OWN_PROGRAM
#include "framework/app/left_out.h"

namespace pvzre {
void SexyAppBase_ReadRegistry(Program* program);
bool App_ReadBuffer(Program* program, const Text* path, Buffer* buffer, bool unrecorded);
bool SexyAppBase_RegistryRead(Program* program, const Text* name, std::uint32_t* kind, std::uint8_t* value, std::uint32_t* length);

// A recording holds the answer to every question that the original asks of files and registry, also in the parts that are left out here. So whenever one is made
// or played back, the same questions are asked at the same places, and the answers are not used.
namespace {
bool IsRecorded(const Program* program) { return program->records || program->replays; }
}  // namespace

// No adverts and no test login: whoever asks for them finds none.
void* Internet_Construct(void* internet) {
    Library_Delete(internet);
    return nullptr;
}
void Internet_LoadAdverts(void*) {
    Program* const program = misc::TheProgram();
    if (!IsRecorded(program)) return;
    misc::LocalText list("adlist.txt");
    misc::LocalBuffer ignored;
    App_ReadBuffer(program, &list, &ignored, false);
}
void Internet_UpdateAdverts(void*) {}
void* TestLogin_Construct(void* room, Program*) {
    Library_Delete(room);
    return nullptr;
}
void DumpProgramInfo(Program*) {}

void Licence_Keep(Program*, Text name, Text code, int, int) {
    String_Free(&code);
    String_Free(&name);
}

// Three places in the app's table of functions that lead to the licence client or the test login.
// Without what belongs to the licence.
void App_ReadSettings(Program* program) {
    SexyAppBase_ReadRegistry(program);
    if (!IsRecorded(program)) return;
    constexpr std::uintptr_t kAskedFor[] = {0x702FBC, 0x702FC4, 0x70300C, 0x703018, 0x703024, 0x703030, 0x70303C, 0x70303C};
    for (const std::uintptr_t place : kAskedFor) {
        misc::LocalText name(GameText(place));
        std::uint8_t ignored[512];
        std::uint32_t kind, length = sizeof ignored;
        SexyAppBase_RegistryRead(program, &name, &kind, ignored, &length);
    }
}
void App_StartService(Program*) {}
void App_CheckTestLogin(Program*) {}
void App_ShowAdvertAtEnd(Program*) {}  // every second time the program ends
REPLACE_OWN(0x4541A0, App_ReadSettings, ecx)
REPLACE_OWN(0x45B5A0, App_StartService, ecx)
REPLACE_OWN(0x458580, App_CheckTestLogin, ecx)
REPLACE_OWN(0x63AA80, App_ShowAdvertAtEnd, ecx)
}  // namespace pvzre
#endif  // PVZRE_OWN_PROGRAM
