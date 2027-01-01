// When updates and pictures come, commands out of a recording, the pointer and the end of the program (re/framework_app.md).
#include <cmath>

#include "framework/tables/program_table.h"
#include "framework/tables/sound_tables.h"
#include "framework/tables/widget_tables.h"
#include "framework/app/recorded.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
bool Buffer_AtEnd(Buffer* buffer);
void SexyAppBase_CountTime(Program* program);
void SexyAppBase_ProcessSafeDeleteList(Program* program);
void SexyAppBase_RehupFocus(Program* program);
void SexyAppBase_RestoreResolution(Program* program);
void ImageLib_UnloadJ2KLibrary();
bool WidgetManager_MouseMove(WindowManager* windows, int x, int y);
struct WidgetManager; bool WidgetManager_MouseDown(WidgetManager* manager, int x, int y, int clicks);
struct WidgetManager; bool WidgetManager_MouseUp(WidgetManager* manager, int x, int y, int clicks);
struct WidgetManager; bool WidgetManager_MouseMove(WidgetManager* manager, int x, int y);
struct WidgetManager; bool WidgetManager_PointerLeft(WidgetManager* manager, int, int);
struct WidgetManager; void WidgetManager_MouseWheel(WidgetManager* manager, int turned);
struct WidgetManager; bool WidgetManager_KeyDown(WidgetManager* manager, int key);
struct WidgetManager; bool WidgetManager_KeyUp(WidgetManager* manager, int key);
struct WidgetManager; bool WidgetManager_KeyChar(WidgetManager* manager, char letter);
struct Program; bool SexyAppBase_ProcessMessage(Program* program, bool single);
namespace {
inline bool Mouse_Down(WindowManager* windows, int x, int y, int button) { return Same<bool>(WidgetManager_MouseDown, windows, x, y, button); }
inline bool Mouse_Up(WindowManager* windows, int x, int y, int button) { return Same<bool>(WidgetManager_MouseUp, windows, x, y, button); }
inline bool Mouse_Move(WindowManager* windows, int x, int y) { return Same<bool>(static_cast<bool (*)(WidgetManager*, int, int)>(pvzre::WidgetManager_MouseMove), windows, x, y); }
inline bool Mouse_Leaves(WindowManager* windows, int x, int y) { return Same<bool>(WidgetManager_PointerLeft, windows, x, y); }
inline void Mouse_Wheel(WindowManager* windows, int steps) { return Same<void>(WidgetManager_MouseWheel, windows, steps); }
inline bool Key_Down(WindowManager* windows, int key) { return Same<bool>(WidgetManager_KeyDown, windows, key); }
inline bool Key_Up(WindowManager* windows, int key) { return Same<bool>(WidgetManager_KeyUp, windows, key); }
inline bool Key_Letter(WindowManager* windows, char letter) { return Same<bool>(WidgetManager_KeyChar, windows, letter); }
inline bool Device_SetPointer(DrawDevice* device, void* picture) { return Same<bool>(graphics::DDInterface_SetCursorImage, device, picture); }
inline void Device_MovePointer(DrawDevice* device, int x, int y) { return Same<void>(graphics::DDInterface_SetCursorPosition, device, x, y); }
inline bool Program_ProcessMessage(Program* program, bool single) { return Same<bool>(SexyAppBase_ProcessMessage, program, single); }
struct Point { int x, y; };

std::uint32_t Now() { return Call<std::uint32_t>(kTime); }
void Sleep(int milliseconds) { Call<void>(kSleep, milliseconds); }
void Draw(Program* program) { CallVirtual(program, &ProgramTable::DrawDirtyStuff); }
bool UpdateOnce(Program* program) { return CallVirtual(program, &ProgramTable::UpdateFrames); }

// The updates left over from the part of one, then that part.
template <class Before> void MoreUpdates(Program* program, Real step, Before before) {
    program->part += step;
    program->part -= 1;
    SexyAppBase_ProcessSafeDeleteList(program);
    while (program->part >= 1) {
        recorded::SexyAppBase_ProcessDemo(program);
        before();
        if (!UpdateOnce(program)) break;
        SexyAppBase_ProcessSafeDeleteList(program);
        program->part -= 1;
    }
    CallVirtual(program, &ProgramTable::UpdateFramesF, static_cast<float>(step));
    SexyAppBase_ProcessSafeDeleteList(program);
}
bool Skips(const Program* program) { return program->updates < program->skipTo || program->skipsOn; }

// A recording is wound forward without sound; a picture each second. True when this pass is over.
bool SkipForward(Program* program, Real step) {
    constexpr std::uint32_t kSecond = 1000;
    if (!program->mutedForSkipping && !program->showsSkipping) {
        program->mutedForSkipping = true;
        CallVirtual(program, &ProgramTable::Mute, true);
    }
    std::uint32_t& flags = GameVariable<std::uint32_t>(0x7E4F30);
    std::uint32_t& shownAt = GameVariable<std::uint32_t>(0x7E4F2C);
    if (!(flags & 1)) {
        flags |= 1;
        shownAt = Call<std::uint32_t>(kTickCount);
    }
    while (Skips(program)) {
        SexyAppBase_ForgetLateTime(program, false);
        const int before = program->updates;
        if (UpdateOnce(program)) MoreUpdates(program, step, [] {});
        if (before == program->updates) return true;
        const std::uint32_t now = Call<std::uint32_t>(kTickCount);
        if (now - shownAt >= kSecond || program->showsSkipping) {
            program->showsSkipping = false;
            shownAt = Call<std::uint32_t>(kTickCount);
            Draw(program);
            return true;
        }
    }
    return false;
}
// Three seconds in a row with too few updates end the smooth way.
void WatchSpeed(Program* program, std::uint32_t now) {
    constexpr std::uint32_t kEnough = 800;
    constexpr int kTooOften = 3;
    if (program->replays || program->speed != 1.0) return;
    ++program->updatesOfSecond;
    if (static_cast<std::uint32_t>(program->updatesOfSecond) < static_cast<std::uint32_t>((program->stepTime + 999) / program->stepTime)) return;
    if (now - program->secondAt <= kEnough) {
        if (++program->slowSeconds >= kTooOften) program->tooSlow = true;
    } else program->slowSeconds = 0;
    program->secondAt = now;
    program->updatesOfSecond = 0;
}
}  // namespace

