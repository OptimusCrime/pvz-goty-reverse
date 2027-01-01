// The messages Windows has sent, one after the other: written down in a recording and passed on to the windows of the game (re/framework_input.md).
#include "game_data.h"
#include "replay/seams.h"
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
void SexyAppBase_RehupFocus(Program* program);
void WidgetManager_RemapPointer(struct WidgetManager* manager, int* x, int* y);
struct WidgetManager; bool WidgetManager_MouseDown(WidgetManager* manager, int x, int y, int clicks);
struct WidgetManager; bool WidgetManager_MouseUp(WidgetManager* manager, int x, int y, int clicks);
struct WidgetManager; bool WidgetManager_MouseMove(WidgetManager* manager, int x, int y);
struct WidgetManager; bool WidgetManager_PointerLeft(WidgetManager* manager, int, int);
struct WidgetManager; void WidgetManager_MouseWheel(WidgetManager* manager, int turned);
struct WidgetManager; bool WidgetManager_KeyDown(WidgetManager* manager, int key);
struct WidgetManager; bool WidgetManager_KeyUp(WidgetManager* manager, int key);
struct WidgetManager; bool WidgetManager_KeyChar(WidgetManager* manager, char letter);
struct WidgetManager; void WidgetManager_RemapPointer(WidgetManager* manager, int* x, int* y);
namespace {
using Queue = Ring<WindowsMessage>;
ORIGINAL(0x5E5F10, void*, Queue_Remove, (Queue* queue, void* result, void* owner, RingNode<WindowsMessage>* node), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
inline bool Mouse_Down(WindowManager* windows, int x, int y, int button) { return Same<bool>(static_cast<bool (*)(WidgetManager*, int, int, int)>(pvzre::WidgetManager_MouseDown), windows, x, y, button); }
inline bool Mouse_Up(WindowManager* windows, int x, int y, int button) { return Same<bool>(static_cast<bool (*)(WidgetManager*, int, int, int)>(pvzre::WidgetManager_MouseUp), windows, x, y, button); }
inline bool Mouse_Move(WindowManager* windows, int x, int y) { return Same<bool>(static_cast<bool (*)(WidgetManager*, int, int)>(pvzre::WidgetManager_MouseMove), windows, x, y); }
inline bool Mouse_Leaves(WindowManager* windows, int x, int y) { return Same<bool>(static_cast<bool (*)(WidgetManager*, int, int)>(pvzre::WidgetManager_PointerLeft), windows, x, y); }
inline void Mouse_Wheel(WindowManager* windows, int steps) { return Same<void>(static_cast<void (*)(WidgetManager*, int)>(pvzre::WidgetManager_MouseWheel), windows, steps); }
inline bool Key_Down(WindowManager* windows, int key) { return Same<bool>(static_cast<bool (*)(WidgetManager*, int)>(pvzre::WidgetManager_KeyDown), windows, key); }
inline bool Key_Up(WindowManager* windows, int key) { return Same<bool>(static_cast<bool (*)(WidgetManager*, int)>(pvzre::WidgetManager_KeyUp), windows, key); }
inline bool Key_Letter(WindowManager* windows, char letter) { return Same<bool>(static_cast<bool (*)(WidgetManager*, char)>(pvzre::WidgetManager_KeyChar), windows, letter); }
inline void Mouse_IntoPicture(WindowManager* windows, int* x, int* y) { return Same<void>(static_cast<void (*)(WidgetManager*, int*, int*)>(pvzre::WidgetManager_RemapPointer), windows, x, y); }
constexpr int kReleaseEverything = 0x28, kColorsChanged = 0x70;  // in the table of the windows

enum Kind : std::uint32_t { kMoved = 3, kSized = 5, kClosed = 0x10, kColors = 0x15, kActivated = 0x1C, kScreenChanged = 0x7E, kKeyDown = 0x100, kKeyUp = 0x101, kLetter = 0x102, kKeyDownWithAlt = 0x104, kKeyUpWithAlt = 0x105, kTimer = 0x113,
    kMouseMove = 0x200, kLeftDown = 0x201, kLeftUp = 0x202, kLeftTwice = 0x203, kRightDown = 0x204, kRightUp = 0x205, kRightTwice = 0x206, kMiddleDown = 0x207, kMiddleUp = 0x208, kWheel = 0x20A };
int LowHalf(std::uint32_t value) { return static_cast<std::int16_t>(value); }
int HighHalf(std::uint32_t value) { return static_cast<std::int16_t>(value >> 16); }
int WheelSteps(const WindowsMessage& message) { return HighHalf(message.what) / 120; }

// Which button a message is about: 1 left, -1 right, 3 the middle one, 2 and -2 pressed twice; and its bit among those that are down.
struct Button { int number; bool down; int bit; };
Button ButtonOf(std::uint32_t kind) {
    switch (kind) {
        case kLeftDown: return {1, true, 1};
        case kLeftUp: return {1, false, 1};
        case kLeftTwice: return {2, true, 1};
        case kRightDown: return {-1, true, 2};
        case kRightUp: return {-1, false, 2};
        case kRightTwice: return {-2, true, 2};
        case kMiddleDown: return {3, true, 4};
        case kMiddleUp: return {3, false, 4};
        default: return {0, true, 0};
    }
}

// The long commands of a recording that only messages write.
enum Written : std::uint32_t { kWrittenMouse = 0, kWrittenActive, kWrittenMinimized, kWrittenKeyDown, kWrittenKeyUp, kWrittenLetter, kWrittenEnd, kWrittenInside, kWrittenOutside, kWrittenWheel = 0x15 };
Buffer* WriteLong(Program* program, Written what) {
    Record(program, static_cast<Recorded>(what));
    return &program->recording;
}
Buffer* WriteShort(Program* program, std::uint32_t what) {
    SexyAppBase_WriteDemoTiming(program);
    Buffer_WriteBits(&program->recording, 1, 1);
    Buffer_WriteBits(&program->recording, what, 1);
    return &program->recording;
}
void WriteMouse(Program* program, const WindowsMessage& message) {
    enum Short : std::uint32_t { kMouseBy, kButton };
    constexpr int kNear = 32;  // six bits with a sign
    const int x = LowHalf(message.place), y = HighHalf(message.place), right = x - program->mouseX, down = y - program->mouseY;
    if (std::abs(right) < kNear && std::abs(down) < kNear) {
        if (right != 0 || down != 0) {
            Buffer* const to = WriteShort(program, kMouseBy);
            Buffer_WriteBits(to, right, 6);
            Buffer_WriteBits(to, down, 6);
        }
    } else {
        Buffer* const to = WriteLong(program, kWrittenMouse);
        Buffer_WriteBits(to, x, 12);
        Buffer_WriteBits(to, y, 12);
    }
    const Button button = ButtonOf(message.kind);
    if (button.number != 0) {
        Buffer* const to = WriteShort(program, kButton);
        Buffer_WriteBits(to, button.down, 1);
        Buffer_WriteBits(to, button.number, 3);
    }
    program->mouseX = x;
    program->mouseY = y;
}
bool IsOurs(const Program* program, const WindowsMessage& message) { return message.window == program->window || message.window == program->otherWindow; }

void WriteDown(Program* program, const WindowsMessage& message) {
    constexpr int kKeyBits = 8;
    switch (message.kind) {
        case kActivated: if (message.window == program->window) Buffer_WriteBits(WriteLong(program, kWrittenActive), message.what != 0, 1); break;
        case kSized: Buffer_WriteBoolean(WriteLong(program, kWrittenMinimized), message.what == 1); break;
        case kWheel: Buffer_WriteBits(WriteLong(program, kWrittenWheel), WheelSteps(message), kKeyBits); break;
        case kKeyDown: case kKeyDownWithAlt: Buffer_WriteBits(WriteLong(program, kWrittenKeyDown), message.what, kKeyBits); break;
        case kKeyUp: case kKeyUpWithAlt: Buffer_WriteBits(WriteLong(program, kWrittenKeyUp), message.what, kKeyBits); break;
        case kLetter: {
            Buffer* const to = WriteLong(program, kWrittenLetter);
            Buffer_WriteBits(to, 0, 1);  // one byte
            Buffer_WriteBits(to, static_cast<std::int8_t>(message.what), kKeyBits);
            break;
        }
        case kClosed: if (IsOurs(program, message)) WriteLong(program, kWrittenEnd); break;
        default: if (message.kind >= kMouseMove && message.kind <= kMiddleUp) WriteMouse(program, message); break;
    }
    Buffer_GetLength(&program->recording);
}

const bool& g_ownDialog = GameVariable<const bool>(0x731D4E);  // a dialog of Windows of our own is open
bool Listens(const Program* program) { return !g_ownDialog && !program->crashed; }

void SetInside(Program* program, bool inside) {
    program->mouseInside = inside;
    CallVirtual<void>(program, slot::Cursor);
}
void OnActivated(Program* program, const WindowsMessage& message) {
    if (message.window != program->window || !Listens(program) || program->ended) return;
    SexyAppBase_RehupFocus(program);
    if (program->active && !program->windowed) CallVirtual<void>(program->windows, kReleaseEverything);
    if (program->opensPage && !program->active) CallVirtual<void>(program, slot::OpenPage, &program->page);
}
void OnMouse(Program* program, const WindowsMessage& message) {
    if (!Listens(program)) return;
    int x = LowHalf(message.place), y = HighHalf(message.place);
    Mouse_IntoPicture(program->windows, &x, &y);
    program->movedAt = program->timerAt;
    if (g_moveMouse) g_moveMouse(program->windows, x, y);
    else Mouse_Move(program->windows, x, y);
    if (!program->mouseInside) {
        if (program->records) WriteLong(program, kWrittenInside);
        SetInside(program, true);
    }
    const Button button = ButtonOf(message.kind);
    if (button.number == 0) return;
    if (button.down) {
        Call<void*>(kKeepMouse, message.window);
        Mouse_Down(program->windows, x, y, button.number);
    } else {
        if (!(program->windows->buttonsDown & ~button.bit)) Call<int>(kReleaseMouse);
        Mouse_Up(program->windows, x, y, button.number);
    }
}
void OnKeyDown(Program* program, const WindowsMessage& message) {
    constexpr std::uint32_t kEnter = 0x0D, kD = 0x44;
    constexpr int kControl = 0x11, kAlt = 0x12, kInBackground = 1;
    program->movedAt = program->timerAt;
    if (message.what == kEnter && message.kind == kKeyDownWithAlt && !program->onlyFullScreen && !program->onlyWindowed && program->altEnter) {
        CallVirtual<void>(program, slot::SwitchWindowed, !program->windowed);
        SexyAppBase_ReleaseAllKeys(program);
        return;
    }
    if (message.what == kD && program->windows && program->windows->keysDown[kControl] && program->windows->keysDown[kAlt]) {
        Call<int>(kPlayFile, "c:\\windows\\media\\Windows XP Menu Command.wav", 0, kInBackground);
        program->debugKeys = !program->debugKeys;
    }
    if (program->debugKeys && CallVirtual<bool>(program, slot::DebugKey, message.what)) return;
    Key_Down(program->windows, message.what);
}
void OnMoved(Program* program, const WindowsMessage& message) {
    enum Shown : int { kNormal = 1, kAsBefore = 5 };
    struct { std::uint32_t size, flags; int shown, small[2], large[2], place[4]; } where;
    if (message.window != program->window || !program->windowed) return;
    where.size = sizeof where;
    Call<int>(kWindowPlace, message.window, &where);
    if (where.shown != kAsBefore && where.shown != kNormal) return;
    program->x = where.place[0];
    program->y = where.place[1];
}
void OnSized(Program* program, const WindowsMessage& message) {
    constexpr std::uint32_t kMinimized = 1, kLargest = 2;
    const bool minimized = message.what == kMinimized;
    if (message.window == program->window && !program->ended && minimized != program->minimized) {
        program->minimized = minimized;
        if (minimized) {
            if (program->mutesInBack) CallVirtual<void>(program, slot::Mute, 1);
        } else {
            if (program->mutesInBack) CallVirtual<void>(program, slot::Unmute, 1);
            CallVirtual<void>(program->windows, kReleaseEverything);
        }
    }
    SexyAppBase_RehupFocus(program);
    if (message.what == kLargest) CallVirtual<void>(program, slot::SwitchWindowed, 0);
}

struct Point { int x, y; };
// Whether a page was opened, and whether the mouse has left the window without a message.
void OnTimer(Program* program, const WindowsMessage& message) {
    constexpr std::uint32_t kLate = 500, kQuiet = 5000, kAgain = 8000, kGivesUp = 12000;
    if (!Listens(program) || !program->running) return;
    const std::uint32_t now = Call<std::uint32_t>(kTickCount);
    if (now - program->timerAt > kLate) program->lateAt = now;
    program->timerAt = now;
    if (program->opensPage && now - program->lateAt > kQuiet) {
        if (now - program->pageAskedAt > kAgain && !program->active) CallVirtual<void>(program, slot::OpenPage, &program->page);
        else if (now - program->pageAskedAt > kGivesUp && program->active) CallVirtual<void>(program, slot::PageFailed, &program->page);
    }
    Point first{0, 0}, last, mouse;
    Call<int>(kClientToScreen, message.window, &first);
    last = {program->device->screenWidth, program->device->screenHeight};
    Call<int>(kClientToScreen, message.window, &last);
    Call<int>(kCursorPlace, &mouse);
    const bool inside = Call<void*>(kWindowAt, mouse.x, mouse.y) == message.window && mouse.x >= first.x && mouse.y >= first.y && mouse.x < last.x && mouse.y < last.y;
    if (program->mouseInside == inside) return;
    if (program->records && !program->ended) WriteLong(program, inside ? kWrittenInside : kWrittenOutside);
    if (!inside) {
        int x = mouse.x - first.x, y = mouse.y - first.y;
        Mouse_IntoPicture(program->windows, &x, &y);
        Mouse_Leaves(program->windows, x, y);
    }
    SetInside(program, inside);
}

void PassOn(Program* program, const WindowsMessage& message) {
    switch (message.kind) {
        case kMoved: OnMoved(program, message); break;
        case kSized: OnSized(program, message); break;
        case kColors: case kScreenChanged:
            CallVirtual<void>(program->windows, kColorsChanged);
            CallVirtual<void>(program->windows, kReleaseEverything);
            break;
        case kActivated: OnActivated(program, message); break;
        case kKeyDown: case kKeyDownWithAlt: OnKeyDown(program, message); break;
        case kKeyUp: case kKeyUpWithAlt:
            program->movedAt = program->timerAt;
            Key_Up(program->windows, message.what);
            break;
        case kLetter:
            program->movedAt = program->timerAt;
            Key_Letter(program->windows, static_cast<std::uint8_t>(message.what));
            break;
        case kTimer: OnTimer(program, message); break;
        case kWheel: Mouse_Wheel(program->windows, static_cast<std::int8_t>(WheelSteps(message))); break;
        default: if (message.kind >= kMouseMove && message.kind <= kMiddleUp) OnMouse(program, message); break;
    }
}
}  // namespace

// True while more messages are waiting.
bool SexyAppBase_ProcessMessage(Program* program, bool single) {
    Queue& queue = program->messages;
    while (queue.count > 0) {
        RingNode<WindowsMessage>* const first = queue.end->next;
        const WindowsMessage message = first->value;
        void* after[2];
        Queue_Remove(&queue, after, queue.owner, first);
        if (program->records && !program->ended) WriteDown(program, message);
        if (!program->replays) PassOn(program, message);
        if (message.kind == kClosed && IsOurs(program, message)) {
            program->replaysByHand = true;
            CallVirtual<void>(program, slot::End);
        }
        if (single) break;
    }
    return queue.count != 0;
}
REPLACE(0x5D9E70, 4, SexyAppBase_ProcessMessage, ecx, s0)
}  // namespace pvzre
