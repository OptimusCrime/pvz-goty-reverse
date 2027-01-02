#pragma once
// Between the windows of the game (windows.cpp), what the player does (input.cpp) and the screen (screen.cpp).
#include <cstdint>

#include "framework/app/program_record.h"
#include "portable/functions.h"
#include "portable/screen.h"

namespace portable {
enum MessageKind : std::uint32_t {
    kDestroyed = 0x2, kMoved = 0x3, kSized = 0x5, kPaint = 0xF, kClose = 0x10, kActivated = 0x1C, kSetsCursor = 0x20, kKeyDown = 0x100, kKeyUp = 0x101, kLetter = 0x102,
    kKeyDownWithAlt = 0x104, kKeyUpWithAlt = 0x105, kLetterWithAlt = 0x106, kTimer = 0x113, kMouseMoved = 0x200, kLeftDown = 0x201, kLeftUp = 0x202, kLeftTwice = 0x203,
    kRightDown = 0x204, kRightUp = 0x205, kRightTwice = 0x206, kMiddleDown = 0x207, kMiddleUp = 0x208, kMiddleTwice = 0x209, kWheel = 0x20A
};
enum SizedHow : std::uintptr_t { kOrdinary = 0, kMinimized = 1 };
inline std::uintptr_t TwoHalves(int low, int high) { return static_cast<std::uint16_t>(low) | static_cast<std::uintptr_t>(static_cast<std::uint16_t>(high)) << 16; }

// To the window that is seen: into the queue, or answered at once. Nothing happens without such a window.
void Post(std::uint32_t kind, std::uintptr_t what, std::uintptr_t place);
void Send(std::uint32_t kind, std::uintptr_t what, std::uintptr_t place);

// input.cpp
void TakeEvents();             // what the player has done since the last time becomes messages
Corner PlaceOfPointer();       // on the desktop, from any thread
bool IsPointerInside();        // over our picture, with nothing of another program in between
bool HasFocus();

// screen.cpp
struct Opening { const char* title; Corner corner; Size size; bool isWholeScreen; void* icon; };
void OpenScreen(const Opening& opening);  // not seen yet
void CloseScreen();
void ShowScreen(bool takesFocus);
void HideScreen();
void MinimizeScreen();
void RaiseScreen();
void MoveScreen(Corner corner, Size size);
bool IsScreenMinimized();
void ShowWhatWaits();          // the picture that another thread has asked for

// pointers.cpp
void UseIcon(SDL_Window* window, void* icon);
}  // namespace portable
