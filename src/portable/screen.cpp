// See screen.h.
#include "portable/screen.h"

#include <SDL3/SDL.h>

#include <atomic>
#include <cmath>
#include <cstring>

#include "portable/windows.h"

namespace portable {
namespace {
SDL_Window* g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;
SDL_Texture* g_texture = nullptr;
Size g_size{};          // of the picture
bool g_isWhole = false;  // the window fills the screen
bool g_waits = false;
std::atomic<void (*)()> g_toShow = nullptr;

void DropTexture() {
    SDL_DestroyTexture(g_texture);
    g_texture = nullptr;
}
void UseSize(Size size) {
    if (size.width == g_size.width && size.height == g_size.height) return;
    DropTexture();
    g_size = size;
    SDL_SetRenderLogicalPresentation(g_renderer, size.width, size.height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
}
bool CopyIntoTexture(const Picture& picture) {
    if (!g_texture) {
        g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, picture.size.width, picture.size.height);
        if (!g_texture) return false;
        SDL_SetTextureScaleMode(g_texture, SDL_SCALEMODE_PIXELART);
        SDL_SetTextureBlendMode(g_texture, SDL_BLENDMODE_NONE);
    }
    return SDL_UpdateTexture(g_texture, nullptr, picture.pixels.data(), picture.size.width * static_cast<int>(sizeof(std::uint32_t)));
}
void Present() {
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(g_renderer);
    if (g_texture) SDL_RenderTexture(g_renderer, g_texture, nullptr, nullptr);
    SDL_RenderPresent(g_renderer);
}
}  // namespace

SDL_Window* ShownWindow() { return g_window; }
SDL_Renderer* ScreenRenderer() { return g_renderer; }

Corner CornerOfPicture() {
    Corner corner{};
    if (g_window && !g_isWhole) SDL_GetWindowPosition(g_window, &corner.x, &corner.y);
    return corner;
}
Size SizeOfPicture() { return g_size; }
Size SizeOfDesktop() {
    if (g_isWhole) return g_size;  // as if the screen had been set to the game's size
    const SDL_DisplayMode* const mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    constexpr Size kUsual{1920, 1080};
    return mode ? Size{mode->w, mode->h} : kUsual;
}
int BeatOfScreen() {
    const SDL_DisplayID display = g_window ? SDL_GetDisplayForWindow(g_window) : SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* const mode = SDL_GetCurrentDisplayMode(display);
    return mode ? static_cast<int>(std::lround(mode->refresh_rate)) : 0;
}

void OpenScreen(const Opening& opening) {
    CloseScreen();
    g_isWhole = opening.isWholeScreen;
    g_window = SDL_CreateWindow(opening.title, opening.size.width, opening.size.height, SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY | (g_isWhole ? SDL_WINDOW_FULLSCREEN : 0));
    g_renderer = g_window ? SDL_CreateRenderer(g_window, nullptr) : nullptr;
    if (!g_renderer) {
        SDL_Log("no window: %s", SDL_GetError());
        return;
    }
    if (!g_isWhole) SDL_SetWindowPosition(g_window, opening.corner.x, opening.corner.y);
    if (opening.icon) UseIcon(g_window, opening.icon);
    UseSize(opening.size);
    SDL_SetRenderVSync(g_renderer, g_waits);
}
void CloseScreen() {
    DropTexture();
    SDL_DestroyRenderer(g_renderer);
    SDL_DestroyWindow(g_window);
    g_renderer = nullptr;
    g_window = nullptr;
    g_size = {};
    g_isWhole = false;
}
void ShowScreen(bool takesFocus) {
    if (!g_window) return;
    SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, takesFocus ? "1" : "0");
    if (IsScreenMinimized()) SDL_RestoreWindow(g_window);
    SDL_ShowWindow(g_window);
    SDL_StartTextInput(g_window);
}
void HideScreen() { if (g_window) SDL_HideWindow(g_window); }
void MinimizeScreen() { if (g_window) SDL_MinimizeWindow(g_window); }
void RaiseScreen() { if (g_window) SDL_RaiseWindow(g_window); }
bool IsScreenMinimized() { return g_window && (SDL_GetWindowFlags(g_window) & SDL_WINDOW_MINIMIZED) != 0; }
void MoveScreen(Corner corner, Size size) {
    if (!g_window || g_isWhole) return;
    SDL_SetWindowPosition(g_window, corner.x, corner.y);
    SDL_SetWindowSize(g_window, size.width, size.height);
    UseSize(size);
}
void FillScreen(Size size) {
    if (!g_window) return;
    g_isWhole = true;
    SDL_SetWindowFullscreen(g_window, true);
    UseSize(size);
}
void LeaveScreen() {
    if (!g_window || !g_isWhole) return;
    g_isWhole = false;
    SDL_SetWindowFullscreen(g_window, false);
}

void WaitForScreen(bool waits) {
    if (waits == g_waits) return;
    g_waits = waits;
    if (g_renderer) SDL_SetRenderVSync(g_renderer, waits);
}
void ShowNow(const Picture& picture) {
    if (!g_renderer || picture.size.width == 0 || picture.size.height == 0) return;
    UseSize(picture.size);
    if (CopyIntoTexture(picture)) Present();
}
void ShowAgain() { if (g_renderer) Present(); }
void ShowSoon(void (*show)()) { g_toShow = show; }
void ShowWhatWaits() { if (const auto show = g_toShow.exchange(nullptr)) show(); }
}  // namespace portable
