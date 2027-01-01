// Stretching in memory: the seen part, quickly by the nearest pixel, or smoothly in two passes (re/framework_pixels.md).
#include <cmath>
#include <cstring>

#include "framework/tables/picture_tables.h"
#include "framework/graphics/blit_stretch.h"

namespace pvzre {
Rect* Rect_Intersection(Rect* shared, const Rect* a, const Rect* b);

namespace {
// What of the picture lands in the clip. A mirrored one is seen from its other end.
template <bool isMirrored> bool Clip(const Rect& part, const Rect& clip, const Rect& where, RectDouble& seenPart, Rect& seen) {
    Rect_Intersection(&seen, &where, &clip);
    const double across = static_cast<double>(part.width) / where.width, down = static_cast<double>(part.height) / where.height;
    const int cutLeft = seen.x - where.x;
    const int first = isMirrored ? where.width - seen.width - cutLeft : cutLeft;
    seenPart = {first * across + part.x, (seen.y - where.y) * down + part.y, (seen.width - where.width) * across + part.width, (seen.height - where.height) * down + part.height};
    return seenPart.width > 0 && seenPart.height > 0;
}
// A colour with alpha over a pixel that may be half clear itself; colours are cut as the two ways do it.
struct Mixed { std::uint32_t whole, part, rest; };
Mixed MixAlpha(std::uint32_t ground, std::uint32_t alpha) {
    const std::uint32_t under = ground >> 24, whole = (255 - under) * alpha / 255 + under, part = alpha * 255 / whole;
    return {whole, part, 256 - part};
}
}  // namespace

// The rectangle is made anew from 0, 0 by the original; its place comes from `where` all the same.
bool MemoryImage_ClipStretch(MemoryPicture*, const Rect* part, const Rect* clip, const Rect* where, RectDouble* seenPart, Rect* seenWhere) { return Clip<false>(*part, *clip, *where, *seenPart, *seenWhere); }
REPLACE(0x5B31B0, 20, MemoryImage_ClipStretch, ecx, s0, s1, s2, s3, s4)
bool MemoryImage_ClipStretchMirror(MemoryPicture*, const Rect* part, const Rect* clip, const Rect* where, RectDouble* seenPart, Rect* seenWhere) { return Clip<true>(*part, *clip, *where, *seenPart, *seenWhere); }
REPLACE(0x5B3330, 20, MemoryImage_ClipStretchMirror, ecx, s0, s1, s2, s3, s4)

// Draws only in white.
void MemoryImage_FastStretchBlt(MemoryPicture* ground, Picture* source, const Rect* where, const RectDouble* part, const Colour* colour, BlitMode) {
    source->isDrawn = true;
    if (MemoryPicture* const picture = AsMemoryPicture(source)) {
        std::uint32_t* row = CallVirtual(ground, &MemoryPictureTable::GetBits) + where->y * ground->width + where->x;
        const std::uint32_t* const from = CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetBits);
        const double across = part->width / where->width, down = part->height / where->height;
        if (IsSame(*colour, g_white)) {
            double y = part->y;
            for (int j = 0; j < where->height; ++j, y += down, row += ground->width) {
                double x = part->x;
                for (int i = 0; i < where->width; ++i, x += across) {
                    const std::uint32_t pixel = from[static_cast<int>(x) + static_cast<int>(y) * picture->width], under = row[i];
                    if (pixel >> 24 == 0) continue;
                    const Mixed m = MixAlpha(under, pixel >> 24);
                    const auto mix = [&](std::uint32_t mask) { return (((under & mask) * m.rest >> 8) + ((pixel & mask) * m.part >> 8)) & mask; };
                    row[i] = m.whole << 24 | mix(0xFF) | mix(0xFF00) | mix(0xFF0000);
                }
            }
        }
    }
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5BA380, 20, MemoryImage_FastStretchBlt, ecx, s0, s1, s2, s3, s4)

