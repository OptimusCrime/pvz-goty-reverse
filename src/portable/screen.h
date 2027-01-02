#pragma once
// The one window that is seen, and its picture. All of it belongs to the thread that started the game, except ShowSoon.
#include <cstdint>
#include <vector>

struct SDL_Window;
struct SDL_Renderer;

namespace portable {
struct Corner { int x, y; };
struct Size { int width, height; };

// What the window shows: 32 bits a pixel, 0xRRGGBB, from the top down.
struct Picture {
    Size size{};
    std::vector<std::uint32_t> pixels;
    explicit Picture(Size size) : size(size), pixels(static_cast<std::size_t>(size.width) * size.height) {}
};

SDL_Window* ShownWindow();    // null before there is one
SDL_Renderer* ScreenRenderer();
Corner CornerOfPicture();     // where the inside of the window begins on the desktop
Size SizeOfPicture();         // of the inside, in the game's pixels; the whole screen is stretched to it
Size SizeOfDesktop();

// The window fills the screen and its picture has the given size; or it is a window again.
void FillScreen(Size size);
void LeaveScreen();

void ShowNow(const Picture& picture);
void ShowAgain();                       // what was shown last
void ShowSoon(void (*show)());          // from any thread: `show` is called with the next look at the messages
void WaitForScreen(bool waits);         // pictures from now on come with the beat of the screen
int BeatOfScreen();                     // how many pictures it shows in a second; 0 if unknown
}  // namespace portable
