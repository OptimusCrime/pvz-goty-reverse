// Windows, their messages and measures. The game has two: one that is never seen, and the one with its picture (screen.cpp).
//
// Around the picture there is a frame of a made-up size, always the same, because the systems do not all tell theirs: the game counts with it only to keep its window on the desktop.
#include "portable/windows.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <utility>

#include "framework/app/program_record.h"
#include "portable/alphabet.h"

namespace portable {
namespace {
using Message = pvzre::base::WindowsMessage;
using Answers = Word (*)(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t place);
using Clock = std::chrono::steady_clock;

struct Edges { int left, top, right, bottom; };
constexpr Edges kFrame{3, 26, 3, 3};
constexpr std::uint32_t kHasTitle = 0xC00000;  // in a window's style

struct Kind {  // of windows, as the game names it
    std::uint32_t style;
    Answers answers;
    int moreOfKind, moreOfWindow;
    void *module, *icon, *cursor, *ground;
    const char *menu, *name;
};
struct Window {
    Kind kind;
    std::uint32_t style;
    Edges outside;       // as long as it is not seen; then the screen knows
    bool isPictured;     // the one with the picture
    bool isVisible = false, wantsPaint = false;
    Word owner = 0;      // whatever the game keeps with it
    Clock::duration beat{};  // of its timer; none: 0
    Clock::time_point nextBeat{};
    std::uintptr_t timer = 0;
    Edges Frame() const { return style & kHasTitle ? kFrame : Edges{}; }
};

std::map<std::string, Kind> g_kinds;
Window* g_pictured = nullptr;
std::mutex g_lock;  // of the queue: other threads post, too
std::deque<Message> g_queue;

Message NewMessage(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t place) {
    const Corner pointer = PlaceOfPointer();
    return {window, kind, what, place, static_cast<std::uint32_t>(SDL_GetTicks()), pointer.x, pointer.y};
}

// ---- kinds, making and ending
int NameKind(const Kind* kind) {
    g_kinds[kind->name] = *kind;
    return 1;
}
void* Make(Word, const char* kindName, const char* title, Word style, Word x, Word y, Word width, Word height, Word, Word, Word, Word) {
    const auto kind = g_kinds.find(kindName);
    if (kind == g_kinds.end()) return nullptr;
    const int left = static_cast<int>(x), top = static_cast<int>(y);
    const Edges outside{left, top, left + static_cast<int>(width), top + static_cast<int>(height)};
    auto* const window = new Window{kind->second, static_cast<std::uint32_t>(style), outside, width > 0};
    if (!window->isPictured) return window;
    const Edges frame = window->Frame();
    const Size size{static_cast<int>(width) - frame.left - frame.right, static_cast<int>(height) - frame.top - frame.bottom};
    OpenScreen({ToUtf8(title).c_str(), {left + frame.left, top + frame.top}, size, !(window->style & kHasTitle), window->kind.icon});
    g_pictured = window;
    return window;
}
int End(Window* window) {
    if (!window) return 0;
    window->kind.answers(window, kDestroyed, 0, 0);
    if (window == g_pictured) {
        g_pictured = nullptr;
        CloseScreen();
    }
    {
        const std::scoped_lock held(g_lock);
        std::erase_if(g_queue, [window](const Message& message) { return message.window == window; });
    }
    delete window;
    return 1;
}

int Show(Window* window, int how) {
    enum How : int { kHidden = 0, kWithoutFocus = 4, kSmall = 6, kSmallWithoutFocus = 7, kAsItIs = 8 };
    if (!window) return 0;
    const bool before = std::exchange(window->isVisible, how != kHidden);
    if (window != g_pictured) return before;
    if (how == kHidden) HideScreen();
    else if (how == kSmall || how == kSmallWithoutFocus) MinimizeScreen();
    else {
        ShowScreen(how != kWithoutFocus && how != kAsItIs);
        if (!before) {  // Windows tells both when a window is seen first
            const Size size = SizeOfPicture();
            const Corner corner = CornerOfPicture();
            Send(kSized, kOrdinary, TwoHalves(size.width, size.height));
            Send(kMoved, 0, TwoHalves(corner.x, corner.y));
        }
    }
    return before;
}

// ---- what is kept with a window
constexpr int kOwner = -21, kStyle = -16;
Word ValueOf(const Window* window, int which) { return !window ? 0 : which == kOwner ? window->owner : which == kStyle ? static_cast<Word>(window->style) : 0; }
Word SetValue(Window* window, int which, Word value) { return window && which == kOwner ? std::exchange(window->owner, value) : 0; }
int SetTitle(Window* window, const char* title) { return window == g_pictured && SDL_SetWindowTitle(ShownWindow(), ToUtf8(title).c_str()); }

// ---- messages
Window* WindowOf(void* handle) { return static_cast<Window*>(handle); }
int PostTo(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t place) {
    constexpr std::uintptr_t kAllPrograms = 0xFFFF;
    if (reinterpret_cast<std::uintptr_t>(window) == kAllPrograms) return 1;
    const std::scoped_lock held(g_lock);
    g_queue.push_back(NewMessage(window, kind, what, place));
    return 1;
}
Word SendTo(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t place) {
    constexpr std::uintptr_t kAllPrograms = 0xFFFF;
    return window && reinterpret_cast<std::uintptr_t>(window) != kAllPrograms ? WindowOf(window)->kind.answers(window, kind, what, place) : 0;
}
// Painting and the timer come only when nothing else is waiting.
bool TakeMessage(Message* message) {
    {
        const std::scoped_lock held(g_lock);
        if (!g_queue.empty()) {
            *message = g_queue.front();
            g_queue.pop_front();
            return true;
        }
    }
    if (!g_pictured) return false;
    if (std::exchange(g_pictured->wantsPaint, false)) {
        *message = NewMessage(g_pictured, kPaint, 0, 0);
        return true;
    }
    const Clock::time_point now = Clock::now();
    if (g_pictured->beat == Clock::duration::zero() || now < g_pictured->nextBeat) return false;
    g_pictured->nextBeat = now + g_pictured->beat;
    *message = NewMessage(g_pictured, kTimer, g_pictured->timer, 0);
    return true;
}
int Peek(Message* message, void*, int, int, int) {
    TakeEvents();
    ShowWhatWaits();
    return TakeMessage(message);
}
Word Dispatch(const Message* message) { return SendTo(message->window, message->kind, message->what, message->place); }
int Translate(const Message*) { return 0; }  // the letters come by themselves (input.cpp)
Word UsualAnswer(void*, std::uint32_t, std::uintptr_t, std::uintptr_t) { return 0; }
int NameMessage(const char*) {
    static int last = 0xC000;  // where Windows begins
    return ++last;
}
std::uintptr_t StartTimer(Window* window, std::uintptr_t number, int milliseconds, void*) {
    constexpr int kLeast = 10;
    if (!window) return 0;
    window->timer = number;
    window->beat = std::chrono::milliseconds(std::max(milliseconds, kLeast));
    window->nextBeat = Clock::now() + window->beat;
    return number;
}
int PaintAgain(Window* window, void*, int) {
    if (window) window->wantsPaint = true;
    return 1;
}
void* BeginPaint(Window*, void*) { return nullptr; }
int EndPaint(Window*, void*) { return 1; }

// ---- measures
Edges InsideOnDesktop(const Window* window) {
    if (window == g_pictured) {
        const Corner corner = CornerOfPicture();
        const Size size = SizeOfPicture();
        return {corner.x, corner.y, corner.x + size.width, corner.y + size.height};
    }
    return window->outside;
}
Edges OutsideOnDesktop(const Window* window) {
    const Edges inside = InsideOnDesktop(window), frame = window->Frame();
    return {inside.left - frame.left, inside.top - frame.top, inside.right + frame.right, inside.bottom + frame.bottom};
}
int Inside(const Window* window, Edges* edges) {
    if (!window) return 0;
    const Edges inside = InsideOnDesktop(window);
    *edges = {0, 0, inside.right - inside.left, inside.bottom - inside.top};
    return 1;
}
int Outside(const Window* window, Edges* edges) {
    if (!window) return 0;
    *edges = OutsideOnDesktop(window);
    return 1;
}
struct Facts { std::uint32_t size; Edges outside, inside; std::uint32_t style, moreStyle, status, across, down; std::uint16_t kind, version; };
int TellAbout(const Window* window, Facts* facts) {
    if (!window) return 0;
    *facts = {facts->size, OutsideOnDesktop(window), InsideOnDesktop(window), window->style, 0, 0, static_cast<std::uint32_t>(kFrame.left), static_cast<std::uint32_t>(kFrame.bottom), 0, 0};
    return 1;
}
struct Placement { std::uint32_t size, flags; int shown; Corner small, large; Edges ordinary; };
int TellPlacement(const Window* window, Placement* placement) {
    enum Shown : int { kNormal = 1, kSmall = 2 };
    if (!window) return 0;
    placement->flags = 0;
    placement->shown = window == g_pictured && IsScreenMinimized() ? kSmall : kNormal;
    placement->small = placement->large = {-1, -1};
    placement->ordinary = OutsideOnDesktop(window);
    return 1;
}
int Move(Window* window, int x, int y, int width, int height, int) {
    if (!window) return 0;
    const Edges frame = window->Frame();
    window->outside = {x, y, x + width, y + height};
    if (window == g_pictured) MoveScreen({x + frame.left, y + frame.top}, {width - frame.left - frame.right, height - frame.top - frame.bottom});
    return 1;
}
int AddFrame(Edges* edges, std::uint32_t style, int, std::uint32_t) {
    if (!(style & kHasTitle)) return 1;
    *edges = {edges->left - kFrame.left, edges->top - kFrame.top, edges->right + kFrame.right, edges->bottom + kFrame.bottom};
    return 1;
}
int ToDesktop(const Window* window, Corner* place) {
    if (!window) return 0;
    const Edges inside = InsideOnDesktop(window);
    *place = {place->x + inside.left, place->y + inside.top};
    return 1;
}
int FromDesktop(const Window* window, Corner* place) {
    if (!window) return 0;
    const Edges inside = InsideOnDesktop(window);
    *place = {place->x - inside.left, place->y - inside.top};
    return 1;
}
int MeasureSystem(int which) {
    enum Which : int { kScreenWidth = 0, kScreenHeight = 1, kFreeWidth = 16, kFreeHeight = 17 };
    const Size desktop = SizeOfDesktop();
    switch (which) {
        case kScreenWidth: case kFreeWidth: return desktop.width;
        case kScreenHeight: return desktop.height;
        case kFreeHeight: return desktop.height - kFrame.top;
        default: return 0;  // a tablet, for instance
    }
}
int TellSystem(int which, int, Edges* edges, int) {
    constexpr int kWorkArea = 0x30;
    if (which != kWorkArea) return 0;
    SDL_Rect area;
    const Size desktop = SizeOfDesktop();
    if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area)) area = {0, 0, desktop.width, desktop.height};
    *edges = {area.x, area.y, area.x + area.w, area.y + area.h};
    return 1;
}

