// Fonts of the system. The game shows them only in views for its makers, so SDL's small letters are good enough for all of them.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "portable/alphabet.h"
#include "portable/canvas.h"
#include "portable/functions.h"

namespace portable {
namespace {
constexpr int kSide = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;

// Everything that a canvas can have chosen.
struct Thing { virtual ~Thing() = default; };
struct Font : Thing {
    int height;
    explicit Font(int height) : height(height) {}
    int Times() const { return std::max(1, static_cast<int>(std::lround(static_cast<double>(height) / kSide * 0.7))); }  // the letters fill most of a line
};
struct Brush : Thing {
    std::uint32_t colour;
    explicit Brush(std::uint32_t colour) : colour(colour) {}
};
struct Bitmap : Thing {
    std::vector<std::uint32_t> pixels;
    Size size;
    explicit Bitmap(Size size) : pixels(static_cast<std::size_t>(size.width) * size.height), size(size) {}
};
Font g_usualFont(13);

void* GetCanvas(void*) { return new Canvas(nullptr, {}); }  // the window's: only to measure
int DeleteCanvas(Canvas* canvas) {
    delete canvas;
    return 1;
}
int ReleaseCanvas(void*, Canvas* canvas) { return DeleteCanvas(canvas); }
void* MakeCanvas(void*) { return new Canvas(nullptr, {}); }

Font* FontOf(const Canvas* canvas) { return canvas->font ? static_cast<Font*>(canvas->font) : &g_usualFont; }
void* Choose(Canvas* canvas, Thing* thing) {
    if (auto* const font = dynamic_cast<Font*>(thing)) {
        Font* const before = FontOf(canvas);
        canvas->font = font;
        return static_cast<Thing*>(before);
    }
    if (auto* const bitmap = dynamic_cast<Bitmap*>(thing)) {
        void* const before = canvas->bitmap;
        canvas->bitmap = static_cast<Thing*>(bitmap);
        canvas->pixels = bitmap->pixels.data();
        canvas->size = bitmap->size;
        return before;
    }
    return nullptr;  // as before a bitmap was chosen
}
int Delete(Thing* thing) {
    if (thing != &g_usualFont) delete thing;
    return 1;
}

void* MakeFont(Word height, Word, Word, Word, Word, Word, Word, Word, Word, Word, Word, Word, Word, const char*) { return static_cast<Thing*>(new Font(std::abs(static_cast<int>(height)))); }
struct FontRecord { int height; char rest[0x38]; };  // as the game copies it
void* MakeFontAs(const FontRecord* record) { return static_cast<Thing*>(new Font(std::abs(record->height))); }
int Describe(Thing* thing, int size, FontRecord* record) {
    const auto* const font = dynamic_cast<const Font*>(thing);
    if (!font || size < static_cast<int>(sizeof record->height)) return 0;
    std::memset(record, 0, static_cast<std::size_t>(size));
    record->height = font->height;
    return size;
}
struct Metrics { int height, above, below; };
int Measure(const Canvas* canvas, Metrics* metrics) {
    const int height = FontOf(canvas)->height, below = height / 5;
    *metrics = {height, height - below, below};
    return 1;
}
int WidthOf(const Canvas* canvas, int letters) { return letters * kSide * FontOf(canvas)->Times(); }
int LengthOf(const char* text, int length) { return length < 0 ? static_cast<int>(std::strlen(text)) : length; }
int MeasureText(const Canvas* canvas, const char* text, int length, Size* size) {
    *size = {WidthOf(canvas, LengthOf(text, length)), FontOf(canvas)->height};
    return 1;
}
struct Edges { int left, top, right, bottom; };
int MeasureLine(const Canvas* canvas, const char* text, int length, Edges* room, int, void*) {  // the game only asks for the size
    room->right = room->left + WidthOf(canvas, LengthOf(text, length));
    room->bottom = room->top + FontOf(canvas)->height;
    return FontOf(canvas)->height;
}
int Write(const Canvas* canvas, int x, int y, const char* text, int length) {
    if (!canvas->pixels) return 0;
    SDL_Surface* const surface = SDL_CreateSurfaceFrom(canvas->size.width, canvas->size.height, SDL_PIXELFORMAT_XRGB8888, canvas->pixels, canvas->size.width * static_cast<int>(sizeof(std::uint32_t)));
    SDL_Renderer* const pen = surface ? SDL_CreateSoftwareRenderer(surface) : nullptr;
    if (pen) {
        const auto times = static_cast<float>(FontOf(canvas)->Times());
        if (canvas->isCut) {
            const SDL_Rect inside{canvas->cut.x, canvas->cut.y, canvas->cutSize.width, canvas->cutSize.height};
            SDL_SetRenderClipRect(pen, &inside);
        }
        SDL_SetRenderScale(pen, times, times);
        SDL_SetRenderDrawColor(pen, static_cast<Uint8>(canvas->colour), static_cast<Uint8>(canvas->colour >> 8), static_cast<Uint8>(canvas->colour >> 16), SDL_ALPHA_OPAQUE);
        SDL_RenderDebugText(pen, static_cast<float>(x) / times, static_cast<float>(y) / times, ToUtf8({text, static_cast<std::size_t>(length)}).c_str());
        SDL_RenderPresent(pen);
        SDL_DestroyRenderer(pen);
    }
    SDL_DestroySurface(surface);
    return pen != nullptr;
}

int SetGround(Canvas*, int) { return 1; }
std::uint32_t SetColour(Canvas* canvas, std::uint32_t colour) { return std::exchange(canvas->colour, colour); }
int CutOff(Canvas* canvas, int left, int top, int right, int bottom) {
    canvas->isCut = true;
    canvas->cut = {left, top};
    canvas->cutSize = {right - left, bottom - top};
    return 1;
}
struct BitmapRecord { std::uint32_t size; int width, height; };
void* MakeBitmap(Canvas*, const BitmapRecord* record, int, void** pixels, void*, int) {
    auto* const bitmap = new Bitmap({record->width, std::abs(record->height)});
    *pixels = bitmap->pixels.data();
    return static_cast<Thing*>(bitmap);
}
void* StockThing(int which) {
    constexpr int kWhite = 0;
    static Brush white(0xFFFFFF), black(0);
    return static_cast<Thing*>(which == kWhite ? &white : &black);
}
int Fill(Canvas* canvas, const Edges* area, Thing* brush) {
    for (int y = std::max(area->top, 0); y < std::min(area->bottom, canvas->size.height); ++y)
        for (int x = std::max(area->left, 0); x < std::min(area->right, canvas->size.width); ++x) canvas->pixels[y * canvas->size.width + x] = dynamic_cast<const Brush&>(*brush).colour;
    return 1;
}
int AbilityOf(Canvas*, int which) {
    constexpr int kDotsAcross = 88, kDotsDown = 90, kBitsAPixel = 12, kUsualDots = 96;
    return which == kDotsAcross || which == kDotsDown ? kUsualDots : which == kBitsAPixel ? 32 : 0;
}
}  // namespace

Functions LetterFunctions() {
    static const Named kFunctions[] = {
        {"GetDC", GetCanvas}, {"ReleaseDC", ReleaseCanvas}, {"CreateCompatibleDC", MakeCanvas}, {"DeleteDC", DeleteCanvas}, {"SelectObject", Choose}, {"DeleteObject", Delete}, {"GetObjectA", Describe},
        {"CreateFontA", MakeFont}, {"CreateFontIndirectA", MakeFontAs}, {"GetTextMetricsA", Measure}, {"GetTextExtentPoint32A", MeasureText}, {"DrawTextExA", MeasureLine}, {"TextOutA", Write},
        {"SetBkMode", SetGround}, {"SetTextColor", SetColour}, {"IntersectClipRect", CutOff}, {"CreateDIBSection", MakeBitmap}, {"GetStockObject", StockThing}, {"FillRect", Fill}, {"GetDeviceCaps", AbilityOf},
    };
    return kFunctions;
}
}  // namespace portable
