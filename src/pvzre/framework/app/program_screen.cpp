// The window, and what is drawn into it once the updates are done (re/framework_app.md).
#include <cstdlib>

#include "framework/app/program_shared.h"
#include "framework/library.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* String_CopyForPath(Text* result, const Text* text);
void Random_CountForbidden(bool leaves);
bool Windows_IsWindows9x();
bool SexyAppBase_RegistryReadBoolean(Program* program, const Text* name, bool* value);
void SexyAppBase_RegistryEraseValue(Program* program, const Text* name);
void SexyAppBase_RehupFocus(Program* program);
void SexyAppBase_CountTime(Program* program);
bool SexyAppBase_Is3D(Program* program);
struct Graphics; void Graphics_Destruct(Graphics* g);
struct WidgetManager; bool WidgetManager_Draw(WidgetManager* manager);
void SexyAppBase_MakeFPSImage();
void SexyAppBase_MakeMousePosImage(int x, int y);
void SexyAppBase_MakeDemoTimeImage();
namespace {
ORIGINAL(0x59E760, void, Graphics_Construct, (LocalGraphics* g, void* picture), STACK(1) REG(ecx, 0))
inline void Graphics_Destruct(LocalGraphics* g) { return Same<void>(static_cast<void (*)(Graphics*)>(pvzre::Graphics_Destruct), g); }
ORIGINAL(0x59F180, void, Graphics_DrawImage, (LocalGraphics* g, void* picture, int x, int y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
inline bool WindowManager_Draw(WindowManager* windows) { return Same<bool>(static_cast<bool (*)(WidgetManager*)>(pvzre::WidgetManager_Draw), windows); }
ORIGINAL(0x5625E0, void*, Device_ScreenPicture, (DrawDevice* device), REG(ecx, 0))
ORIGINAL(0x561EA0, DrawDevice*, Device_Construct, (void* room, Program* program), STACK(1) REG(ecx, 0))
ORIGINAL(0x5623E0, Text*, Device_ResultToText, (Text* result, int answer), STACK(1) STACK(0))
constexpr int kReleaseEverything = 0x28;  // in the table of the windows
constexpr int kShowFrame = 0x170;         // in that of the program
struct SmallPicture { union { char all[0x40]; AT(0x24, int, width); AT(0x28, int, height); }; };
SmallPicture* SpeedPicture() { return *reinterpret_cast<SmallPicture**>(0x731CF0); }
SmallPicture* RecordingPicture() { return *reinterpret_cast<SmallPicture**>(0x731CF8); }

struct RandomForbidden {  // while a picture is drawn, random numbers would make a recording go astray
    RandomForbidden() { Random_CountForbidden(false); }
    ~RandomForbidden() { Random_CountForbidden(true); }
};
std::uint32_t Now() { return Call<std::uint32_t>(kTime); }

// Numbers for looking at the program, at the lower right.
void MakeNumbers(Program* program) {
    enum Shows : int { kSpeed, kMouse };
    if (!program->showsNumbers) return;
    if (program->numbersKind == kSpeed) SexyAppBase_MakeFPSImage();
    else if (program->numbersKind == kMouse && program->windows) SexyAppBase_MakeMousePosImage(program->windows->mouseX, program->windows->mouseY);
    if (program->replays) SexyAppBase_MakeDemoTimeImage();
}
void DrawNumbers(Program* program) {
    constexpr int kEdge = 10, kBetween = 5;
    if (!program->showsNumbers) return;
    LocalGraphics g;
    Graphics_Construct(&g, Device_ScreenPicture(program->device));
    SmallPicture* const speed = SpeedPicture();
    Graphics_DrawImage(&g, speed, program->width - speed->width - kEdge, program->height - speed->height - kEdge);
    if (program->replays) {
        SmallPicture* const recording = RecordingPicture();
        Graphics_DrawImage(&g, recording, program->width - recording->width - kEdge, program->height - speed->height - recording->height - kEdge - kBetween);
    }
    Graphics_Destruct(&g);
}
bool NothingDrawn(Program* program) {
    program->wasUpdated = false;
    program->drawsAlways = true;
    return false;
}
}  // namespace

bool SexyAppBase_DrawDirtyStuff(Program* program) {
    constexpr std::uint32_t kSecond = 1000;
    const RandomForbidden forbidden;
    if (*reinterpret_cast<const bool*>(0x731CF4)) {  // the screen was lost
        CallVirtual<void>(program, kShowFrame, 0);
        return NothingDrawn(program);
    }
    MakeNumbers(program);
    const std::uint32_t start = Now();
    std::uint32_t& lastSecond = *reinterpret_cast<std::uint32_t*>(0x7E3E9C);
    if (start - lastSecond > kSecond) lastSecond = start;
    if (*reinterpret_cast<const bool*>(0x731CCB)) return NothingDrawn(program);
    program->drawing = true;
    const bool drawn = WindowManager_Draw(program->windows);
    program->drawing = false;
    const bool shows = drawn || start - program->shownAt >= kSecond || program->cursorDrawn;
    if (!shows || static_cast<int>(start - program->pictureAt) < 0) return NothingDrawn(program);
    program->drawsAlways = false;
    ++program->pictureCount;
    const std::uint32_t finished = Now();
    ++program->drawnCount;
    program->drawingTime += finished - start;
    program->drawingTimeAll += finished - start;
    DrawNumbers(program);
    if (program->waitsForScreen && program->inWindow && program->noWaiting) {
        const std::uint32_t passed = Now() - program->shownAt;
        if (passed < program->device->pictureTime) Call<void>(kSleep, program->device->pictureTime - passed);
    }
    const std::uint32_t before = Now();
    program->shownAt = before;
    CallVirtual<void>(program, kShowFrame, 0);
    SexyAppBase_CountTime(program);
    const std::uint32_t after = Now();
    program->showingTime = after - before;
    if (program->loadingStarted && !program->loadingEnded) {  // the thread that loads gets its share
        constexpr int kLeast = 15, kMore = 35;
        const int took = static_cast<int>(after - start);
        program->pictureAt += (took > kLeast ? took : kLeast) + kMore;
        if (static_cast<int>(after - program->pictureAt) >= 0) program->pictureAt = after;
    } else program->pictureAt = after;
    program->wasUpdated = false;
    program->cursorDrawn = false;
    return true;
}
REPLACE(0x5D5660, 0, SexyAppBase_DrawDirtyStuff, ecx)

namespace {
struct Edges { int left, top, right, bottom; };
constexpr int kNowhere = -1;
void* CreateWindowsWindow(Program* program, std::uint32_t above, std::uint32_t style, int x, int y, int width, int height) {
    Windows_IsWindows9x();  // once with letters of two bytes, once without
    return Call<void*>(kMakeWindow, above, "MainWindow", Letters(program->title), style, x, y, width, height, 0, 0, *reinterpret_cast<void**>(0x731320), 0);
}
void Remember(void* window, Program* program) { Call<int>(kSetWindowValue, window, -21, program); }

// Where it was kept, but wholly on the desktop; the first time in the middle.
void MakeOnDesktop(Program* program) {
    constexpr std::uint32_t kFrame = 0x82CA0000, kMayGrow = 0x10000;
    constexpr int kWorkArea = 0x30, kFirst = 64, kSpace = 4;
    std::uint32_t style = kFrame;
    if (program->mayGrow) style |= kMayGrow;
    Edges window{0, 0, program->width, program->height}, desktop;
    Call<int>(kAroundWindow, &window, style, 0);
    const int width = window.right - window.left, height = window.bottom - window.top;
    Call<int>(kSystemValue, kWorkArea, 0, &desktop, 0);
    int x = kFirst, y = kFirst;
    if (program->x != kNowhere) {
        x = program->x;
        y = program->y;
        if (x < desktop.left + kSpace) x = desktop.left + kSpace;
        if (y < desktop.top + kSpace) y = desktop.top + kSpace;
        if (x + width >= desktop.right - kSpace) x = desktop.right - width - kSpace;
        if (y + height >= desktop.bottom - kSpace) y = desktop.bottom - height - kSpace;
    }
    program->window = CreateWindowsWindow(program, 0, style, x, y, width, height);
    if (program->x == kNowhere) {
        constexpr double kAboveMiddle = 0.382;
        const int down = static_cast<int>((desktop.bottom - desktop.top - height) * kAboveMiddle);
        Call<int>(kMoveWindow, program->window, (desktop.right - desktop.left - width) / 2 + desktop.left, down + desktop.top, width, height, 0);
    }
    program->inWindow = true;
}
void MakeDevice(Program* program) {
    void* const room = Library_New(sizeof(DrawDevice));
    program->device = Device_Construct(room, program);
    bool is3d = false, known;
    {
        LocalText name("Is3D");
        known = SexyAppBase_RegistryReadBoolean(program, &name, &is3d);
    }
    if (!known) return;
    if (program->asks3d) {
        program->asks3d = false;
        program->chose3d = true;
    }
    if (is3d) program->chose3d = true;
    program->device->is3d = is3d;
}
void SayColorsAndEnd(Program* program) {
    {
        LocalText english("Please set your desktop color depth to 16 bit.");
        LocalText key("PLEASE_SET_COLOR_DEPTH");
        LocalText shown([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        CallVirtual<void>(program, slot::Box, &shown);
    }
    SexyAppBase_ExitProgram(program, 1);
}
void SayFailedAndEnd(Program* program, int answer) {
    {
        LocalText english("Failed to initialize DirectDraw: "), key("FAILED_INIT_DIRECTDRAW");
        LocalText kind([answer](Text* t) { Device_ResultToText(t, answer); });
        LocalText start([&](Text* t) { String_Concat(t, &kind, GameText(0x6EC86C)); });
        LocalText details([&](Text* t) { String_ConcatText(t, &start, &program->device->error); });
        LocalText shown([&](Text* t) { String_CopyForPath(t, &details); });
        LocalText named([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        LocalText whole([&](Text* t) { String_ConcatText(t, &named, &shown); });
        CallVirtual<void>(program, slot::Box, &whole);
    }
    SexyAppBase_ExitProgram(program, 1);
}
}  // namespace

// The window and the drawing in it; when one way of drawing fails it is tried again in another.
void SexyAppBase_MakeWindow(Program* program) {
    enum Answer : int { kGood = 0, kNoScreen = 4, kNoSize = 5, kWrongColors = 6, k3dFailed = 7 };
    constexpr std::uint32_t kAboveAll = 8, kWithoutFrame = 0x90000000;
    constexpr int kTimerNumber = 100, kForgets3d = 0xBA;  // the second: in the record of the card
    if (program->window) {
        Remember(program->window, nullptr);
        void* const old = program->window;
        program->window = nullptr;
        Call<int>(kDestroyWindow, old);
        program->windows->picture = nullptr;
    }
    if (program->replays || (program->windowed && !program->changedScreen)) MakeOnDesktop(program);
    else {
        program->window = CreateWindowsWindow(program, kAboveAll, kWithoutFrame, 0, 0, program->width, program->height);
        program->inWindow = false;
    }
    Remember(program->window, program);
    if (!program->device) MakeDevice(program);
    const int answer = SexyAppBase_InitDDInterface(program);
    if (program->device->card && *(reinterpret_cast<const bool*>(program->device->card) + kForgets3d)) {
        LocalText name("Is3D");
        SexyAppBase_RegistryEraseValue(program, &name);
    }
    if (program->windowed && answer == kWrongColors) {
        if (program->onlyWindowed) SayColorsAndEnd(program);
        else {
            program->onlyFullScreen = true;
            CallVirtual<void>(program, slot::SwitchWindowed, 0);
        }
        return;
    }
    if (!program->windowed && (answer == kNoScreen || answer == kNoSize)) {
        program->onlyWindowed = true;
        CallVirtual<void>(program, slot::SwitchWindowed, 1);
    } else if (answer == k3dFailed || (answer != kGood && SexyAppBase_Is3D(program))) {
        SexyAppBase_Set3DAcceleration(program, false, true);
        return;
    } else if (answer != kGood) SayFailedAndEnd(program, answer);
    bool wasActive = program->active;
    program->active = Call<void*>(kActiveWindow) == program->window;
    program->unknown540 = false;
    if (program->minimized) {
        if (program->mutesInBack) CallVirtual<void>(program, slot::Unmute, 1);
        program->minimized = false;
        wasActive = program->active;
        SexyAppBase_RehupFocus(program);
    }
    if (wasActive != program->active) SexyAppBase_RehupFocus(program);
    CallVirtual<void>(program, slot::Drawing);
    program->windows->picture = Device_ScreenPicture(program->device);
    CallVirtual<void>(program->windows, kReleaseEverything);
    Call<int>(kStartTimer, program->window, kTimerNumber, program->stepTime, 0);
}
REPLACE_VOID(0x5DB2B0, 0, SexyAppBase_MakeWindow, ecx)
}  // namespace pvzre
