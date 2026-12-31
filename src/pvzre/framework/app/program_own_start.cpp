// What the maker's own kind of program adds to the start and to the settings; what belongs to the licence is only handed on (re/framework_base.md).
#include "framework/app/program_shared.h"
#include "framework/library.h"

namespace pvzre {
using namespace misc;
using namespace windows;
WideText* String_ToWideForward(WideText* result, const Text* text);
void ImageLib_SetJ2KText(const Text* text);
void SexyAppBase_Init(Program* program);
bool SexyAppBase_LoadProperties(Program* program, const Text* path, bool needed, bool checksSignature);
bool SexyAppBase_GetBoolean(Program* program, const Text* name, bool otherwise);
void SexyAppBase_WriteRegistry(Program* program);
bool SexyAppBase_RegistryWriteInteger(Program* program, const Text* name, int value);
void SexyAppBase_CommandLineArgument(Program* program, const Text* name, const Text* value);
void SexyAppBase_URLOpenSucceeded(Program* program, const Text* page);
void SexyAppBase_Update(Program* program);
namespace {
ORIGINAL(0x605240, void, Debug_Words, (const char* pattern, const char* words), STACK(1) STACK(0))
ORIGINAL(0x605240, void, Debug_Number, (const char* pattern, int number), STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x4465A0, void, WideString_Assign, (WideText* text, const WideText* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x5FDC20, void, Internet_LoadAdverts, (void* internet), REG(ecx, 0))
ORIGINAL(0x5FF3E0, void, Internet_UpdateAdverts, (void* internet), REG(ecx, 0))
ORIGINAL(0x607E40, void*, TestLogin_Construct, (void* room, Program* program), STACK(1) REG(ecx, 0))
ORIGINAL(0x638460, void, Licence_Keep, (Program* program, Text name, Text code, int timesPlayed, int timesStarted), STACK(16) STACK(15) STACK(14) STACK(13) STACK(12) STACK(11) STACK(10) STACK(9) STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
}  // namespace

// Sentences for the window that shows a crash; the long English ones stay in the original's data.
void SexyApp_Init(Program* program) {
    struct Sentence { const char* name; std::uint32_t usual, place; };
    constexpr Sentence kSentences[] = {{"UNEXPECTED_ERROR", 0x7031B8, 0x7E2DAC}, {"PLEASE_HELP", 0x7032A0, 0x7E386C}, {"FAILED_CONNECT_POPCAP", 0x701550, 0x7E2D90}};
    constexpr std::uint32_t kPictureLibraryText = 0x703420, kSite = 0x7E37C4;
    for (const Sentence& sentence : kSentences) {
        LocalText usual(reinterpret_cast<const char*>(sentence.usual)), name(sentence.name);
        LocalText text([&](Text* t) { SexyAppBase_GetString(program, t, &name, &usual); });
        LocalWideText wide([&text](WideText* t) { String_ToWideForward(t, &text); });
        WideString_Assign(reinterpret_cast<WideText*>(sentence.place), &wide);
    }
    String_AssignC(reinterpret_cast<Text*>(kSite), "www.popcap.com");
    Debug_Words("Product: %s\r\n", Letters(program->product));
    Debug_Number("BuildNum: %d\r\n", program->buildNumber);
    Debug_Words("BuildDate: %s\r\n", Letters(program->buildDate));
    {
        LocalText text(reinterpret_cast<const char*>(kPictureLibraryText));
        ImageLib_SetJ2KText(&text);
    }
    SexyAppBase_Init(program);
    if (SexyAppBase_IsScreenSaver(program)) program->noAdvert = true;
    ++program->timesStarted;
}
REPLACE_VOID(0x63BA60, 0, SexyApp_Init, ecx)

// The file of whoever sells the game may change its name, title and whether it starts in a window.
void SexyApp_InitProperties(Program* program) {
    constexpr std::size_t kTestLoginSize = 0x264;
    const bool checksSignature = !SexyAppBase_IsScreenSaver(program);
    {
        LocalText path("properties\\partner.xml");
        SexyAppBase_LoadProperties(program, &path, false, checksSignature);
    }
    bool noLicence;
    {
        LocalText name("NoReg");
        noLicence = SexyAppBase_GetBoolean(program, &name, false);
    }
    if (noLicence) program->noLicence = program->unknown855 = true;
    {
        LocalText name("ProdName"), product([program](Text* t) { String_CopyForPath(t, &program->product); });
        LocalText given([&](Text* t) { SexyAppBase_GetString(program, t, &name, &product); }), copy([&given](Text* t) { String_CopyForPath(t, &given); });
        String_AssignString(&program->product, &copy);
    }
    {
        LocalText name("DefaultWindowed");
        program->windowed = SexyAppBase_GetBoolean(program, &name, program->windowed);
    }
    LocalText title([program](Text* t) {
        LocalText usual(""), name("Title");
        SexyAppBase_GetString(program, t, &name, &usual);
    });
    if (title.size > 0) {
        LocalText version([program](Text* t) { String_CopyForPath(t, &program->version); }), start([&title](Text* t) { String_Concat(t, &title, " "); }), whole([&](Text* t) { String_ConcatText(t, &start, &version); });
        String_AssignString(&program->title, &whole);
    }
    Internet_LoadAdverts(program->internet);
    void* const room = Library_New(kTestLoginSize);
    program->testLogin = room ? TestLogin_Construct(room, program) : nullptr;
}
REPLACE_VOID(0x63B640, 0, SexyApp_InitProperties, ecx)

void SexyApp_WriteToRegistry(Program* program) {
    SexyAppBase_WriteRegistry(program);
    {
        LocalText name("LastVerCheckQueryTime");
        SexyAppBase_RegistryWriteInteger(program, &name, program->askedForVersionAt);
    }
    if (program->nameInCode.size == 0 && program->userName.size > 0 && program->code.size > 0) String_AssignString(&program->nameInCode, &program->userName);
    const GivenText code(&program->code), name(&program->nameInCode);
    Licence_Keep(program, name, code, program->timesPlayed, program->timesStarted);
}
REPLACE_VOID(0x6395C0, 0, SexyApp_WriteToRegistry, ecx)

namespace {
// Name, version, number and day of the build in a window of their own; then the program ends.
void ShowVersion(Program* program) {
    constexpr int kInformation = 0x40;
    constexpr const char* kNewLine = "\r\n";
    const LocalText words([&](Text* result) {
        LocalText number([&](Text* t) { Text_FormatNumber(t, "%d", program->buildNumber); }), build([&](Text* t) { String_CopyForPath(t, &number); });
        LocalText product([&](Text* t) { String_ConcatCText(t, "Product: ", &program->product); }), line1([&](Text* t) { String_Concat(t, &product, kNewLine); });
        LocalText toVersion([&](Text* t) { String_Concat(t, &line1, "Version: "); }), version([&](Text* t) { String_ConcatText(t, &toVersion, &program->version); }), line2([&](Text* t) { String_Concat(t, &version, kNewLine); });
        LocalText toBuild([&](Text* t) { String_Concat(t, &line2, "Build Num: "); }), withBuild([&](Text* t) { String_ConcatText(t, &toBuild, &build); }), line3([&](Text* t) { String_Concat(t, &withBuild, kNewLine); });
        LocalText toDate([&](Text* t) { String_Concat(t, &line3, "Build Date: "); });
        String_ConcatText(result, &toDate, &program->buildDate);
    });
    Call<int>(kMessageBox, 0, Letters(words), "Version Info", kInformation);
    SexyAppBase_ExitProgram(program, 0);
}
}  // namespace
void SexyApp_CommandLineArgument(Program* program, const Text* name, const Text* value) {
    if (Equal(*name, "-version")) ShowVersion(program);
    else if (Equal(*name, "-betasite")) String_AssignC(&program->testSite, Letters(*value));
    else SexyAppBase_CommandLineArgument(program, name, value);
}
REPLACE_VOID(0x63AB80, 8, SexyApp_CommandLineArgument, ecx, s0, s1)

void SexyApp_URLOpenSucceeded(Program* program, const Text* page) {
    SexyAppBase_URLOpenSucceeded(program, page);
    if (program->endsWithPage) program->noAdvert = true;
}
REPLACE_VOID(0x63A610, 4, SexyApp_URLOpenSucceeded, ecx, s0)

void SexyApp_UpdateFrames(Program* program) {
    SexyAppBase_Update(program);
    Internet_UpdateAdverts(program->internet);
}
REPLACE_VOID(0x63BE00, 0, SexyApp_UpdateFrames, ecx)
}  // namespace pvzre
