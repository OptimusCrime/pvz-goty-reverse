// The kind of program that the maker's games have in common, above the framework's: making it and taking it apart (re/framework_base.md).
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
Program* SexyAppBase_Construct(Program* program);
void SexyAppBase_Destruct(Program* program);
namespace {
ORIGINAL(0x5FDA20, void*, Internet_Construct, (void* internet), REG(ecx, 0))
ORIGINAL(0x6A19B0, char*, Library_CopyLetters, (char* to, const char* from, std::size_t most), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0E1B, int, Library_Number, (const char* letters), STACK(0))
constexpr int kProgramTable = 0x70346C, kListenerTable = 0x703618;
Program*& g_ownProgram = *reinterpret_cast<Program**>(0x731DA0);
const char* const& g_build = *reinterpret_cast<const char* const*>(0x7230D0);  // the number of the build in 8 letters, then its date

void SetTables(Program* program) {
    *reinterpret_cast<int*>(program->all) = kProgramTable;
    *reinterpret_cast<int*>(program->all + 4) = kListenerTable;
}
void ReadBuild(Program* program) {
    constexpr int kNumberLetters = 8;
    char number[kNumberLetters + 1]{};
    Library_CopyLetters(number, g_build, kNumberLetters);
    program->buildNumber = Library_Number(number);
    if (program->buildNumber != 0) String_AssignC(&program->buildDate, g_build + kNumberLetters);
}
}  // namespace

Program* SexyApp_Construct(Program* program) {
    constexpr std::size_t kInternetSize = 0x57C;
    constexpr int kHasInternet = 0x11C;
    SexyAppBase_Construct(program);
    SetTables(program);
    for (Text* text : {&program->testSite, &program->unknown764, &program->unknown780, &program->unknown79C, &program->cameFrom, &program->buildDate, &program->userName, &program->nameInCode, &program->code}) String_ConstructEmpty(text);
    g_ownProgram = program;
    program->timesPlayed = program->timesStarted = 0;
    program->unknown860 = program->noLicence = program->unknown855 = false;
    program->unknown7B8 = 0;
    String_AssignC(&program->cameFrom, "ingame");
    program->noAdvert = program->unknown7DD = false;
    program->askedForVersionAt = 0;
    String_AssignC(&program->recordingStart, "popcap");
    {
        LocalText path([program](Text* t) { String_Concat(t, &program->recordingStart, ".dmo"); });
        String_AssignString(&program->recordingPath, &path);
    }
    String_AssignC(&program->maker, "PopCap");
    String_AssignC(&program->makerFolder, "PopCap Games");
    void* const room = NewBlock(kInternetSize);
    program->internet = room ? Internet_Construct(room) : nullptr;
    program->testLogin = nullptr;
    program->all[kHasInternet] = 0;
    ReadBuild(program);
    return program;
}
REPLACE(0x637CE0, 0, SexyApp_Construct, ecx)

void SexyApp_Destruct(Program* program) {
    constexpr int kDeleteInternet = 4;
    SetTables(program);
    Delete(program->testLogin);
    if (program->internet) CallVirtual<void*>(program->internet, kDeleteInternet, 1);
    for (Text* text : {&program->code, &program->nameInCode, &program->userName, &program->buildDate, &program->cameFrom, &program->unknown79C, &program->unknown780, &program->unknown764, &program->testSite}) String_Free(text);
    SexyAppBase_Destruct(program);
}
REPLACE_VOID(0x637FE0, 0, SexyApp_Destruct, ecx)

Program* SexyApp_Delete(Program* program, int flags) {
    constexpr int kAlsoFree = 1;
    SexyApp_Destruct(program);
    if (flags & kAlsoFree) FreeBlock(program);
    return program;
}
REPLACE(0x637FB0, 4, SexyApp_Delete, ecx, s0)
}  // namespace pvzre
