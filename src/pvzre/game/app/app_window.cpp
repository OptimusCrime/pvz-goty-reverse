// The program and Windows: its pointer, pages in the browser, and loading a group of resources while the title moves on (re/data_details.md, re/resources.md).
#include "game_data.h"
#include "framework/misc/text_print.h"
#include "game/app/app_originals.h"

namespace pvzre {  // written elsewhere
namespace definitions { struct ResourceManager; bool Resources_LoadGroupByName(ResourceManager* manager, const char* group); }
namespace definitions { struct ResourceManager; bool Pictures_LoadNext(ResourceManager* manager); }
}  // namespace pvzre

namespace pvzre {
struct ResourceManager;
struct Program; struct Text; void SexyAppBase_URLOpenFailed(Program* program, const Text*);
inline void SexyAppBase_URLOpenFailed(App* app, const Text* page) { return Same<void>(static_cast<void (*)(Program*, const Text*)>(pvzre::SexyAppBase_URLOpenFailed), app, page); }
struct Program; struct Text; bool SexyAppBase_OpenURL(Program* program, const Text* page, bool ends);
inline bool SexyAppBase_OpenURL(App* app, const Text* page, bool ends) { return Same<bool>(static_cast<bool (*)(Program*, const Text*, bool)>(pvzre::SexyAppBase_OpenURL), app, page, ends); }
struct Program; struct Text; void SexyAppBase_CopyToClipboard(Program* program, const Text* text);
inline void SexyAppBase_CopyToClipboard(App* app, const Text* text) { return Same<void>(static_cast<void (*)(Program*, const Text*)>(pvzre::SexyAppBase_CopyToClipboard), app, text); }
inline bool Pictures_LoadNext(ResourceManager* manager) { return Same<bool>(static_cast<bool (*)(definitions::ResourceManager*)>(pvzre::definitions::Pictures_LoadNext), manager); }
bool ResourceManager_HadError(ResourceManager* manager);
int ResourceManager_CountAll(ResourceManager* manager, const Text* group);
inline bool Resources_LoadGroupByName(ResourceManager* manager, const char* group) { return Same<bool>(static_cast<bool (*)(definitions::ResourceManager*, const char*)>(pvzre::definitions::Resources_LoadGroupByName), manager, group); }
// The page's address goes over as the whole text object, not its letters.

namespace {
constexpr int kBrowserNotice = 11, kAlways = 1, kNoButton = 0, kOneButton = 4;
constexpr int kAsk = 0x120, kEndDialog = 0x134, kDrawMarked = 0x16C, kResourceError = 0x1AC, kStartGroup = 0x38;  // places in the tables of functions
constexpr int kClosed = 0x365, kMouseInWindow = 0x53C, kPlaying = 0x364, kOwnPointer = 0x41C, kPointerKind = 0x510, kPointers = 0x514;
constexpr int kLoadingFailed = 0x56D, kProgress = 0x57C, kResources = 0x734, kStops = 0x954;

enum class Pointer : int { Arrow = 0, Hand = 1, Dragging = 2, Words = 3, Forbidden = 4, SizeAll = 5, SizeRising = 6, SizeUpDown = 7, SizeFalling = 8, SizeSideways = 9, Wait = 10, None = 11, Own = 12 };
// Windows' own pointers, by its numbers.
enum WindowsPointer : int {
    kWindowsArrow = 0x7F00, kWindowsWords = 0x7F01, kWindowsWait = 0x7F02, kWindowsFalling = 0x7F82, kWindowsRising = 0x7F83, kWindowsSideways = 0x7F84, kWindowsUpDown = 0x7F85, kWindowsAll = 0x7F86,
    kWindowsForbidden = 0x7F88
};
constexpr int kGamesArrow = 0x68;  // in the program's own resources
enum WindowsFunction : std::uintptr_t { kModule = 0x6D5074, kLoadPointer = 0x6D52A0, kSetPointer = 0x6D53D8 };

template <class Result, class... Arguments> Result Windows(WindowsFunction function, Arguments... arguments) { return CallLibrary<Result>(reinterpret_cast<void*>(function), 0, arguments...); }
void* Load(int number, void* from = nullptr) { return Windows<void*>(kLoadPointer, from, number); }
void* PointerFor(App* app) {
    if (FieldAt<bool>(app, kPlaying) || !FieldAt<bool>(app, kMouseInWindow)) return Load(kWindowsArrow);
    if (void* const own = FieldAt<void*>(app, kOwnPointer)) return own;
    const auto kind = FieldAt<Pointer>(app, kPointerKind);
    switch (kind) {
    case Pointer::Arrow: return Load(kGamesArrow, Windows<void*>(kModule, 0));
    case Pointer::Hand: case Pointer::Dragging: return FieldAt<void*>(app, kPointers + 4 * static_cast<int>(kind));
    case Pointer::Words: return Load(kWindowsWords);
    case Pointer::Forbidden: return Load(kWindowsForbidden);
    case Pointer::SizeAll: return Load(kWindowsAll);
    case Pointer::SizeRising: return Load(kWindowsRising);
    case Pointer::SizeUpDown: return Load(kWindowsUpDown);
    case Pointer::SizeFalling: return Load(kWindowsFalling);
    case Pointer::SizeSideways: return Load(kWindowsSideways);
    case Pointer::Wait: return Load(kWindowsWait);
    case Pointer::None: case Pointer::Own: return nullptr;
    }
    return Load(kWindowsArrow);
}
void Notice(App* app, const char* headingName, const Text& words, const char* footName, int buttons) {
    const OwnText foot(footName), heading(headingName);
    CallVirtual<void*>(app, kAsk, kBrowserNotice, kAlways, static_cast<const Text*>(&heading), &words, static_cast<const Text*>(&foot), buttons);
}
}  // namespace

void GameApp_UpdatePointer(App* app) { Windows<void*>(kSetPointer, PointerFor(app)); }
REPLACE_VOID(0x45B1F0, 0, GameApp_UpdatePointer, ecx)

// When the browser did not open: the address can be pasted into it by hand.
void GameApp_OpenBrowser(App* app, const Text* page) {
    SexyAppBase_URLOpenFailed(app, page);
    CallVirtual<bool>(app, kEndDialog, kBrowserNotice);
    SexyAppBase_CopyToClipboard(app, page);
    MadeText words;
    {
        MadeText pattern;
        Text_Translate(&pattern, "[OPEN_URL]");
        const int* const whole = reinterpret_cast<const int*>(page);
        Text_Format(&words, Letters(&pattern), whole[0], whole[1], whole[2], whole[3], whole[4], whole[5], whole[6]);
    }
    Notice(app, "[OPEN_BROWSER]", words, "[DIALOG_BUTTON_OK]", kOneButton);
}
REPLACE_VOID(0x458110, 4, GameApp_OpenBrowser, ecx, s0)

// The notice is drawn at once, before the browser comes up.
bool GameApp_ShowOpeningBrowser(App* app, const Text* page, bool ends) {
    {
        const OwnText words("[OPENING_BROWSER]");
        Notice(app, "[OPENING_BROWSER]", words, "", kNoButton);
    }
    CallVirtual<void>(app, kDrawMarked);
    return SexyAppBase_OpenURL(app, page, ends);
}
REPLACE(0x4582B0, 8, GameApp_ShowOpeningBrowser, ecx, s0, s1)

// Runs in the loading thread. For each thing loaded the title's bar gets so many steps; closing the game ends it.
void App_LoadGroupWithProgress(App* app, const char* group, int step) {
    const auto resources = [app] { return FieldAt<ResourceManager*>(app, kResources); };
    const auto closed = [app] { return FieldAt<volatile bool>(app, kClosed); };
    const auto stops = [app] { return FieldAt<volatile bool>(app, kStops); };
    {
        const OwnText name(group);
        CallVirtual<void>(resources(), kStartGroup, static_cast<const Text*>(&name));
    }
    while (!closed() && !stops() && !FieldAt<volatile bool>(app, kLoadingFailed) && Pictures_LoadNext(FieldAt<ResourceManager*>(g_newRecordsApp, kResources))) FieldAt<int>(app, kProgress) += step;
    if (closed() || stops()) return;
    if (!ResourceManager_HadError(resources()) && Resources_LoadGroupByName(resources(), group)) {
        const OwnText name(group);
        ResourceManager_CountAll(resources(), &name);  // for a line in a log that is gone
        return;
    }
    CallVirtual<void>(app, kResourceError, 0);
    FieldAt<bool>(app, kLoadingFailed) = true;
}
REPLACE_VOID(0x4578F0, 8, App_LoadGroupWithProgress, edi, s0, s1)
}  // namespace pvzre