bool SexyAppBase_RunUpdates(Program* program, bool mayWait) {
    enum Step : int { kUpdate = 1, kUpdateMore = 2, kDone = 3 };
    if (program->endsSoon) CallVirtual(program, &ProgramTable::Shutdown);
    const bool followsScreen = !program->replays && program->smooth && !program->drawsAlways && !program->tooSlow && (!program->inWindow || (program->waitsForScreen && !program->noWaiting));
    Real time, step = 1;
    if (program->smooth) {
        time = 1000.0_r / program->refreshRate / program->speed;
        step = static_cast<float>(1000.0 / (program->stepTime * program->refreshRate));
    } else time = program->stepTime / program->speed;
    if (program->replays) {
        if (Skips(program) && SkipForward(program, step)) return true;
        if (program->mutedForSkipping) {
            program->mutedForSkipping = false;
            CallVirtual(program->soundOutput, &SoundManagerTable::StopAllSounds);
            CallVirtual(program, &ProgramTable::Unmute, true);
        }
    }
    if (!program->standsStill && program->speed > 0) {
        const std::uint32_t start = Now();
        int slept = 0;
        if (!followsScreen) SexyAppBase_CountTime(program);
        bool updated = false;
        if (program->step == kUpdate) {
            constexpr Real kMostUndrawn = 10, kNearly = 0.75;
            ++program->updatesUndrawn;
            if (program->updatesUndrawn < static_cast<int>(std::ceil(kMostUndrawn * program->speed)) || !program->loaded) {
                const bool due = followsScreen ? !program->wasUpdated || static_cast<int>(time * kNearly) <= program->late : time <= program->late;
                if (due) {
                    WatchSpeed(program, start);
                    if (UpdateOnce(program)) program->step = kUpdateMore;
                    program->wasUpdated = true;
                    updated = true;
                }
            }
        } else if (program->step == kUpdateMore) {
            constexpr Real kAllowance = static_cast<Real>(0.2f);
            program->step = kDone;
            MoreUpdates(program, step, [program] { ++program->updatesUndrawn; });
            if (followsScreen) {
                const Real left = program->late - time - kAllowance;
                program->late = left > 0 ? left : 0.0_r;
            } else program->late -= time;
            if (program->holdBack > 0) program->late = 0;
            updated = true;
        }
        if (!updated) {
            program->step = kDone;
            program->updatesUndrawn = 0;
            if (program->wasUpdated) Draw(program);
            else if (const int wait = static_cast<int>(time - program->late); wait > 0) {
                if (!mayWait) return false;
                ++program->sleeps;
                Sleep(wait);
                slept += wait;
            }
        }
        if (program->yields) {  // to the thread that loads: twice the time this pass took
            constexpr int kMostYielded = 250;
            const int passed = static_cast<int>(Now() - start) - slept, wait = passed * 2 - slept > kMostYielded ? kMostYielded : passed * 2 - slept;
            if (wait >= 0) {
                if (!mayWait) return false;
                Sleep(wait);
            }
        }
    }
    SexyAppBase_ProcessSafeDeleteList(program);
    return true;
}
REPLACE(0x5DCA10, 4, SexyAppBase_RunUpdates, ecx, s0)

