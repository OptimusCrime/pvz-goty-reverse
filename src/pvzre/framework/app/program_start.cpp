// The program from its first picture to its last, the choice of the music library, and the keys for those who made it (re/framework_app.md).
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
void SexyAppBase_StartCursorThread(Program* program);
void SexyAppBase_StartLoadingThread(Program* program);
void SexyAppBase_ProcessSafeDeleteList(Program* program);
void SexyAppBase_WaitForLoadingThread(Program* program);
bool SexyAppBase_Is3D(Program* program);
struct MusicPlayer; MusicPlayer* MusicInterface_Construct(MusicPlayer* player);
struct FmodPlayer; FmodPlayer* FModMusicInterface_Construct(FmodPlayer* player, void*);
struct BassPlayer; BassPlayer* BassMusicInterface_Construct(BassPlayer* player, void* window);
struct Stopwatch; void PerfTimer_Start(Stopwatch* watch);
namespace {
ORIGINAL(0x6A154C, int, Library_PrintNumber, (char* room, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintReal, (char* room, const char* pattern, double number), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintWord, (char* room, const char* pattern, const char* word), STACK(2) STACK(1) STACK(0))
inline void* NoMusic_Construct(void* music) { return Same<void*>(static_cast<MusicPlayer* (*)(MusicPlayer*)>(pvzre::MusicInterface_Construct), music); }
inline void* FmodMusic_Construct(void* music, void* window) { return Same<void*>(static_cast<FmodPlayer* (*)(FmodPlayer*, void*)>(pvzre::FModMusicInterface_Construct), music, window); }
inline void* BassMusic_Construct(void* music, void* window) { return Same<void*>(static_cast<BassPlayer* (*)(BassPlayer*, void*)>(pvzre::BassMusicInterface_Construct), music, window); }
inline void Timer_Start(void* timer) { return Same<void>(static_cast<void (*)(Stopwatch*)>(pvzre::PerfTimer_Start), timer); }
ORIGINAL(0x5FD120, bool, Measuring_IsOn, (), )
ORIGINAL(0x5FD130, void, Measuring_Begin, (int unused), STACK(0))
ORIGINAL(0x5FD190, void, Measuring_End, (), )
ORIGINAL(0x5FD2A0, Text*, Measuring_Results, (Text* result), REG(ecx, 0))
ORIGINAL(0x5D8FE0, void, ShowDisplayInfo, (Program* program), REG(ecx, 0))
ORIGINAL(0x5CEF00, void, DumpProgramInfo, (Program* program), REG(ecx, 0))
ORIGINAL(0x5CEAF0, void, TakeScreenshot, (Program* program), REG(ecx, 0))
namespace place { constexpr int Message = 0x78, WholeLoop = 0x178, AfterLoop = 0x54, WindowsDirty = 0x28; }
constexpr int kMillisecondsInSecond = 1000;

void Tell(const char* pattern, int number) {
    char words[0x100];
    Library_PrintNumber(words, pattern, number);
    Call<void>(kDebugText, words);
}
void TellNumbers(const Program* program, std::uint32_t startedAt) {
    const double seconds = static_cast<int>(Call<std::uint32_t>(kTime) - startedAt) / static_cast<double>(kMillisecondsInSecond);
    char words[0x100];
    Library_PrintReal(words, "Seconds       = %g\r\n", seconds);
    Call<void>(kDebugText, words);
    Tell("Sleep Count   = %d\r\n", program->sleeps);
    Tell("Update Count  = %d\r\n", program->updates);
    Tell("Draw Count    = %d\r\n", program->pictureCount);
    Tell("Draw Time     = %d\r\n", program->drawingTimeAll);
    Tell("Screen Blt    = %d\r\n", program->showingTime);
    const int spent = program->drawingTimeAll + program->showingTime;
    if (spent > 0) Tell("Avg FPS       = %d\r\n", program->pictureCount * kMillisecondsInSecond / spent);
}

// The rate of the pictures, or where the pointer is; with Shift the other of the two.
void SwitchNumbers(Program* program, bool shift) {
    constexpr int kKinds = 2;
    if (shift) {
        program->showsNumbers = true;
        if (++program->numbersKind >= kKinds) program->numbersKind = 0;
    } else {
        program->showsNumbers = !program->showsNumbers;
    }
    CallVirtual<void>(program->windows, place::WindowsDirty);
    if (!program->showsNumbers) return;
    Timer_Start(reinterpret_cast<void*>(0x7E2CE8));
    *reinterpret_cast<int*>(0x731318) = 0;
    *reinterpret_cast<int*>(0x73131C) = 0;
    *reinterpret_cast<bool*>(0x731CF5) = true;
}
void SwitchCard(Program* program) {
    SexyAppBase_Set3DAcceleration(program, !SexyAppBase_Is3D(program), true);
    char words[0x200];
    Library_PrintWord(words, "3D-Mode: %s", SexyAppBase_Is3D(program) ? "ON" : "OFF");
    {
        LocalText heading("Mode Switch"), text(words);
        CallVirtual<int>(program, place::Message, static_cast<Text*>(&text), static_cast<Text*>(&heading), 0);
    }
    program->lastDrawn = Call<std::uint32_t>(kTime);
}
void SwitchMeasuring(Program* program) {
    if (!Measuring_IsOn()) {
        SexyAppBase_ForgetLateTime(program, false);
        Measuring_Begin(0);
        return;
    }
    Measuring_End();
    {
        LocalText heading("Perf Results"), results([](Text* t) { Measuring_Results(t); }), text(Letters(results));
        CallVirtual<int>(program, place::Message, static_cast<Text*>(&text), static_cast<Text*>(&heading), 0);
    }
    SexyAppBase_ForgetLateTime(program, false);
}
}  // namespace

void SexyAppBase_Start(Program* program) {
    constexpr int kShown = 5, kFinestTime = 1;
    if (program->ended) return;
    SexyAppBase_StartCursorThread(program);
    if (program->loadsBeside) SexyAppBase_StartLoadingThread(program);
    Call<int>(kShowWindow, program->window, kShown);
    Call<void*>(kSetFocus, program->window);
    Call<int>(kBeginTime, kFinestTime);
    const std::uint32_t startedAt = Call<std::uint32_t>(kTime);
    program->running = true;
    program->lastDrawn = startedAt;
    program->movedAt = startedAt;
    program->timerAt = startedAt;
    CallVirtual<void>(program, place::WholeLoop);
    SexyAppBase_ProcessSafeDeleteList(program);
    program->running = false;
    SexyAppBase_WaitForLoadingThread(program);
    TellNumbers(program, startedAt);
    Call<int>(kEndTime, kFinestTime);
    CallVirtual<void>(program, place::AfterLoop);
    CallVirtual<void>(program, slot::KeepSettings);
}
REPLACE_VOID(0x5DD5A0, 0, SexyAppBase_Start, ecx)

void* SexyAppBase_CreateMusicInterface(Program* program, void* window) {
    constexpr std::uint32_t kNoMusicSize = 4, kFmodSize = 0x38, kBassSize = 0x2C;
    static_cast<void>(window);  // the program's hidden window is taken instead
    if (program->noMusic) {
        void* const music = NewBlock(kNoMusicSize);
        return music ? NoMusic_Construct(music) : nullptr;
    }
    if (program->otherMusic) {
        void* const music = NewBlock(kFmodSize);
        return music ? FmodMusic_Construct(music, program->otherWindow) : nullptr;
    }
    void* const music = NewBlock(kBassSize);
    return music ? BassMusic_Construct(music, program->otherWindow) : nullptr;
}
REPLACE(0x5DF120, 4, SexyAppBase_CreateMusicInterface, ecx, s0)

// True when the key was one of these.
bool SexyAppBase_DebugKey(Program* program, int key) {
    enum Key : int { kShift = 0x10, kF2 = 0x71, kF3 = 0x72, kF8 = 0x77, kF10 = 0x79, kF11 = 0x7A };
    const bool shift = program->windows->keysDown[kShift];
    switch (key) {
        case kF3: SwitchNumbers(program, shift); return false;
        case kF8:
            if (shift) SwitchCard(program);
            else ShowDisplayInfo(program);
            return true;
        case kF10: return true;
        case kF11:
            if (shift) DumpProgramInfo(program);
            else TakeScreenshot(program);
            return true;
        case kF2: SwitchMeasuring(program); return false;
        default: return false;
    }
}
REPLACE(0x5D9A80, 4, SexyAppBase_DebugKey, ecx, s0)
}  // namespace pvzre
