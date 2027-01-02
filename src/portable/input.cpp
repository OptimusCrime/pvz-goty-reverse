// Keys, mouse and what happens to the window, as the messages that Windows would send.
#include <SDL3/SDL.h>

#include <atomic>
#include <cmath>

#include "portable/alphabet.h"
#include "portable/windows.h"

namespace portable {
namespace {
std::atomic<Corner> g_pointer{Corner{-1, -1}};
std::atomic<bool> g_isInside = false, g_hasFocus = false;

// ---- keys by the numbers that Windows gives them
enum Key : int { kNoKey = 0, kBack = 0x8, kTab = 0x9, kEnter = 0xD, kShift = 0x10, kControl = 0x11, kAlt = 0x12, kEscape = 0x1B, kDigit = 0x30, kLetterA = 0x41, kPadDigit = 0x60, kF1 = 0x70, kF13 = 0x7C };
struct Pair { SDL_Keycode theirs; int ours; };
constexpr Pair kKeys[] = {
    {SDLK_BACKSPACE, kBack}, {SDLK_TAB, kTab}, {SDLK_RETURN, kEnter}, {SDLK_KP_ENTER, kEnter}, {SDLK_LSHIFT, kShift}, {SDLK_RSHIFT, kShift}, {SDLK_LCTRL, kControl}, {SDLK_RCTRL, kControl},
    {SDLK_LALT, kAlt}, {SDLK_RALT, kAlt}, {SDLK_PAUSE, 0x13}, {SDLK_CAPSLOCK, 0x14}, {SDLK_ESCAPE, kEscape}, {SDLK_SPACE, 0x20}, {SDLK_PAGEUP, 0x21}, {SDLK_PAGEDOWN, 0x22}, {SDLK_END, 0x23},
    {SDLK_HOME, 0x24}, {SDLK_LEFT, 0x25}, {SDLK_UP, 0x26}, {SDLK_RIGHT, 0x27}, {SDLK_DOWN, 0x28}, {SDLK_PRINTSCREEN, 0x2C}, {SDLK_INSERT, 0x2D}, {SDLK_DELETE, 0x2E}, {SDLK_LGUI, 0x5B},
    {SDLK_RGUI, 0x5C}, {SDLK_KP_MULTIPLY, 0x6A}, {SDLK_KP_PLUS, 0x6B}, {SDLK_KP_MINUS, 0x6D}, {SDLK_KP_DIVIDE, 0x6F}, {SDLK_NUMLOCKCLEAR, 0x90}, {SDLK_SCROLLLOCK, 0x91}, {SDLK_SEMICOLON, 0xBA},
    {SDLK_EQUALS, 0xBB}, {SDLK_PLUS, 0xBB}, {SDLK_COMMA, 0xBC}, {SDLK_MINUS, 0xBD}, {SDLK_PERIOD, 0xBE}, {SDLK_SLASH, 0xBF}, {SDLK_GRAVE, 0xC0}, {SDLK_LEFTBRACKET, 0xDB}, {SDLK_BACKSLASH, 0xDC},
    {SDLK_RIGHTBRACKET, 0xDD}, {SDLK_APOSTROPHE, 0xDE},
};
// The digits of the block at the right are others while its lock is off.
struct PadPair { SDL_Keycode theirs; int withLock, without; };
constexpr PadPair kPad[] = {{SDLK_KP_0, 0x60, 0x2D}, {SDLK_KP_1, 0x61, 0x23}, {SDLK_KP_2, 0x62, 0x28}, {SDLK_KP_3, 0x63, 0x22}, {SDLK_KP_4, 0x64, 0x25}, {SDLK_KP_5, 0x65, 0xC},
                            {SDLK_KP_6, 0x66, 0x27}, {SDLK_KP_7, 0x67, 0x24}, {SDLK_KP_8, 0x68, 0x26}, {SDLK_KP_9, 0x69, 0x21}, {SDLK_KP_PERIOD, 0x6E, 0x2E}};

int KeyOf(const SDL_KeyboardEvent& event) {
    const SDL_Keycode key = event.key;
    if (key >= SDLK_A && key <= SDLK_Z) return kLetterA + static_cast<int>(key - SDLK_A);
    if (key >= SDLK_0 && key <= SDLK_9) return kDigit + static_cast<int>(key - SDLK_0);
    if (key >= SDLK_F1 && key <= SDLK_F12) return kF1 + static_cast<int>(key - SDLK_F1);
    if (key >= SDLK_F13 && key <= SDLK_F24) return kF13 + static_cast<int>(key - SDLK_F13);
    for (const auto& [theirs, withLock, without] : kPad)
        if (theirs == key) return event.mod & SDL_KMOD_NUM ? withLock : without;
    for (const auto& [theirs, ours] : kKeys)
        if (theirs == key) return ours;
    return kNoKey;
}
// Keys that Windows gives a letter for which no text comes: 1 to 26 with the control key, and a few of their own.
int ControlLetterOf(int key, SDL_Keymod mod) {
    constexpr int kControlBack = 0x7F, kControlEnter = 0xA;
    const bool control = (mod & SDL_KMOD_CTRL) != 0;
    switch (key) {
        case kBack: return control ? kControlBack : kBack;
        case kEnter: return control ? kControlEnter : kEnter;
        case kTab: case kEscape: return key;
        default: return control && !(mod & SDL_KMOD_ALT) && key >= kLetterA && key < kLetterA + 26 ? key - kLetterA + 1 : 0;
    }
}
void OnKey(const SDL_KeyboardEvent& event) {
    constexpr std::uintptr_t kOnce = 1, kWasDown = 1u << 30, kGoesUp = 1u << 31;
    const int key = KeyOf(event);
    if (key == kNoKey) return;
    const bool withAlt = (event.mod & SDL_KMOD_ALT) != 0 && !(event.mod & SDL_KMOD_CTRL);
    if (!event.down) {
        Post(withAlt ? kKeyUpWithAlt : kKeyUp, static_cast<std::uintptr_t>(key), kOnce | kWasDown | kGoesUp);
        return;
    }
    Post(withAlt ? kKeyDownWithAlt : kKeyDown, static_cast<std::uintptr_t>(key), event.repeat ? kOnce | kWasDown : kOnce);
    if (const int letter = ControlLetterOf(key, event.mod)) Post(withAlt ? kLetterWithAlt : kLetter, static_cast<std::uintptr_t>(letter), kOnce);
}
void OnText(const SDL_TextInputEvent& event) {
    constexpr unsigned char kFirstPrinted = 0x20;
    for (const char letter : FromUtf8(event.text))
        if (static_cast<unsigned char>(letter) >= kFirstPrinted) Post(kLetter, static_cast<unsigned char>(letter), 1);
}

// ---- the mouse
std::uintptr_t HeldButtons() {
    enum Held : std::uintptr_t { kLeft = 1, kRight = 2, kWithShift = 4, kWithControl = 8, kMiddle = 0x10 };
    const SDL_MouseButtonFlags buttons = SDL_GetMouseState(nullptr, nullptr);
    const SDL_Keymod mod = SDL_GetModState();
    return (buttons & SDL_BUTTON_LMASK ? kLeft : 0) | (buttons & SDL_BUTTON_RMASK ? kRight : 0) | (buttons & SDL_BUTTON_MMASK ? kMiddle : 0) | (mod & SDL_KMOD_SHIFT ? kWithShift : 0) |
           (mod & SDL_KMOD_CTRL ? kWithControl : 0);
}
int Whole(float place) { return static_cast<int>(std::floor(place)); }
void Remember(int x, int y) {
    const Corner corner = CornerOfPicture();
    g_pointer = Corner{corner.x + x, corner.y + y};
}
void OnMotion(const SDL_MouseMotionEvent& event) {
    constexpr std::uintptr_t kInside = 1;
    const int x = Whole(event.x), y = Whole(event.y);
    Remember(x, y);
    Send(kSetsCursor, 0, kInside | std::uintptr_t{kMouseMoved} << 16);
    Post(kMouseMoved, HeldButtons(), TwoHalves(x, y));
}
void OnButton(const SDL_MouseButtonEvent& event) {
    struct Kinds { int button; MessageKind down, up, twice; };
    constexpr Kinds kButtons[] = {{SDL_BUTTON_LEFT, kLeftDown, kLeftUp, kLeftTwice}, {SDL_BUTTON_RIGHT, kRightDown, kRightUp, kRightTwice}, {SDL_BUTTON_MIDDLE, kMiddleDown, kMiddleUp, kMiddleTwice}};
    const int x = Whole(event.x), y = Whole(event.y);
    Remember(x, y);
    for (const Kinds& kinds : kButtons) {
        if (kinds.button != event.button) continue;
        const bool isSecond = event.clicks % 2 == 0;  // Windows begins to count anew after the second
        Post(!event.down ? kinds.up : isSecond ? kinds.twice : kinds.down, HeldButtons(), TwoHalves(x, y));
    }
}
void OnWheel(const SDL_MouseWheelEvent& event) {
    constexpr float kOneStep = 120;
    const float steps = event.direction == SDL_MOUSEWHEEL_FLIPPED ? -event.y : event.y;
    const Corner corner = CornerOfPicture();
    Post(kWheel, TwoHalves(static_cast<int>(HeldButtons()), static_cast<int>(std::lround(steps * kOneStep))), TwoHalves(corner.x + Whole(event.mouse_x), corner.y + Whole(event.mouse_y)));
}
// Outside of the window no events come.
void FollowPointerOutside() {
    const bool isOver = SDL_GetMouseFocus() == ShownWindow();
    if (!isOver) {
        float x = 0, y = 0;
        SDL_GetGlobalMouseState(&x, &y);
        g_pointer = Corner{Whole(x), Whole(y)};
    }
    const Corner corner = CornerOfPicture(), pointer = g_pointer;
    const Size size = SizeOfPicture();
    g_isInside = isOver && pointer.x >= corner.x && pointer.y >= corner.y && pointer.x < corner.x + size.width && pointer.y < corner.y + size.height;
}

void OnFocus(bool has) {
    if (g_hasFocus.exchange(has) != has) Send(kActivated, has, 0);
}
void TakeEvent(SDL_Event& event) {
    SDL_ConvertEventToRenderCoordinates(ScreenRenderer(), &event);
    const Size size = SizeOfPicture();
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: OnKey(event.key); break;
        case SDL_EVENT_TEXT_INPUT: OnText(event.text); break;
        case SDL_EVENT_MOUSE_MOTION: OnMotion(event.motion); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP: OnButton(event.button); break;
        case SDL_EVENT_MOUSE_WHEEL: OnWheel(event.wheel); break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED: OnFocus(true); break;
        case SDL_EVENT_WINDOW_FOCUS_LOST: OnFocus(false); break;
        case SDL_EVENT_WINDOW_MINIMIZED: Send(kSized, kMinimized, 0); break;
        case SDL_EVENT_WINDOW_RESTORED: Send(kSized, kOrdinary, TwoHalves(size.width, size.height)); break;
        case SDL_EVENT_WINDOW_MOVED: Send(kMoved, 0, TwoHalves(event.window.data1, event.window.data2)); break;
        case SDL_EVENT_WINDOW_EXPOSED: ShowAgain(); break;
        case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: Post(kClose, 0, 0); break;
        default: break;
    }
}
}  // namespace

void TakeEvents() {
    for (SDL_Event event; SDL_PollEvent(&event);) TakeEvent(event);
    if (ShownWindow()) FollowPointerOutside();
}
Corner PlaceOfPointer() { return g_pointer; }
bool IsPointerInside() { return g_isInside; }
bool HasFocus() { return g_hasFocus; }
}  // namespace portable