// One round of the loop: the messages of Windows, or a pass of updates.
bool SexyAppBase_LoopStep(Program* program, bool* updated) {
    enum StepMode : int { kRuns, kOnce, kWaits };  // for looking at single updates
    constexpr int kMessages = 0, kUpdates = 1, kPassDone = 3;
    constexpr int kTakeAway = 1;
    if (updated) *updated = false;
    if (program->leavesLoop) return false;
    if (program->step == kPassDone) program->step = kMessages;
    ++program->depth;
    if (program->step == kMessages) {
        WindowsMessage given, *const message = &given;
        while (Call<int>(kPeek, message, 0, 0, 0, kTakeAway) && !program->ended) {
            Call<int>(kTranslate, message);
            Call<int>(kDispatch, message);
        }
        recorded::SexyAppBase_ProcessDemo(program);
        if (!Program_ProcessMessage(program, 1)) program->step = kUpdates;
    } else if (program->stepMode == kRuns) {
        const int before = program->updates;
        CallVirtual(program, &ProgramTable::RunUpdates, true);
        if (updated) *updated = program->updates != before;
    } else if (program->stepMode == kWaits) {
        Sleep(program->stepTime);
        program->step = kPassDone;
    } else {
        program->stepMode = kWaits;
        UpdateOnce(program);
        CallVirtual(program, &ProgramTable::UpdateFramesF, 1.0f);
        Draw(program);
    }
    --program->depth;
    return true;
}
REPLACE(0x5DD270, 4, SexyAppBase_LoopStep, ecx, s0)

namespace {
// What was written down in a long way; numbers as in the recording.
void TakeLong(Program* program) {
    enum Command : std::uint32_t { MouseTo, Active, Minimized, KeyDown, KeyUp, Letter, End, MouseInside, MouseLeft, LoadingEnded, Wheel = 0x15, Screen = 0x17 };
    constexpr int kPlaceBits = 12, kKeyBits = 8;
    Buffer* const from = &program->recording;
    WindowManager* const windows = program->windows;
    switch (static_cast<Command>(program->command)) {
        case MouseTo:
            program->mouseX = Buffer_ReadBits(from, kPlaceBits, false);
            program->mouseY = Buffer_ReadBits(from, kPlaceBits, false);
            Mouse_Move(program->windows, program->mouseX, program->mouseY);
            break;
        case Active:
            program->active = Buffer_ReadBits(from, 1, false) != 0;
            SexyAppBase_RehupFocus(program);
            if (program->active && !program->windowed) CallVirtual(program->windows, &ContainerTable::MarkAllDirty);
            if (program->opensPage && !program->active) CallVirtual(program, &ProgramTable::BrowserOpened, &program->page);
            break;
        case Minimized: {
            const bool minimized = Buffer_ReadBoolean(from);
            if (!program->ended && minimized != program->minimized) {
                program->minimized = minimized;
                if (minimized) CallVirtual(program, &ProgramTable::Mute, true);
                else {
                    CallVirtual(program, &ProgramTable::Unmute, true);
                    CallVirtual(program->windows, &ContainerTable::MarkAllDirty);
                }
            }
            SexyAppBase_RehupFocus(program);
            break;
        }
        case Wheel: Mouse_Wheel(windows, Buffer_ReadBits(from, kKeyBits, true)); break;
        case KeyDown: Key_Down(windows, Buffer_ReadBits(from, kKeyBits, false)); break;
        case KeyUp: Key_Up(windows, Buffer_ReadBits(from, kKeyBits, false)); break;
        case Letter: {
            const int bytes = Buffer_ReadBits(from, 1, false) + 1;
            Key_Letter(windows, static_cast<std::uint8_t>(Buffer_ReadBits(from, bytes * 8, false)));
            break;
        }
        case End: CallVirtual(program, &ProgramTable::Shutdown); break;
        case MouseInside:
            program->mouseInside = true;
            CallVirtual(program, &ProgramTable::UpdatePointer);
            break;
        case MouseLeft:
            Mouse_Leaves(windows, program->mouseX, program->mouseY);
            program->mouseInside = false;
            CallVirtual(program, &ProgramTable::UpdatePointer);
            break;
        case LoadingEnded: program->recordedLoaded = true; break;
        case Screen:
            program->windowed = Buffer_ReadBoolean(from);
            program->refreshRate = Buffer_ReadByte(from);
            break;
    }
}
}  // namespace
// All commands of the recording that belong to this update.
void SexyAppBase_ProcessDemo(Program* program) {
    enum Short : int { kMouseBy, kButton };
    if (!program->replays) return;
    Buffer* const from = &program->recording;
    while (!program->ended && program->updates == program->recordedUpdates && !Buffer_AtEnd(from)) {
        if (!recorded::SexyAppBase_PrepareDemoCommand(program, false)) continue;
        program->wantsCommand = true;
        if (!program->isShort) TakeLong(program);
        else if (program->command == kMouseBy) {
            const int x = Buffer_ReadBits(from, 6, true), y = Buffer_ReadBits(from, 6, true);
            program->mouseX += x;
            program->mouseY += y;
            Mouse_Move(program->windows, program->mouseX, program->mouseY);
        } else if (program->command == kButton) {
            const bool down = Buffer_ReadBits(from, 1, false) != 0;
            const int button = Buffer_ReadBits(from, 3, true);
            (down ? Mouse_Down : Mouse_Up)(program->windows, program->mouseX, program->mouseY, button);
        }
    }
}
REPLACE_VOID(0x5D8AA0, 0, SexyAppBase_ProcessDemo, ecx)