// ---- focus and pointer
int Raise(Window* window) {
    if (window != g_pictured) return 0;
    RaiseScreen();
    return 1;
}
void* FocusOn(Window* window) { return window; }
int ReleaseMouse() { return 1; }  // SDL itself keeps the mouse as long as a button is held
void* ActiveWindow() { return HasFocus() ? g_pictured : nullptr; }
int IsEnabled(const Window*) { return 1; }
int IsVisible(const Window* window) { return window && window->isVisible; }
int IsSmall(const Window* window) { return window && window == g_pictured && IsScreenMinimized(); }
int NoOtherWindows(void*, Word) { return 1; }
int TellPointer(Corner* place) {
    *place = PlaceOfPointer();
    return 1;
}
void* WindowAt(int, int) { return IsPointerInside() ? g_pictured : nullptr; }  // the game asks only for the pointer's place
int MoveCaret(int, int) { return 1; }
int NothingInDialogs() { return 0; }
}  // namespace

void Post(std::uint32_t kind, std::uintptr_t what, std::uintptr_t place) { if (g_pictured) PostTo(g_pictured, kind, what, place); }
void Send(std::uint32_t kind, std::uintptr_t what, std::uintptr_t place) { if (g_pictured) SendTo(g_pictured, kind, what, place); }

