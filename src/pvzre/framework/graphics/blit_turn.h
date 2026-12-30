#pragma once
// Turned pictures: which place of the source each pixel of the ground shows, and the mixture of the four pixels around it (re/framework_blits.md, "Turned").
#include <algorithm>

#include "framework/graphics/blit_stretch.h"

namespace pvzre {
ORIGINAL(0x6A2BA0, double, Turn_Cos, (double angle), STACK(1) STACK(0))
ORIGINAL(0x6A45D0, double, Turn_Sin, (double angle), STACK(1) STACK(0))

RectDouble* RectDouble_Intersection(const RectDouble* a, RectDouble* shared, const RectDouble* b);
bool MemoryImage_GetRotatedBounds(MemoryPicture* ground, const float* x, const float* y, const Rect* part, const Rect* clip, double angle, RectDouble* bounds, float centreX, float centreY);
void MemoryImage_BltRotated(MemoryPicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, double angle, float centreX, float centreY);

// Four pixels as one: alpha 0 to 255, colours times alpha with 8 bits behind the point.
struct FourMixed { std::uint32_t alpha, red, green, blue; };

struct Turn {
    float x, y;
    const Rect& part;
    RectDouble bounds;
    double angle;
    float centreX, centreY;
};

constexpr int kTurnOne = 0x10000;  // places and shares have 16 bits behind the point

// Leaves out the points of a row that would be read beyond the edges of the part. False: nothing is left.
inline bool KeepInside(int at, int step, int size, int highest, int& first, int& last) {
    const int end = size << 16;
    if (step <= -1) {
        if (at >> 16 < 0) return false;
        first = std::max(first, (end - 0x27FFF - at) / step);
        last = std::min(last, (highest - at) / step);
    } else if (step >= 1) {
        if (at >> 16 >= size - 1) return false;
        first = std::max(first, (kTurnOne - at) / step);
        last = std::min(last, (end - 0x17FFF - at) / step);
    } else if (at < 0 || at >= (size - 1) << 16) return false;
    return true;
}
// Which share of its alpha each of the four gives; all of it, or times the alpha of the whole.
template <class Pixels> FourMixed MixFour(Pixels from, int width, int x, int y, int alpha) {
    const std::uint32_t right = (x & 0xFFFE) + 1, down = (y & 0xFFFE) + 1, left = kTurnOne - right, up = kTurnOne - down;
    const int at = (y >> 16) * width + (x >> 16);
    const std::uint32_t pixels[] = {from[at], from[at + 1], from[at + width], from[at + width + 1]}, parts[] = {left * up >> 16, up * right >> 16, left * down >> 16, right * down >> 16};
    FourMixed sum{};
    for (int i = 0; i < 4; ++i) {
        std::uint32_t share = (pixels[i] >> 24) * parts[i] >> 16;
        if (alpha >= 0) share = share * alpha >> 8;
        sum.alpha += share;
        sum.red += (pixels[i] >> 16 & 0xFF) * share;
        sum.green += (pixels[i] >> 8 & 0xFF) * share;
        sum.blue += (pixels[i] & 0xFF) * share;
    }
    return sum;
}
constexpr int kNoAlpha = -1;

// `draw(pixel, mixed)` for every pixel that shows something of the source.
template <class Word, class Pixels, class Draw> void EachTurned(const SurfaceGround<Word>& ground, Pixels from, int fromWidth, const Turn& t, int alpha, const Draw& draw) {
    const double cosine = Turn_Cos(t.angle), sine = Turn_Sin(t.angle);
    const int stepX = static_cast<int>(cosine * kTurnOne), stepY = static_cast<int>(sine * kTurnOne);
    const int left = static_cast<int>(t.bounds.x), top = static_cast<int>(t.bounds.y);
    Word* row = ground.At(left, top);
    for (int j = 0; j < t.bounds.height; ++j, row += ground.rowWords) {
        const float across = static_cast<float>(static_cast<double>(left) - t.centreX - t.x), down = static_cast<float>(static_cast<double>(top + j) - t.centreY - t.y);
        int x = static_cast<int>((across * cosine - down * sine + t.centreX) * kTurnOne), y = static_cast<int>((down * cosine + across * sine + t.centreY) * kTurnOne);
        int first = 0, last = static_cast<int>(t.bounds.width - 1.0);
        constexpr int kHighestAcross = 0x7FFF, kHighestDown = 0;  // the two ways differ here
        if (!KeepInside(x, stepX, t.part.width, kHighestAcross, first, last) || !KeepInside(y, stepY, t.part.height, kHighestDown, first, last)) continue;
        x += first * stepX;
        y += first * stepY;
        for (int i = first; i <= last; ++i, x += stepX, y += stepY) draw(row[i], MixFour(from, fromWidth, x, y, alpha));
    }
}
}  // namespace pvzre