namespace {
constexpr int kChannels = 4;               // blue, green, red, alpha
constexpr int kEdge = 4;                   // spare points around the result
constexpr int kAcrossOne = 257, kDownOne = 256;  // 255 times both is a colour in the upper 16 bits

// One point of the smaller picture and where it lands in the bigger one: in one or two neighbours, with what share.
struct Landing { int first, second, firstShare, secondShare; };
Landing Shrunk(int i, double ratio, double start, int one) {
    const double from = i * ratio + start, to = from + ratio;
    const int first = static_cast<int>(std::floor(from)), second = static_cast<int>(std::floor(to));
    if (first == second) return {first, second, static_cast<int>(one * ratio), 0};
    return {first, second, static_cast<int>((second - from) * one), static_cast<int>((to - second) * one)};
}
// The other way round: which two points make one of the bigger picture.
Landing Grown(double at, int one) {
    const int first = static_cast<int>(at), share = static_cast<int>((1.0 - (at - first)) * one);
    return {first, first + 1, share, one - share};
}
double GrowStep(double size, int points) { return points == 1 ? size / points : (size - 1.0) / (points - 1); }

template <class Pixels> void StretchAcross(Pixels from, int fromWidth, int x, int columns, int rows, double at0, double width, std::uint32_t* sums, int points, int to) {
    const auto channel = [](std::uint32_t pixel, int k) { return pixel >> 8 * k & 0xFF; };
    if (to <= width) {
        const double ratio = to / width, first = (x - at0) * ratio + 1.0;
        for (int i = 0; i < columns; ++i) {
            const Landing at = Shrunk(i, ratio, first, kAcrossOne);
            for (int j = 0; j < rows; ++j)
                for (int k = 0; k < kChannels; ++k) {
                    const std::uint32_t colour = channel(from[j * fromWidth + x + i], k);
                    std::uint32_t* const row = sums + j * points * kChannels + k;
                    row[at.first * kChannels] += colour * at.firstShare;
                    if (at.first != at.second) row[(at.first + 1) * kChannels] += colour * at.secondShare;
                }
        }
        return;
    }
    const double step = GrowStep(width, to);
    for (int i = 1; i < points - 1; ++i) {
        const Landing at = Grown((i - 1) * step + at0, kAcrossOne);
        for (int j = 0; j < rows; ++j)
            for (int k = 0; k < kChannels; ++k) sums[(j * points + i) * kChannels + k] = channel(from[j * fromWidth + at.first], k) * at.firstShare + channel(from[j * fromWidth + at.second], k) * at.secondShare;
    }
}
void StretchDown(const std::uint32_t* from, int rows, double at0, int y, double height, std::uint32_t* sums, int points, int to) {
    const int rowSize = points * kChannels;
    if (to <= height) {
        const double ratio = to / height, first = (y - at0) * ratio + 1.0;
        for (int j = 0; j < rows; ++j, from += rowSize) {
            const Landing at = Shrunk(j, ratio, first, kDownOne);
            for (int k = 0; k < rowSize; ++k) {
                sums[at.first * rowSize + k] += at.firstShare * from[k];
                if (at.first != at.second) sums[at.second * rowSize + k] += at.secondShare * from[k];
            }
        }
        return;
    }
    const double step = GrowStep(height, to);
    for (int j = 1; j < to + 1; ++j) {
        const Landing at = Grown((j - 1) * step + (at0 - static_cast<int>(at0)), kDownOne);
        const std::uint32_t *const upper = from + at.first * rowSize, *const lower = at.first == rows - 1 ? upper : upper + rowSize;
        for (int k = kChannels; k < rowSize - kChannels; ++k) sums[j * rowSize + k] = at.firstShare * upper[k] + at.secondShare * lower[k];
    }
}
}  // namespace

// Colour and mode are not looked at.
void MemoryImage_SlowStretchBlt(MemoryPicture* ground, Picture* source, const Rect* where, const RectDouble* part, const Colour*, BlitMode) {
    source->isDrawn = true;
    const std::uint32_t* const firstBits = CallVirtual<const std::uint32_t*>(ground, &MemoryPictureTable::GetBits);
    (void)firstBits;  // for its effect alone: they are asked for again below
    MemoryPicture* const picture = AsMemoryPicture(source);
    if (!picture) return;
    const std::uint32_t* const pixels = picture->colours ? nullptr : CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetBits);
    std::uint32_t* const bits = CallVirtual(ground, &MemoryPictureTable::GetBits);
    int x = static_cast<int>(std::floor(part->x)), y = static_cast<int>(std::floor(part->y));
    int columns = static_cast<int>(std::ceil(part->x - x + part->width)), rows = static_cast<int>(std::ceil(part->y - y + part->height));
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + columns > picture->width) columns = picture->width - x;
    if (y + rows > picture->height) rows = picture->height - y;
    if (columns <= 0 || rows <= 0) return;

    const int points = where->width + kEdge, lines = where->height + kEdge, first = y * picture->width;
    std::uint32_t* across = NewBlock<std::uint32_t>(points * rows * kChannels);
    std::memset(across, 0, points * rows * kChannels * sizeof(std::uint32_t));
    const auto stretch = [&](auto from) { StretchAcross(from, picture->width, x, columns, rows, part->x, part->width, across, points, where->width); };
    if (picture->colours) stretch(NumberedPixels{picture->numbers + first, picture->colours});
    else stretch(PlainPixels{pixels + first});
    std::uint32_t* down = NewBlock<std::uint32_t>(points * lines * kChannels);
    std::memset(down, 0, points * lines * kChannels * sizeof(std::uint32_t));
    StretchDown(across, rows, part->y, y, part->height, down, points, where->height);

    for (int j = 0; j < where->height; ++j) {
        std::uint32_t* const to = bits + (where->y + j) * ground->width + where->x;
        const std::uint32_t* sum = down + ((j + 1) * points + 1) * kChannels;
        for (int i = 0; i < where->width; ++i, sum += kChannels) {
            const std::uint32_t alpha = sum[3] >> 16;
            if (alpha == 0) continue;  // before the ground is looked at: there may be none
            const std::uint32_t under = to[i];
            const Mixed m = MixAlpha(under, alpha);
            const auto mix = [&](int k) { const std::uint32_t mask = 0xFFu << 8 * k; return ((under & mask) * m.rest >> 8 & mask) + (((sum[k] >> 16) * m.part >> 8) << 8 * k); };
            to[i] = m.whole << 24 | mix(0) | mix(1) | mix(2);
        }
    }
    FreeBlock(down);
    FreeBlock(across);
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5B7B80, 20, MemoryImage_SlowStretchBlt, ecx, s0, s1, s2, s3, s4)

void MemoryImage_StretchBlt(MemoryPicture* ground, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast) {
    source->isDrawn = true;
    Rect seen{};
    RectDouble seenPart{};
    if (!MemoryImage_ClipStretch(ground, part, clip, where, &seenPart, &seen)) return;
    if (isFast) MemoryImage_FastStretchBlt(ground, source, &seen, &seenPart, colour, mode);
    else MemoryImage_SlowStretchBlt(ground, source, &seen, &seenPart, colour, mode);
}
REPLACE_VOID(0x5BA5F0, 28, MemoryImage_StretchBlt, ecx, s0, s1, s2, s3, s4, s5, s6)
}  // namespace pvzre