namespace {
constexpr int kArrow = 0x7F00, kText = 0x7F01, kWait = 0x7F02, kDownRight = 0x7F82, kUpRight = 0x7F83, kSideways = 0x7F84, kUpDown = 0x7F85, kAllWays = 0x7F86, kNo = 0x7F88;
void* WindowsCursor(int number) { return Call<void*>(kLoadCursor, 0, number); }
void SetWindowsCursor(void* cursor) { Call<void*>(kSetCursor, cursor); }
enum class Cursor : int { Pointer, Hand, Dragging, Text, Forbidden, AllWays, UpRight, UpDown, DownRight, Sideways, Wait, Custom, None };

void* CursorOf(const Program* program) {
    switch (static_cast<Cursor>(program->cursor)) {
        case Cursor::Hand: return program->handCursor;
        case Cursor::Text: return WindowsCursor(kText);
        case Cursor::Dragging: return program->dragCursor;
        case Cursor::Forbidden: return WindowsCursor(kNo);
        case Cursor::AllWays: return WindowsCursor(kAllWays);
        case Cursor::UpRight: return WindowsCursor(kUpRight);
        case Cursor::UpDown: return WindowsCursor(kUpDown);
        case Cursor::DownRight: return WindowsCursor(kDownRight);
        case Cursor::Sideways: return WindowsCursor(kSideways);
        case Cursor::Wait: return WindowsCursor(kWait);
        case Cursor::Custom: case Cursor::None: return nullptr;
        default: return WindowsCursor(kArrow);
    }
}
void ShowPicture(Program* program, void* picture) {
    if (Device_SetPointer(program->device, picture)) program->cursorDrawn = true;
}
}  // namespace
// The pointer of Windows, or a picture of our own in its place.
void SexyAppBase_EnforceCursor(Program* program) {
    if (!program->device) return;
    bool byWindows = true;
    if (program->crashed || !program->mouseInside) {
        SetWindowsCursor(WindowsCursor(kArrow));
        ShowPicture(program, nullptr);
    } else if (!program->cursorPictures[program->cursor] || (!program->replays && !program->ownCursors && program->cursor != static_cast<int>(Cursor::None))) {
        SetWindowsCursor(program->forcedCursor ? program->forcedCursor : CursorOf(program));
        ShowPicture(program, nullptr);
    } else {
        ShowPicture(program, program->cursorPictures[program->cursor]);
        if (program->replays) {
            Point first{0, 0}, last, mouse;
            Call<int>(kClientToScreen, program->window, &first);
            last = {program->width, program->height};
            Call<int>(kClientToScreen, program->window, &last);
            Call<int>(kCursorPlace, &mouse);
            const bool inside = mouse.x >= first.x && mouse.y >= first.y && mouse.x < last.x && mouse.y < last.y;
            SetWindowsCursor(WindowsCursor(inside ? kNo : kArrow));
        } else SetWindowsCursor(nullptr);
        byWindows = false;
    }
    if (byWindows != program->cursorShown) program->cursorShown = byWindows;
}
REPLACE_VOID(0x5DC400, 0, SexyAppBase_EnforceCursor, ecx)

