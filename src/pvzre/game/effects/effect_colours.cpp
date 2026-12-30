// Colours put together, and pictures made ready for smooth edges (re/drawing.md).
#include <algorithm>
#include <cstdlib>

#include "game/effects/animation_shared.h"

namespace pvzre {
namespace effects {
namespace {
constexpr int kBrightest = 255;
int InRange(int part) { return std::clamp(part, 0, kBrightest); }
}  // namespace

// Grey, from full light down to a fifth of it and back.
Colour* Colour_Flash(Colour* result, int period, int now) {
    constexpr int kDarkest = 55, kUpToFull = 200;
    const int half = period / 2, grey = InRange(std::abs(half - now % period) * kUpToFull / half + kDarkest);
    *result = {grey, grey, grey, kBrightest};
    return result;
}
REPLACE(0x5213C0, 0, Colour_Flash, edi, esi, s0)

Colour* Colour_Add(Colour* result, const Colour* a, const Colour* b) {
    *result = {InRange(b->red + a->red), InRange(b->green + a->green), InRange(b->blue + a->blue), InRange(b->alpha + a->alpha)};
    return result;
}
REPLACE(0x521420, 0, Colour_Add, esi, edi, ebx)

// Both as parts of full light.
int Color_Multiply(int a, int b) { return InRange(a * b / kBrightest); }
REPLACE(0x5214C0, 0, Color_Multiply, eax, s0)

Colour* Colour_Multiply(Colour* result, const Colour* a, const Colour* b) {
    *result = {Color_Multiply(a->red, b->red), Color_Multiply(a->green, b->green), Color_Multiply(a->blue, b->blue), Color_Multiply(a->alpha, b->alpha)};
    return result;
}
REPLACE(0x5214F0, 0, Colour_Multiply, esi, edi, ebx)

struct PixelPicture { union { char all[0x54];
    void* table;
    AT(0x24, int, width);
    AT(0x28, int, height);
    AT(0x38, std::uint32_t*, pixels);
    AT(0x3C, int, changes);
    AT(0x51, bool, hasInvisible);
}; };

// The mean colour of the visible ones among the six pixels above and below; those beside it do not count. Alpha 0.
std::uint32_t Image_AverageNeighbours(const PixelPicture* picture, const std::uint32_t* pixel, int x, int y) {
    constexpr std::uint32_t kAlpha = 0xFF000000;
    int red = 0, green = 0, blue = 0, count = 0;
    for (int down : {-1, 1}) {
        for (int across = -1; across <= 1; ++across) {
            if (across < 0 && x == 0) continue;
            if (across > 0 && x == picture->width - 1) continue;
            if ((down < 0 && y == 0) || (down > 0 && y == picture->height - 1)) continue;
            const std::uint32_t near = pixel[picture->width * down + across];
            if (!(near & kAlpha)) continue;
            red += near >> 16 & 0xFF;
            green += near >> 8 & 0xFF;
            blue += near & 0xFF;
            ++count;
        }
    }
    if (count == 0) return 0;
    const auto mean = [&](int sum) { return static_cast<std::uint32_t>(std::min(sum / count, kBrightest)); };
    return mean(red) << 16 | mean(green) << 8 | mean(blue);
}
REPLACE(0x520F20, 0, Image_AverageNeighbours, s0, s1, s2, s3)

// Invisible pixels take the colour of their surroundings: a picture that is stretched mixes them with the visible ones.
void Image_FillEdges(PixelPicture* picture) {
    constexpr int kFetchPixels = 0x68;
    constexpr std::uint32_t kAlpha = 0xFF000000;
    if (!picture->pixels) return;
    CallVirtual<void>(picture, kFetchPixels);
    if (!picture->hasInvisible) return;
    std::uint32_t* pixel = picture->pixels;
    for (int y = 0; y < picture->height; ++y) {
        for (int x = 0; x < picture->width; ++x, ++pixel) if (!(*pixel & kAlpha)) *pixel = Image_AverageNeighbours(picture, pixel, x, y);
    }
    ++picture->changes;
}
REPLACE_VOID(0x5210D0, 0, Image_FillEdges, edi)
}  // namespace effects
}  // namespace pvzre