Functions WindowFunctions() {
    static const Named kFunctions[] = {
        {"RegisterClassA", NameKind}, {"CreateWindowExA", Make}, {"DestroyWindow", End}, {"ShowWindow", Show}, {"GetWindowLongA", ValueOf}, {"SetWindowLongA", SetValue}, {"SetWindowTextA", SetTitle},
        {"PostMessageA", PostTo}, {"SendMessageA", SendTo}, {"PeekMessageA", Peek}, {"DispatchMessageA", Dispatch}, {"TranslateMessage", Translate}, {"DefWindowProcA", UsualAnswer},
        {"DefWindowProcW", UsualAnswer}, {"RegisterWindowMessageA", NameMessage}, {"SetTimer", StartTimer}, {"InvalidateRect", PaintAgain}, {"BeginPaint", BeginPaint}, {"EndPaint", EndPaint},
        {"GetClientRect", Inside}, {"GetWindowRect", Outside}, {"GetWindowInfo", TellAbout}, {"GetWindowPlacement", TellPlacement}, {"MoveWindow", Move}, {"AdjustWindowRect", AddFrame},
        {"AdjustWindowRectEx", AddFrame}, {"ClientToScreen", ToDesktop}, {"ScreenToClient", FromDesktop}, {"GetSystemMetrics", MeasureSystem}, {"SystemParametersInfoA", TellSystem},
        {"SetForegroundWindow", Raise}, {"SetActiveWindow", FocusOn}, {"SetFocus", FocusOn}, {"SetCapture", FocusOn}, {"ReleaseCapture", ReleaseMouse}, {"GetActiveWindow", ActiveWindow},
        {"IsWindowEnabled", IsEnabled}, {"IsWindowVisible", IsVisible}, {"IsIconic", IsSmall}, {"EnumWindows", NoOtherWindows}, {"GetCursorPos", TellPointer}, {"WindowFromPoint", WindowAt},
        {"SetCaretPos", MoveCaret}, {"EndDialog", NothingInDialogs}, {"GetDlgItem", NothingInDialogs}, {"GetWindowTextA", NothingInDialogs},
    };
    return kFunctions;
}
}  // namespace portable
