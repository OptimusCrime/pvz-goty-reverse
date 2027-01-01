// Where the game begins: Steam, the app, the folder with the files, its three steps of life and its end (re/startup.md).
#include "game_data.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"
#include "game/app/app_originals.h"

namespace pvzre {
using namespace misc;
bool File_Exists(const Text* path, bool* maybeIsFolder);
App* GameApp_Construct(App* app);

namespace {
constexpr std::uint32_t kServiceStart = 0x6D547C, kServiceClient = 0x6D5490;  // of Steam
constexpr int kSetWarnings = 0x54, kStep1Prepare = 0xC4, kStep2Run = 0xC0, kStep3End = 0xA8, kDeleteApp = 0x44;  // places in the tables of functions
constexpr int kFolderOfFiles = 0x98;
constexpr std::size_t kAppSize = 0xA18;
constexpr int kNoWindow = 0, kPlainBox = 0;
constexpr GameTextAt kNoServiceHeading{0x6F9530};
constexpr GameTextAt kNoServiceWords{0x6F953C};
constexpr const char* kResourceList = "properties\\resources.xml";
constexpr const char* kResourceListAbove = "..\\properties\\resources.xml";

// Tables and functions of the game that the framework and the texts find here.
void HandOverTables() {
    constexpr std::uint32_t kTextMarks = 0x72CB48;
    constexpr int kTextMarkCount = 12;
    const auto set = [](std::uint32_t place, std::uint32_t value) { GameVariable<std::uint32_t>(place) = value; };
    set(0x723ACC, kTextMarks);
    set(0x7254D0, kTextMarkCount);
    set(0x725970, 0x45B9C0);  // App_DescribeState
    set(0x725974, 0x4534A0);  // App_WantsToClose
    set(0x725978, 0x4534C0);  // App_RakeTestSwitch
    set(0x731C88, 0x47C7D0);  // Resources_LoadGroupByName
}
bool IsThere(const LocalText& path) { return File_Exists(&path, nullptr); }
}  // namespace

void __cdecl IgnoreWarning(int, const char*) {}  // what is left of a log

// Without Steam it only says so and goes on. Slips of the original: the app is used before it is known to be there, and the program's answer to Windows is whatever the last call left.
int Game_Main(void*, void*, char*, int) {
    if (windows::Call<bool>(kServiceStart)) {
        g_serviceRuns = true;
        CallVirtual<void>(windows::Call<void*>(kServiceClient), kSetWarnings, PLACE_OF(0x523660, IgnoreWarning));
    } else windows::Call<int>(windows::kMessageBox, kNoWindow, kNoServiceWords.Letters(), kNoServiceHeading.Letters(), kPlainBox);
    HandOverTables();
    g_app = GameApp_Construct(static_cast<App*>(Library_New(kAppSize)));
    const bool isAbove = !IsThere(LocalText(kResourceList)) && IsThere(LocalText(kResourceListAbove));
    String_AssignC(reinterpret_cast<Text*>(reinterpret_cast<char*>(g_app) + kFolderOfFiles), isAbove ? ".." : ".");
    CallVirtual<void>(g_app, kStep1Prepare);
    CallVirtual<void>(g_app, kStep2Run);
    const int left = CallVirtual<int>(g_app, kStep3End);
    return g_app ? CallVirtual<int>(g_app, kDeleteApp, 1) : left;
}
REPLACE(0x4534F0, 16, Game_Main, s0, s1, s2, s3)
}  // namespace pvzre
