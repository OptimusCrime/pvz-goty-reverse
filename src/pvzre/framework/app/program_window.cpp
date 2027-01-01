// What Windows calls for every message: most are kept for the next update, some are answered at once (re/framework_input.md).
#include <algorithm>

#include "framework/tables/program_table.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"

namespace pvzre {
using namespace misc;
using namespace windows;
bool SexyAppBase_ScreenSaverMessage(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t where, int* answer);
void SexyAppBase_ToggleMusicMute();
int SexyAppBase_ShowMarkerList();
int SexyAppBase_ShowJumpToTime();
namespace {
inline void Queue_Add(Ring<WindowsMessage>* queue, const WindowsMessage* message) { return Same<void>(containers::MessageList_AddLast, queue, message); }
inline void Device_MakeDrawSurface(DrawDevice* device, int width, int height) { return Same<void>(graphics::DDInterface_MakeDrawSurface, device, width, height); }

enum Kind : std::uint32_t { kDestroyed = 2, kSized = 5, kEnabled = 0xA, kPaint = 0xF, kClose = 0x10, kOpens = 0x13, kEraseBack = 0x14, kColors = 0x15, kWindowsEnds = 0x16, kActivated = 0x1C, kSetsCursor = 0x20, kScreenChanged = 0x7E, kFramePressed = 0xA1,
    kKeyDown = 0x100, kKeyUp = 0x101, kLetter = 0x102, kKeyDownWithAlt = 0x104, kKeyUpWithAlt = 0x105, kLetterWithAlt = 0x106, kCommand = 0x112, kTimer = 0x113, kMouseFirst = 0x200, kMouseLast = 0x208, kWheel = 0x20A, kSizing = 0x214, kPower = 0x218 };
constexpr std::uint32_t kKeyControl = 0x11, kKeyAlt = 0x12, kKeyF4 = 0x73;
constexpr int kOwnerOfWindow = -21;  // the program is kept with the window

struct Rectangle { int left, top, right, bottom; };
Rectangle ClientRectangle(void* window) {
    Rectangle r;
    Call<int>(kClientArea, window, &r);
    return r;
}

// Keys that steer a recording while it plays.
void SteerRecording(Program* program, std::uintptr_t letter) {
    constexpr Real kFaster = 1.5;
    const auto toBeforeEnd = [program](int milliseconds) { program->skipTo = program->recordedLength - milliseconds / program->stepTime; };
    switch (letter) {
        case '+': program->speed *= kFaster; break;
        case '-': program->speed /= kFaster; break;
        case '=': program->speed = 1.0; break;
        case 'P': case 'p':
            program->standsStill = !program->standsStill;
            program->lastTime = Call<std::uint32_t>(kTime);
            program->late = 0.0;
            break;
        case 'N': case 'n':
            program->skipTo = program->updates + 1;
            program->showsSkipping = true;
            break;
        case 'M': case 'm': program->skipsOn = true; break;
        case 'L': case 'l': SexyAppBase_ShowMarkerList(); break;
        case 'J': case 'j': SexyAppBase_ShowJumpToTime(); break;
        case 'S': case 's': SexyAppBase_ToggleMusicMute(); break;
        case '4': toBeforeEnd(120000); break;
        case '5': toBeforeEnd(90000); break;
        case '6': toBeforeEnd(60000); break;
        case '7': toBeforeEnd(30000); break;
        case '8': toBeforeEnd(10000); break;
        case '9': toBeforeEnd(5000); break;
        case '0': program->skipTo = program->recordedLength; break;
        default: break;
    }
}

// Nothing after a close, one timer in a row, one change of the colours or the screen in the whole queue.
bool IsWanted(Program* program, std::uint32_t kind) {
    const Ring<WindowsMessage>& queue = program->messages;
    if (queue.count == 0) return true;
    const std::uint32_t last = queue.end->before->value.kind;
    if (last == kClose || (kind == kTimer && last == kTimer)) return false;
    if (kind != kColors && kind != kScreenChanged) return true;
    for (const RingNode<WindowsMessage>* node = queue.end->next; node != queue.end; node = node->next)
        if (node->value.kind == kColors || node->value.kind == kScreenChanged) return false;
    return true;
}

// The window keeps its shape while its edge is drawn, and stays on the screen.
void KeepShape(Program* program, void* window, Rectangle* wanted) {
    enum Measure : int { kScreenWidth, kScreenHeight };
    Rectangle outer;
    Call<int>(kWindowArea, window, &outer);
    Rectangle inner = ClientRectangle(window);
    const Shape& shape = program->shape;
    inner.right += (wanted->right - outer.right) - (wanted->left - outer.left);
    inner.bottom += (wanted->bottom - outer.bottom) - (wanted->top - outer.top);
    int width = std::max(inner.right, inner.bottom * shape.across / shape.down);
    if (width >= Call<int>(kMeasure, kScreenWidth)) width = Call<int>(kMeasure, kScreenWidth);
    int height = width * shape.down / shape.across;
    if (height > Call<int>(kMeasure, kScreenHeight)) {
        height = Call<int>(kMeasure, kScreenHeight);
        width = height * shape.across / shape.down;
    }
    wanted->right += width - inner.right;
    wanted->bottom += height - inner.bottom;
}

void SizeChanged(Program* program, void* window, std::uintptr_t how) {
    enum How : std::uint32_t { kRestored, kMinimized };
    program->drawsNoMore = how == kMinimized;
    if (how != kRestored || !program->keepsShape) return;
    const Rectangle inner = ClientRectangle(window);
    Device_MakeDrawSurface(program->device, inner.right, inner.bottom);
    program->windows->window = program->device->shown;
    Call<int>(kPaintAgain, window, 0, 0);
}

// Messages kept for the next update; true if the message is answered with zero already.
bool Keep(Program* program, void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t where) {
    const bool pressed = kind == kKeyDown || kind == kKeyDownWithAlt;
    if (pressed || kind == kKeyUp || kind == kKeyUpWithAlt) {
        if (what == kKeyControl) program->controlDown = pressed;
        if (what == kKeyAlt) program->altDown = pressed;
    }
    if (pressed && CallVirtual(program, &ProgramTable::DebugKeyDownAsync, what, program->controlDown, program->altDown)) return true;
    if (program->replays) {
        if (kind == kLetter) SteerRecording(program, what);
        else if (kind == kKeyDown) CallVirtual(program, &ProgramTable::DebugKey, what);
    }
    if (IsWanted(program, kind)) {
        WindowsMessage message;
        message.window = window;
        message.kind = kind;
        message.what = what;
        message.place = where;
        Queue_Add(&program->messages, &message);
    }
    switch (kind) {
        case kSizing:
            if (program->keepsShape) KeepShape(program, window, reinterpret_cast<Rectangle*>(where));
            return false;
        case kSized: SizeChanged(program, window, what); return false;
        case kKeyDownWithAlt: return what != kKeyF4;
        case kClose: CallVirtual<void>(program, &ProgramTable::CloseAsked); return true;
        default: return false;
    }
}

bool IsKept(std::uint32_t kind) {
    switch (kind) {
        case 3: case kSized: case kClose: case kColors: case kActivated: case kScreenChanged: case kKeyDown: case kKeyUp: case kLetter: case kKeyDownWithAlt: case kKeyUpWithAlt: case kTimer: case kWheel: case kSizing: return true;
        default: return kind >= kMouseFirst && kind <= kMouseLast;
    }
}

struct MessageAnswer { bool given; int value; };
constexpr MessageAnswer kGoOn{false, 0}, kZero{true, 0}, kOne{true, 1};

// The screen saver and the screen's rest wait until all is loaded.
MessageAnswer SystemCommand(const Program* program, std::uintptr_t what) {
    constexpr std::uint32_t kCommandBits = 0xFFF0, kScreenRests = 0xF170, kSaverStarts = 0xF140;
    if ((what & kCommandBits) == kScreenRests) {
        GameVariable<std::uint32_t>(0x731CFC) = Call<std::uint32_t>(kTickCount);
        if (program && !(program->screenMayRest && program->loaded)) return kZero;
    }
    if ((what & kCommandBits) == kSaverStarts && program && !(program->loaded && program->inWindow)) return kZero;
    return kGoOn;
}

MessageAnswer AnswerAtOnce(Program* program, void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t where) {
    switch (kind) {
        case kDestroyed: {
            char words[0x100];
            Library_PrintAddress(words, GameText(0x6FEA34), window);
            Call<void>(kDebugText, words);
            return kGoOn;
        }
        case kEnabled:
            if (program) program->windowDisabled = what == 0;
            return kGoOn;
        case kOpens: return program && !CallVirtual(program, &ProgramTable::MayRestoreWindow) ? kZero : kGoOn;
        case kLetterWithAlt: return program && CallVirtual(program, &ProgramTable::IsAltKeyUsed, what) ? kZero : kGoOn;
        case kFramePressed: {
            if (!program) return kGoOn;
            const int answer = Call<int>(kUsual, window, kind, what, where);
            SexyAppBase_ForgetLateTime(program, false);
            return {true, answer};
        }
        case kCommand: return SystemCommand(program, what);
        case kPower: {
            constexpr std::uint32_t kMayStandby = 1, kMaySleep = 0;
            constexpr int kRefused = 0x424D5144;
            const bool asks = what == kMayStandby || what == kMaySleep;
            return asks && program && !(program->screenMayRest && program->loaded && program->inWindow) ? MessageAnswer{true, kRefused} : kGoOn;
        }
        case kSetsCursor:
            if (!program->crashed) CallVirtual(program, &ProgramTable::UpdatePointer);
            return kOne;
        case kEraseBack: return kOne;
        case kWindowsEnds: CallVirtual(program, &ProgramTable::Shutdown); return kGoOn;
        case kPaint: {
            const bool noPainting = GameVariable<const bool>(0x731D4E);
            if (!program->initialized || noPainting || program->crashed) return kGoOn;
            alignas(void*) char paint[sizeof(void*) == 8 ? 0x48 : 0x40];  // what Windows tells of the painting
            ClientRectangle(window);
            Call<void*>(kBeginPaint, window, paint);
            if (program->running) CallVirtual(program, &ProgramTable::Redraw, nullptr);
            Call<int>(kEndPaint, window, paint);
            return kZero;
        }
        default: return kGoOn;
    }
}
}  // namespace

int SexyAppBase_WindowProc(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t where) {
    int answer;
    if (TheProgram() && SexyAppBase_IsScreenSaver(TheProgram()) && SexyAppBase_ScreenSaverMessage(window, kind, what, where, &answer)) return answer;
    Program* const program = Call<Program*>(kWindowValue, window, kOwnerOfWindow);
    if (program) {
        answer = 0;
        if (CallVirtual(program, &ProgramTable::HandleCopyData, window, kind, what, where, &answer)) return answer;
    }
    if (IsKept(kind)) {
        if (kind == kActivated && program && !program->replays && window == program->window) program->active = what != 0;
        if (program && !program->boxOpen && Keep(program, window, kind, what, where)) return 0;
    } else if (const MessageAnswer given = AnswerAtOnce(program, window, kind, what, where); given.given) {
        return given.value;
    }
    if (program && kind == program->alreadyRunning && window == program->window) {
        CallVirtual(program, &ProgramTable::HandleNotifyGameMessage, what, where);
        return 0;
    }
    return Call<int>(TheProgram()->wideWindows ? kUsualWide : kUsual, window, kind, what, where);
}
REPLACE(0x5D78C0, 16, SexyAppBase_WindowProc, s0, s1, s2, s3)
}  // namespace pvzre
