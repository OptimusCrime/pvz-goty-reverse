// The program as a screen saver: anything the player does ends it, after the password of old versions of Windows (re/framework_app.md).
#include "layout.h"
#include "game_data.h"
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
namespace {
struct Point { int x, y; };
struct Saver {
    bool started; int moves; Point pointer; bool asking; int (PVZRE_SYSTEM_CALL* checkPassword)(void* window);
};
static_assert(In32Bits(sizeof(Saver) == 0x18 && offsetof(Saver, asking) == 0x10));
Saver& TheSaver() { return GameVariable<Saver>(0x7E3EA0); }
constexpr int kSaverRuns = 0x61;  // tells Windows whether the key for the task list works

enum Kind : std::uint32_t { kCreated = 1, kActivated = 6, kClose = 0x10, kProgramActivated = 0x1C, kFrameActivated = 0x86, kKeyDown = 0x100, kKeyDownWithAlt = 0x104, kCommand = 0x112, kMouseMove = 0x200, kLeftDown = 0x201, kRightDown = 0x204, kMiddleDown = 0x207 };

void LoadPassword() {
    struct { std::uint32_t size, major, minor, build, platform; char words[128]; } version;
    static_assert(sizeof version == 0x94);
    constexpr std::uint32_t kWindows9x = 1, kCurrentUser = 0x80000001;
    version.size = sizeof version;
    Call<int>(kVersion, &version);
    void* key;
    if (version.platform != kWindows9x || Call<int>(kRegistryOpenOld, kCurrentUser, "Control Panel\\Desktop", &key) != 0) return;
    int uses = 0, kind;
    std::uint32_t length = sizeof uses;
    if (Call<int>(kRegistryRead, key, "ScreenSaveUsePassword", 0, &kind, &uses, &length) == 0 && uses != 0) {
        if (void* const library = Call<void*>(kLoadLibrary, "PASSWORD.CPL")) {
            int before;
            TheSaver().checkPassword = Call<int (PVZRE_SYSTEM_CALL*)(void*)>(kFunctionOfLibrary, library, "VerifyScreenSavePwd");
            Call<int>(kSystemValue, kSaverRuns, 1, &before, 0);
        }
    }
    Call<int>(kRegistryClose, key);
}

void Start() {
    Saver& saver = TheSaver();
    if (saver.started) return;
    saver.started = true;
    Point pointer;
    Call<int>(kCursorPlace, &pointer);
    saver.pointer = pointer;
    LoadPassword();
}

bool IsSaverCommand(std::uintptr_t what) {
    constexpr std::uint32_t kCommandBits = 0xFFF0, kNextWindow = 0xF040, kWindowBefore = 0xF050, kCloseWindow = 0xF060, kSaverStarts = 0xF140;
    const std::uint32_t command = what & kCommandBits;
    return command == kNextWindow || command == kWindowBefore || command == kCloseWindow || command == kSaverStarts;
}

bool MovedOften(std::uintptr_t where) {
    constexpr int kMovesToEnd = 4;
    Saver& saver = TheSaver();
    const Point now{static_cast<int>(where & 0xFFFF), static_cast<int>(where >> 16)};
    if (now.x != saver.pointer.x || now.y != saver.pointer.y) {
        saver.pointer = now;
        ++saver.moves;
    }
    return saver.moves >= kMovesToEnd;
}

// The screen has just gone to rest: that sends messages of its own.
bool ComesFromRest(std::uint32_t kind) {
    constexpr std::uint32_t kAWhile = 1000;
    if (Call<std::uint32_t>(kTickCount) - GameVariable<const std::uint32_t>(0x731CFC) >= kAWhile) return false;
    return kind == kProgramActivated || kind == kActivated || kind == kClose || kind == kFrameActivated || kind == kMouseMove;
}

bool AskPassword(void* window) {
    constexpr int kFlipToWindows = 0x28;
    Saver& saver = TheSaver();
    Program* const program = TheProgram();
    if (program->device && program->device->oldDirectDraw) {
        CallLibrary<int>(*static_cast<void**>(program->device->oldDirectDraw), kFlipToWindows, program->device->oldDirectDraw);
        program->boxOpen = true;
    }
    saver.asking = true;
    const bool right = saver.checkPassword(window) != 0;
    saver.asking = false;
    if (TheProgram()) {
        TheProgram()->boxOpen = false;
        SexyAppBase_ForgetLateTime(TheProgram(), false);
    }
    if (!right) {
        Point pointer;
        Call<int>(kCursorPlace, &pointer);
        saver.pointer = pointer;
        saver.moves = 0;
        return false;
    }
    int before;
    Call<int>(kSystemValue, kSaverRuns, 0, &before, 0);
    Call<int>(kFreeLibrary, nullptr);  // the original has forgotten which library it was
    saver.checkPassword = nullptr;
    return true;
}
}  // namespace

// True when the message is answered here.
bool SexyAppBase_ScreenSaverMessage(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t where, int* answer) {
    Saver& saver = TheSaver();
    if (saver.asking) return false;
    switch (kind) {
        case kCreated: Start(); return false;
        case kCommand:
            if (!IsSaverCommand(what)) return false;
            *answer = 0;
            return true;
        case kMouseMove:
            if (MovedOften(where)) break;
            *answer = 0;
            return true;
        case kActivated: case kProgramActivated: case kFrameActivated:
            if (what != 0) return false;
            break;
        case kClose: case kKeyDown: case kKeyDownWithAlt: case kLeftDown: case kRightDown: case kMiddleDown: break;
        default: return false;
    }
    const Program* const program = TheProgram();
    if ((program && program->window != window) || ComesFromRest(kind)) return false;
    if (saver.checkPassword && program && program->initialized && !AskPassword(window)) return false;
    saver.asking = true;
    Call<int>(kPost, window, kClose, 0, 0);
    return false;
}
REPLACE(0x5D72C0, 0, SexyAppBase_ScreenSaverMessage, s0, s1, s2, s3, s4)
}  // namespace pvzre
