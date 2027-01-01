// Where the game begins: Steam, the app, the folder with the files, its three steps of life and its end (re/startup.md).
#include "framework/tables/program_table.h"
#include "game_data.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"
#include "game/app/app_originals.h"

namespace pvzre {
Text* App_DescribeState(Text* result);
bool App_WantsToClose(void* unused);
bool App_RakeTestSwitch(void* unused);
struct ResourceManager;
namespace definitions { bool Resources_LoadGroupByName(ResourceManager* manager, const char* group); }
using namespace misc;
bool File_Exists(const Text* path, bool* maybeIsFolder);
App* GameApp_Construct(App* app);

namespace {
constexpr std::uint32_t kServiceStart = 0x6D547C, kServiceClient = 0x6D5490;  // of Steam
constexpr int kSetWarnings = 0x54;  // places in the tables of functions
constexpr int kNoWindow = 0, kPlainBox = 0;
constexpr GameTextAt kNoServiceHeading{0x6F9530};
constexpr GameTextAt kNoServiceWords{0x6F953C};
constexpr const char* kResourceList = "properties\\resources.xml";
constexpr const char* kResourceListAbove = "..\\properties\\resources.xml";

// Tables and functions of the game that the framework and the texts find here.
void HandOverTables() {
    constexpr std::uint32_t kTextMarks = 0x72CB48;
    constexpr int kTextMarkCount = 12;
    const auto set = [](std::uint32_t place, std::uintptr_t value) { GameVariable<std::uintptr_t>(place) = value; };
    GameVariable<void*>(0x723ACC) = GameAddress(kTextMarks);
    GameVariable<int>(0x7254D0) = kTextMarkCount;
    set(0x725970, PLACE_OF(0x45B9C0, App_DescribeState));
    set(0x725974, PLACE_OF(0x4534A0, App_WantsToClose));
    set(0x725978, PLACE_OF(0x4534C0, App_RakeTestSwitch));
    set(0x731C88, PLACE_OF(0x47C7D0, definitions::Resources_LoadGroupByName));
}
bool IsThere(const LocalText& path) { return File_Exists(&path, nullptr); }
}  // namespace

void __cdecl IgnoreWarning(int, const char*) {}  // what is left of a log

// Without Steam it only says so and goes on. Slips of the original: the app is used before it is known to be there, and the program's answer to Windows is whatever the last call left.
int Game_Main(void*, void*, char*, int) {
    if (windows::Call<bool>(kServiceStart)) {
        g_serviceRuns = true;
        CallForeign<void>(windows::Call<void*>(kServiceClient), kSetWarnings, PLACE_OF(0x523660, IgnoreWarning));
    } else windows::Call<int>(windows::kMessageBox, kNoWindow, kNoServiceWords.Letters(), kNoServiceHeading.Letters(), kPlainBox);
    HandOverTables();
    g_app = GameApp_Construct(static_cast<App*>(Library_New(sizeof(App))));
    const bool isAbove = !IsThere(LocalText(kResourceList)) && IsThere(LocalText(kResourceListAbove));
    String_AssignC(&g_app->folder, isAbove ? ".." : ".");
    CallVirtual(g_app, &ProgramTable::Init);
    CallVirtual(g_app, &ProgramTable::Start);
    CallVirtual(g_app, &ProgramTable::Shutdown);
    return g_app ? static_cast<int>(reinterpret_cast<std::intptr_t>(CallVirtual(g_app, &ProgramTable::Delete, 1))) : 0;
}
REPLACE(0x4534F0, 16, Game_Main, s0, s1, s2, s3)
}  // namespace pvzre