// The picture at the pointer follows the mouse between two pictures of the game, too.
void SexyAppBase_PointerThread(Program* program) {
    constexpr int kAboveNormal = 1, kPause = 10;
    constexpr std::uint32_t kLeftForPicture = 5;
    Call<int>(kSetThreadPriority, Call<void*>(kCurrentThread), kAboveNormal);
    Point shown{0, 0};
    int pictures = 0;
    while (!program->ended) {
        Point mouse;
        if (program->replays) mouse = {program->mouseX, program->mouseY};
        else {
            Call<int>(kCursorPlace, &mouse);
            Call<int>(kScreenToClient, program->window, &mouse);
        }
        if (pictures != program->pictureCount) shown = {program->device->cursor.x, program->device->cursor.y};
        if (mouse.x != shown.x || mouse.y != shown.y) {
            const std::uint32_t now = Now();
            if (!GameVariable<const bool>(0x731CF4) && now - program->pictureAt > program->device->millisecondsPerFrame + kLeftForPicture) {
                Device_MovePointer(program->device, mouse.x, mouse.y);
                shown = mouse;
            } else {
                program->device->nextCursor.x = mouse.x;
                program->device->nextCursor.y = mouse.y;
            }
        }
        Sleep(kPause);
    }
    program->cursorThread = false;
}
REPLACE_VOID(0x5DC030, 0, SexyAppBase_PointerThread, ecx)
void SexyAppBase_CursorThreadProc(Program* program) {
    Call<int>(kStartObjects, 0);
    SexyAppBase_PointerThread(program);
}
REPLACE_VOID(0x5DC190, 0, SexyAppBase_CursorThreadProc, s0)

// From another thread it only asks for the end.
void SexyAppBase_ShutDown(Program* program) {
    constexpr int kBackToDesktop = 0x4C;  // place in the table of a DirectDraw surface
    if (program->thread != 0 && Call<std::uint32_t>(kThreadId) != program->thread) {
        program->endsSoon = true;
        return;
    }
    if (program->ended) return;
    program->leavesLoop = true;
    program->ended = true;
    CallVirtual(program, &ProgramTable::ShutdownHook);
    if (program->replays) {
        CallVirtual(program, &ProgramTable::SetMusicVolume, program->musicBefore);
        CallVirtual(program, &ProgramTable::SetSfxVolume, program->soundBefore);
    }
    while (program->cursorThread) Sleep(10);
    if (program->musicOutput) CallVirtual(program->musicOutput, &MusicTable::StopAllMusic);
    if (!program->inWindow && program->device && program->device->oldDirectDraw) CallLibrary<int>(*static_cast<void**>(program->device->oldDirectDraw), kBackToDesktop, program->device->oldDirectDraw);
    if (program->window) Call<int>(kShowWindow, program->window, 0);
    SexyAppBase_RestoreResolution(program);
    if (program->registryRead) CallVirtual(program, &ProgramTable::WriteRegistry);
    ImageLib_UnloadJ2KLibrary();
}
REPLACE_VOID(0x5D4520, 0, SexyAppBase_ShutDown, ecx)
void SexyAppBase_CrashHappened(Program* program) {
    CallVirtual(program, &ProgramTable::SetMusicVolume, 0.0);
    Call<int>(kShowWindow, program->window, 0);
    program->crashed = true;
    CallVirtual(program, &ProgramTable::UpdatePointer);
}
REPLACE_VOID(0x5D4000, 0, SexyAppBase_CrashHappened, ecx)
void SexyAppBase_HandleGameAlreadyRunning(Program* program) {
    constexpr std::uint32_t kToAllWindows = 0xFFFF;
    if (!program->onlyOne) return;
    if (program->alreadyRunning) Call<int>(kPost, kToAllWindows, program->alreadyRunning, 0, 0);
    SexyAppBase_ExitProgram(program, 0);
}
REPLACE_VOID(0x5E01F0, 0, SexyAppBase_HandleGameAlreadyRunning, ecx)
bool SexyAppBase_ChangeFolderHook(Program*, void*) { return false; }
REPLACE(0x5DF110, 4, SexyAppBase_ChangeFolderHook, ecx, s0)
bool SexyAppBase_WindowMessageHook(Program*, void*, int, int, int, int*) { return false; }
REPLACE(0x5E1960, 20, SexyAppBase_WindowMessageHook, ecx, s0, s1, s2, s3, s4)
}  // namespace pvzre
