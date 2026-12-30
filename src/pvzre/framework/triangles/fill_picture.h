#pragma once
// How a pixel of the picture is found and coloured.
#include <cstdint>

#include "framework/triangles/fill_formats.h"
#include "framework/triangles/fill_shared.h"

namespace pvzre {
constexpr int kFillOne = 0x10000, kFillHalf = 0x8000;
constexpr std::uint32_t kWholePart = 0xFFFF0000;

// The colour times three numbers, cut to 8 bits each.
inline std::uint32_t TimesColour(std::uint32_t colour, std::uint32_t red, std::uint32_t green, std::uint32_t blue) {
    return ((colour & kRed) * red & 0xFF000000 | (colour & kGreen) * green & 0xFF0000 | (colour & kBlue) * blue & 0xFF00) >> 8;
}
inline std::uint32_t TimesAlpha(std::uint32_t colour, std::uint32_t alpha) { return TimesColour(colour, alpha, alpha, alpha); }

// The pixel at a place; outside of the picture there is nothing.
inline std::uint32_t NearestPixel(const FillPicture& picture, std::int32_t u, std::int32_t v) {
    const std::uint32_t place = (static_cast<std::uint32_t>(v) >> 16) * picture.width + (static_cast<std::uint32_t>(u) >> 16);
    return place < picture.pixelCount ? picture.pixels[place] : 0;
}

// Four neighbours mixed by their distance; the colour comes out weighted with its alpha. At the last column and row the neighbour is the pixel itself.
inline std::uint32_t SmoothPixel(const FillPicture& picture, std::int32_t u, std::int32_t v) {
    std::uint32_t left = 0, top = 0, right = 0, below = 0;
    if (u > 0) {
        left = u & kWholePart;
        right = u >> 16 < static_cast<std::int32_t>(picture.width) - 1;
    }
    if (v > 0) {
        top = v & kWholePart;
        below = v >> 16 >= static_cast<std::int32_t>(picture.height) - 1 ? 0 : picture.width;
    }
    const std::uint32_t* const pixel = picture.pixels + ((top >> 16) * picture.width + (left >> 16));
    const std::uint32_t acrossRight = ((u - left) & 0xFFFE) + 1, acrossBelow = ((v - top) & 0xFFFE) + 1;  // never 0
    const std::uint32_t acrossLeft = kFillOne - acrossRight, acrossTop = kFillOne - acrossBelow;
    const std::uint32_t pixels[] = {pixel[0], pixel[right], pixel[below], pixel[below + right]};
    const std::uint32_t shares[] = {acrossLeft * acrossTop, acrossRight * acrossTop, acrossLeft * acrossBelow, acrossRight * acrossBelow};
    std::uint32_t red = 0, green = 0, blue = 0, alpha = 0;
    for (int i = 0; i < 4; ++i) {
        const std::uint32_t share = (shares[i] >> 16) * (pixels[i] >> 24) >> 16;
        red += (pixels[i] & kRed) * share;
        green += (pixels[i] & kGreen) * share;
        blue += (pixels[i] & kBlue) * share;
        alpha += share;
    }
    return (red & 0xFF000000 | green & 0xFF0000 | blue & 0xFF00) >> 8 | alpha << 24;
}
}  // namespace pvzre
