// The colours of a picture's clear pixels (re/drawing.md).
#include <algorithm>

#include "game/drawing/draw_picture_records.h"

namespace pvzre {
// The mean colour, without opacity, of those around a pixel that are not clear.
std::uint32_t Image_AverageNeighbours(PixelImage* image, const std::uint32_t* pixel, int x, int y) {
    constexpr std::uint32_t kOpacity = 0xFF000000;
    int red = 0, green = 0, blue = 0, count = 0;
    const auto take = [&](int right, int down) {
        const std::uint32_t colour = pixel[image->width * down + right];
        if (!(colour & kOpacity)) return;
        red += colour >> 16 & 0xFF;
        green += colour >> 8 & 0xFF;
        blue += colour & 0xFF;
        ++count;
    };
    for (int down = -1; down <= 1; ++down) {
        if (down == 0 || (y == 0 && down == -1) || (y == image->height - 1 && down == 1)) continue;  // those beside it do not count
        if (x != 0) take(-1, down);
        take(0, down);
        if (x != image->width - 1) take(1, down);
    }
    if (count == 0) return 0;
    const auto mean = [count](int sum) { return std::min(sum / count, 255); };
    return static_cast<std::uint32_t>((mean(red) << 8 | mean(green)) << 8 | mean(blue));
}
REPLACE(0x520F20, 0, Image_AverageNeighbours, s0, s1, s2, s3)

namespace {
struct StopWatch { char all[0x20]; };
ORIGINAL(0x5FCC90, void, StopWatch_Construct, (StopWatch* watch), REG(ecx, 0))
ORIGINAL(0x5FCD20, void, StopWatch_Start, (StopWatch* watch), REG(ecx, 0))
ORIGINAL(0x5FCD70, double, StopWatch_Read, (StopWatch* watch), REG(ecx, 0))
constexpr int kReadPixels = 0x68;
}  // namespace

// Clear pixels take the colour of their neighbours, so that a picture drawn smaller or larger has no dark edge.
void Image_FillEdges(void* picture) {
    PixelImage* const image = static_cast<PixelImage*>(picture);
    if (!image->pixels) return;
    CallVirtual<void>(image, kReadPixels);
    if (!image->hasAlpha) return;
    StopWatch watch;
    StopWatch_Construct(&watch);
    StopWatch_Start(&watch);
    std::uint32_t* pixel = image->pixels;
    for (int y = 0; y < image->height; ++y)
        for (int x = 0; x < image->width; ++x, ++pixel)
            if (!(*pixel & 0xFF000000)) *pixel = Image_AverageNeighbours(image, pixel, x, y);
    ++image->changes;
    if (static_cast<int>(StopWatch_Read(&watch)) > 0) StopWatch_Read(&watch);  // once written to a log
}
REPLACE_VOID(0x5210D0, 0, Image_FillEdges, edi)
}  // namespace pvzre
