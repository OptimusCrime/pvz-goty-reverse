// Time, updates, the loops around them, focus and the end of the program (re/framework_app.md).
#include <bit>
#include "framework/tables/program_table.h"
#include "framework/tables/sound_tables.h"
#include "game_data.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"

namespace pvzre {
int SexyAppBase_EnumWindowsForMove(std::uint32_t window, int putsBack);
using namespace misc;
using namespace windows;
struct WidgetManager; bool WidgetManager_UpdateFrame(WidgetManager* manager);
struct WidgetManager; bool WidgetManager_UpdateFrameF(WidgetManager* manager, float part);
struct WidgetManager; void WidgetManager_GotFocus(WidgetManager* manager);
struct WidgetManager; void WidgetManager_LostFocus(WidgetManager* manager);
struct WidgetManager; void WidgetManager_ReleaseAll(WidgetManager* manager);
void SexyAppBase_LoadingThreadStart(Program* program);
void SexyAppBase_CursorThreadProc(Program* program);

namespace {
inline bool WindowManager_Update(WindowManager* windows) { return Same<bool>(WidgetManager_UpdateFrame, windows); }
inline void WindowManager_UpdateSmooth(WindowManager* windows, float part) { return Same<void>(WidgetManager_UpdateFrameF, windows, part); }
inline void WindowManager_GotFocus(WindowManager* windows) { return Same<void>(WidgetManager_GotFocus, windows); }
inline void WindowManager_LostFocus(WindowManager* windows) { return Same<void>(WidgetManager_LostFocus, windows); }
inline void WindowManager_ReleaseAll(WindowManager* windows) { return Same<void>(WidgetManager_ReleaseAll, windows); }
const bool& g_halted = GameVariable<const bool>(0x731CCB);  // while a recording is played: P
const std::uintptr_t kPlacesOfWindows = CALLBACK_OF(0x5CD2B0, SexyAppBase_EnumWindowsForMove);
struct WindowPlace { std::uint32_t size = sizeof(WindowPlace), flags, shown, rest[8]; };
constexpr std::uint32_t kIsMinimized = 2;
constexpr int kNormal = 1, kRestore = 9;
void SetPriority(int priority) { Call<int>(kSetThreadPriority, Call<void*>(kCurrentThread), priority); }
}  // namespace

void SexyAppBase_ForgetLateTime(Program* program, bool alsoHoldBack) {
    constexpr int kHeldBack = 1000;
    program->lastTime = Call<std::uint32_t>(kTime);
    program->late = 0;
    if (alsoHoldBack) program->holdBack = kHeldBack;
}
REPLACE_VOID(0x5CD4C0, 4, SexyAppBase_ForgetLateTime, ecx, s0)
// What went by since the last pass, for the updates; 200 ms are the most.
void SexyAppBase_CountTime(Program* program) {
    constexpr Real kMost = 200;
    const std::uint32_t now = Call<std::uint32_t>(kTime);
    if (program->lastTime != 0) {
        const int passed = static_cast<int>(now - program->lastTime);
        const Real late = passed + program->late;
        program->late = late < kMost ? late : kMost;
        if (program->holdBack > 0) program->holdBack = program->holdBack - passed > 0 ? program->holdBack - passed : 0;
    }
    program->lastTime = now;
}
REPLACE_VOID(0x5DC950, 0, SexyAppBase_CountTime, ecx)
void SexyAppBase_Update(Program* program) {
    ++program->updates;
    if (!program->minimized && WindowManager_Update(program->windows)) ++program->changed;
    CallVirtual(program->musicOutput, &MusicTable::Update);
    SexyAppBase_CleanSharedImages(program);
}
REPLACE_VOID(0x5D4720, 0, SexyAppBase_Update, ecx)
void SexyAppBase_UpdateFramesF(Program* program, float part) {
    if (program->smooth && !program->minimized) WindowManager_UpdateSmooth(program->windows, part);
}
REPLACE_VOID(0x5D47A0, 4, SexyAppBase_UpdateFramesF, ecx, s0)
// One update. In a recording the end of the loading comes when it came then.
bool SexyAppBase_UpdateFrames(Program* program) {
    if (g_halted) return false;
    const auto endLoading = [program] {
        SetPriority(0);
        program->loaded = true;
        program->yields = false;
        CallVirtual(program, &ProgramTable::LoadingCompleted);
    };
    if (program->replays) {
        if (program->loadingEnded && !program->loaded && program->recordedLoaded) endLoading();
        if (program->loaded != program->recordedLoaded || program->updates == program->recordedUpdates) return false;
        CallVirtual(program, &ProgramTable::UpdateFrame);
        return true;
    }
    if (program->loadingEnded && !program->loaded) {
        endLoading();
        if (program->records) Record(program, Recorded::LoadingEnded);
    }
    CallVirtual(program, &ProgramTable::UpdateFrame);
    return true;
}
REPLACE(0x5D47E0, 0, SexyAppBase_UpdateFrames, ecx)

// Until the program ends; what is left out of a loop inside another is only that one.
void SexyAppBase_RunMessages(Program* program) {
    while (!program->ended) {
        if (program->leavesLoop) program->leavesLoop = false;
        CallVirtual(program, &ProgramTable::Loop);
    }
}
REPLACE_VOID(0x5DD220, 0, SexyAppBase_RunMessages, ecx)
bool SexyAppBase_UpdateApp(Program* program) {
    for (;;) {
        bool updated;
        if (!CallVirtual(program, &ProgramTable::UpdateStep, &updated)) return false;
        if (updated) return true;
    }
}
REPLACE(0x5DD410, 0, SexyAppBase_UpdateApp, ecx)

void SexyAppBase_RehupFocus(Program* program) {
    const bool focused = program->active && !program->minimized;
    if (focused == program->focused) return;
    program->focused = focused;
    if (focused) {
        if (program->mutesInBack) CallVirtual(program, &ProgramTable::Unmute, true);
        WindowManager_GotFocus(program->windows);
        CallVirtual(program, &ProgramTable::GotFocus);
        return;
    }
    if (program->mutesInBack) CallVirtual(program, &ProgramTable::Mute, true);
    WindowManager_LostFocus(program->windows);
    CallVirtual(program, &ProgramTable::PauseOnFocusLoss);
    Call<int>(kReleaseMouse);
    WindowManager_ReleaseAll(program->windows);
}
REPLACE_VOID(0x5D8760, 0, SexyAppBase_RehupFocus, ecx)
void SexyAppBase_ReleaseAllKeys(Program* program) {
    if (program->windows)
        for (bool& down : program->windows->keys) down = false;
    program->controlDown = program->altDown = false;
}
REPLACE_VOID(0x5D8870, 0, SexyAppBase_ReleaseAllKeys, ecx)
// Another start of the game asks this one to come to the front, or who has the window.
void SexyAppBase_HandleNotifyGameMessage(Program* program, int what, std::uint32_t message) {
    constexpr int kToTheFront = 0, kWhoIsThere = 1;
    if (what == kToTheFront) {
        if (!Call<int>(kWindowEnabled, program->window)) return;
        WindowPlace place;
        Call<int>(kWindowPlace, program->window, &place);
        if (place.shown == kIsMinimized) Call<int>(kShowWindow, program->window, kRestore);
        Call<int>(kToFront, program->window);
        Call<int>(kActivate, program->window);
    } else if (what == kWhoIsThere) {
        constexpr std::uint32_t kToAll = 0xFFFF;
        Call<int>(kPost, kToAll, message, program->window, -1);
    }
}
REPLACE_VOID(0x5D86C0, 8, SexyAppBase_HandleNotifyGameMessage, ecx, s0, s1)

void SexyAppBase_RestoreResolution(Program* program) {
    if (!program->changedScreen) return;
    Call<int>(kAllWindows, kPlacesOfWindows, 0);
    Call<int>(kScreenSettings, nullptr, 0);
    Call<int>(kAllWindows, kPlacesOfWindows, 1);
    program->changedScreen = false;
}
REPLACE_VOID(0x5D46B0, 0, SexyAppBase_RestoreResolution, ecx)
void SexyAppBase_ExitProgram(Program* program, int code) {
    SexyAppBase_RestoreResolution(program);
    Library_Exit(code);
}
REPLACE_VOID(0x5D4700, 4, SexyAppBase_ExitProgram, ecx, s0)
bool SexyAppBase_MayRestoreWindow(Program* program) { return !program->windowDisabled; }
REPLACE(0x5CD520, 0, SexyAppBase_MayRestoreWindow, ecx)
bool SexyAppBase_IsAltKeyUsed(Program*, int key) {
    constexpr int kEnter = 13;
    const int small = Library_ToLower(key);
    return small == kEnter || small == 'r';
}
REPLACE(0x5D9A40, 4, SexyAppBase_IsAltKeyUsed, ecx, s0)
bool SexyAppBase_DebugKeyDownAsync(Program*, int, bool, bool) { return false; }
REPLACE(0x5D9E60, 12, SexyAppBase_DebugKeyDownAsync, ecx, s0, s1, s2)
Text* SexyAppBase_GetCrashText(Program*, Text* result) { return String_FromC(result, ""); }
REPLACE(0x5DB280, 4, SexyAppBase_GetCrashText, ecx, s0)

// Loading goes on in a thread of its own while the title is shown.
void SexyAppBase_LoadingThreadStart(Program* program) {
    CallVirtual(program, &ProgramTable::LoadingThread);
    char words[0x100];
    Library_PrintNumber(words, GameText(0x6FEC58), Call<std::uint32_t>(kTickCount) - program->startedAt);
    Call<void>(kDebugText, words);
    program->loadingEnded = true;
}
REPLACE_VOID(0x5DBF70, 0, SexyAppBase_LoadingThreadStart, s0)
void SexyAppBase_StartLoadingThread(Program* program) {
    if (program->loadingStarted) return;
    program->yields = true;
    SetPriority(1);
    program->loadingStarted = true;
    Library_StartThread(reinterpret_cast<void*>(PLACE_OF(0x5DBF70, SexyAppBase_LoadingThreadStart)), 0, program);
}
REPLACE_VOID(0x5DBFE0, 0, SexyAppBase_StartLoadingThread, ecx)
void SexyAppBase_StartCursorThread(Program* program) {
    if (program->cursorThread) return;
    program->cursorThread = true;
    SetPriority(1);
    Library_StartThread(reinterpret_cast<void*>(PLACE_OF(0x5DC190, SexyAppBase_CursorThreadProc)), 0, program);
}
REPLACE_VOID(0x5DC1B0, 0, SexyAppBase_StartCursorThread, ecx)
void SexyAppBase_WaitForLoadingThread(Program* program) {
    constexpr int kPause = 20;
    while (const_cast<volatile bool&>(program->loadingStarted) && !const_cast<volatile bool&>(program->loadingEnded)) Call<void>(kSleep, kPause);
}
REPLACE_VOID(0x5CEAB0, 0, SexyAppBase_WaitForLoadingThread, ecx)
Real SexyAppBase_GetLoadingThreadProgress(Program* program) {
    if (program->loaded) return 1;
    if (!program->loadingStarted || program->loadingSteps == 0) return 0;
    const Real part = static_cast<Real>(program->loadingDone) / program->loadingSteps;
    return part < 1 ? part : 1.0_r;
}
REPLACE(0x5D1EA0, 0, SexyAppBase_GetLoadingThreadProgress, ecx)

void SexyAppBase_URLOpenFailed(Program* program, const Text*) { program->opensPage = false; }
REPLACE_VOID(0x5CE820, 4, SexyAppBase_URLOpenFailed, ecx, s0)
void SexyAppBase_URLOpenSucceeded(Program* program, const Text*) {
    program->opensPage = false;
    if (program->endsWithPage) CallVirtual(program, &ProgramTable::Shutdown);
}
REPLACE_VOID(0x5CE840, 4, SexyAppBase_URLOpenSucceeded, ecx, s0)
bool SexyAppBase_OpenURL(Program* program, const Text* page, bool ends) {
    constexpr int kFailures = 32;
    if (program->opensPage && Equal(*page, Letters(program->page))) return true;
    program->endsWithPage = ends;
    program->opensPage = true;
    String_AssignString(&program->page, page);
    program->pageAskedAt = Call<std::uint32_t>(kTickCount);
    if (Call<int>(kShellOpen, nullptr, "open", Letters(*page), nullptr, nullptr, kNormal) > kFailures) return true;
    CallVirtual(program, &ProgramTable::OpenBrowser, page);
    return false;
}
REPLACE(0x5CE880, 8, SexyAppBase_OpenURL, ecx, s0, s1)

void SexyAppBase_CopyToClipboard(Program* program, const Text* text) {
    constexpr std::uint32_t kShared = 0x2002;
    constexpr int kPlain = 1, kDos = 7, kWide = 13, kLanguage = 16, kStrict = 1;
    if (program->replays || !Call<int>(kOpenClipboard, program->window)) return;
    Call<int>(kEmptyClipboard);
    void* room = Call<void*>(kNewRoom, kShared, Length(*text) + 1);
    char* const letters = Call<char*>(kLockRoom, room);
    for (int i = 0; (letters[i] = Letters(*text)[i]) != 0;) ++i;
    Call<int>(kUnlockRoom, room);
    for (const int kind : {kPlain, kDos, kLanguage}) Call<void*>(kSetClipboard, kind, room);
    const int count = Call<int>(kToWide, 0, kStrict, Letters(*text), Length(*text), nullptr, 0);
    room = Call<void*>(kNewRoom, kShared, 2 * count + 2);
    char16_t* const wide = Call<char16_t*>(kLockRoom, room);
    Call<int>(kToWide, 0, kStrict, Letters(*text), Length(*text), wide, count);
    wide[count] = 0;
    Call<int>(kUnlockRoom, room);
    Call<void*>(kSetClipboard, kWide, room);
    Call<int>(kCloseClipboard);
}
REPLACE_VOID(0x5E0240, 4, SexyAppBase_CopyToClipboard, ecx, s0)
Text* SexyAppBase_GetClipboard(Program* program, Text* result) {
    constexpr int kPlain = 1;
    LocalText text;
    if (!program->replays && Call<int>(kOpenClipboard, program->window)) {
        if (void* const room = Call<void*>(kFromClipboard, kPlain)) {
            if (const char* const letters = Call<const char*>(kLockRoom, room)) {
                String_AssignC(&text, letters);
                Call<int>(kUnlockRoom, room);
            }
        }
        Call<int>(kCloseClipboard);
    }
    SexyAppBase_DemoSyncString(program, &text);
    return String_Copy(result, &text);
}
REPLACE(0x5E0380, 4, SexyAppBase_GetClipboard, ecx, s0)
}  // namespace pvzre
