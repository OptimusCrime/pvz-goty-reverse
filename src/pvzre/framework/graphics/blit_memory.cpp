// Drawing on a picture in memory: over, added, rectangles (re/framework_pixels.md, "On a picture in memory").
#include "framework/tables/picture_tables.h"
#include "framework/graphics/blit_memory.h"
#include <algorithm>

namespace pvzre {
namespace {
constexpr std::uint32_t kWhole = 0xFF;

// Half see-through on see-through: the new alpha, and how much of 256 the upper pixel counts.
struct Shares { std::uint32_t alpha, upper, lower; };
Shares SharesOf(std::uint32_t groundAlpha, std::uint32_t alpha) {
    const std::uint32_t together = (kWhole - groundAlpha) * alpha / kWhole + groundAlpha, upper = kWhole * alpha / together;
    return {together, upper, 256 - upper};
}
std::uint32_t Scaled(std::uint32_t pixel, std::uint32_t share, std::uint32_t mask) { return (pixel & mask) * share >> 8; }

std::uint32_t OverWhite(std::uint32_t ground, std::uint32_t pixel) {
    if (pixel >> 24 == 0) return ground;
    const auto [alpha, upper, lower] = SharesOf(ground >> 24, pixel >> 24);
    const auto mix = [&](std::uint32_t mask) { return (Scaled(ground, lower, mask) + Scaled(pixel, upper, mask)) & mask; };
    return alpha << 24 | mix(kRedBlue) | mix(kGreen);
}
// All three colours of the whole are alike.
struct OverGrey { std::uint32_t grey, whole; std::uint32_t operator()(std::uint32_t ground, std::uint32_t pixel) const {
    const std::uint32_t own = (pixel >> 24) * whole / kWhole;
    if (own == 0) return ground;
    const auto [alpha, upper, lower] = SharesOf(ground >> 24, own);
    const std::uint32_t redBlue = Scaled(ground, lower, kRedBlue) + ((Scaled(pixel, grey, kRedBlue) & kRedBlue) * upper >> 8);
    const std::uint32_t green = Scaled(ground, lower, kGreen) + ((pixel & kGreen) * grey * upper >> 16);
    return alpha << 24 | (redBlue & kRedBlue) | (green & kGreen);
} };
struct OverColour { const Colour& colour; std::uint32_t operator()(std::uint32_t ground, std::uint32_t pixel) const {
    const std::uint32_t own = (pixel >> 24) * colour.alpha / kWhole;
    if (own == 0) return ground;
    const auto [alpha, upper, lower] = SharesOf(ground >> 24, own);
    const std::uint32_t blue = Scaled(ground, lower, 0xFF) + ((pixel & 0xFF) * upper * colour.blue >> 16);
    const std::uint32_t green = Scaled(ground, lower, 0xFF00) + ((pixel & 0xFF00) * upper * colour.green >> 16);
    const std::uint32_t red = Scaled(ground, lower, 0xFF0000) + (((pixel & 0xFF0000) * upper >> 8) * colour.red >> 8);
    return alpha << 24 | (blue & 0xFF) | (green & 0xFF00) | (red & 0xFF0000);
} };
// A partly clear pixel on solid ground.
std::uint32_t MixedOnSolid(std::uint32_t ground, std::uint32_t pixel) {
    const std::uint32_t alpha = pixel >> 24;
    const auto mix = [&](std::uint32_t mask) { return (Scaled(ground, 256 - alpha, mask) + Scaled(pixel, alpha, mask)) & mask; };
    return kSolid | mix(kRedBlue) | mix(kGreen);
}

// Colours times those of the whole and times alpha, each only where asked for.
template <bool isColoured, bool usesAlpha> struct Adding { const std::uint8_t* table; std::uint32_t red, green, blue; std::uint32_t operator()(std::uint32_t ground, std::uint32_t pixel) const {
    const auto add = [&](int shift, std::uint32_t colour) {
        const std::uint32_t mask = 0xFFu << shift;
        std::uint32_t more = pixel & mask;
        if (isColoured) more = more * colour >> 8;
        if (usesAlpha) more = more * (pixel >> 24) >> 8;
        return static_cast<std::uint32_t>(table[((ground & mask) + more) >> shift]) << shift;
    };
    return (ground & kSolid) | add(16, red) | add(8, green) | add(0, blue);
} };

template <class Pixels, class Sum> void EachPixel(MemoryPicture* ground, std::uint32_t* to, int fromWidth, Pixels from, const Rect& part, const Sum& sum) {
    for (int row = 0; row < part.height; ++row, to += ground->width, from = from.From(fromWidth))
        for (int i = 0; i < part.width; ++i) to[i] = sum(to[i], from[i]);
}
// On solid ground, by runs: how many pixels from here on are of one kind, solid, clear or in between, says the byte at each pixel. Where the picture is clear the ground is not touched.
template <class Pixels> void OverSolidGround(MemoryPicture* ground, std::uint32_t* to, int fromWidth, Pixels from, const std::uint8_t* runs, const Rect& part) {
    for (int row = 0; row < part.height; ++row, to += ground->width, from = from.From(fromWidth), runs += fromWidth)
        for (int i = 0; i < part.width;) {
            const int end = i + std::min<int>(runs[i], part.width - i);
            const std::uint32_t alpha = from[i] >> 24;
            if (alpha == 0) i = end;
            else if (alpha == kWhole) for (; i < end; ++i) to[i] = from[i];
            else for (; i < end; ++i) to[i] = MixedOnSolid(to[i], from[i]);
        }
}
std::uint32_t* PlaceIn(MemoryPicture* picture, int x, int y) { return CallVirtual(picture, &MemoryPictureTable::GetBits) + y * picture->width + x; }

template <class Pixels> void DrawOver(MemoryPicture* ground, std::uint32_t* to, MemoryPicture* picture, Pixels from, const Rect& part, const Colour& colour) {
    const auto each = [&](const auto& sum) { EachPixel(ground, to, picture->width, from, part, sum); };
    const bool isWhite = IsSame(colour, g_white);
    if (isWhite && !ground->isPartlyClear && !ground->hasClearPixels) {
        const std::uint8_t* const runs = CallVirtual<const std::uint8_t*>(picture, &MemoryPictureTable::GetRLAlphaData);  // worked out once and kept
        OverSolidGround(ground, to, picture->width, from, runs + part.y * picture->width + part.x, part);
    } else if (isWhite) each(OverWhite);
    else if (colour.red == colour.green && colour.green == colour.blue) each(OverGrey{static_cast<std::uint32_t>(colour.red), static_cast<std::uint32_t>(colour.alpha)});
    else each(OverColour{colour});
}
template <class Pixels> void DrawAdded(MemoryPicture* ground, std::uint32_t* to, MemoryPicture* picture, Pixels from, const Rect& part, const Colour& colour) {
    const auto each = [&](const auto& sum) { EachPixel(ground, to, picture->width, from, part, sum); };
    const std::uint8_t* const table = AddingTable(ground->app);
    const std::uint32_t red = colour.red * colour.alpha / 255, green = colour.green * colour.alpha / 255, blue = colour.blue * colour.alpha / 255;
    if (IsSame(colour, g_white)) picture->isPartlyClear ? each(Adding<false, true>{table}) : each(Adding<false, false>{table});
    else picture->isPartlyClear ? each(Adding<true, true>{table, red, green, blue}) : each(Adding<true, false>{table, red, green, blue});
}
// Looks at the source: pixels, or numbers of colours.
template <class Draw> void FromEither(MemoryPicture* ground, Picture* source, int x, int y, const Rect& part, const Draw& draw) {
    source->isDrawn = true;
    MemoryPicture* const picture = AsMemoryPicture(source);
    if (!picture) return;
    const int first = part.y * picture->width + part.x;
    if (!picture->colours) {
        const std::uint32_t* const pixels = CallVirtual(picture, &MemoryPictureTable::GetBits) + first;
        draw(PlaceIn(ground, x, y), picture, PlainPixels{pixels});
    } else {
        const NumberedPixels numbered{picture->numbers + first, picture->colours};
        draw(PlaceIn(ground, x, y), picture, numbered);
    }
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
}  // namespace

void MemoryImage_NormalBlt(MemoryPicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour) {
    FromEither(ground, source, x, y, *part, [&](std::uint32_t* to, MemoryPicture* picture, auto from) { DrawOver(ground, to, picture, from, *part, *colour); });
}
REPLACE_VOID(0x5B1950, 20, MemoryImage_NormalBlt, ecx, s0, s1, s2, s3, s4)

void MemoryImage_AdditiveBlt(MemoryPicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour) {
    FromEither(ground, source, x, y, *part, [&](std::uint32_t* to, MemoryPicture* picture, auto from) { DrawAdded(ground, to, picture, from, *part, *colour); });
}
REPLACE_VOID(0x5B0A90, 20, MemoryImage_AdditiveBlt, ecx, s0, s1, s2, s3, s4)

void MemoryImage_Blt(MemoryPicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode) {
    source->isDrawn = true;
    if (mode == BlitMode::over) MemoryImage_NormalBlt(ground, source, x, y, part, colour);
    else if (mode == BlitMode::added) MemoryImage_AdditiveBlt(ground, source, x, y, part, colour);
}
REPLACE_VOID(0x5B2E70, 24, MemoryImage_Blt, ecx, s0, s1, s2, s3, s4, s5)

// At a place with a fraction: turned by nothing.
void MemoryImage_BltF(MemoryPicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode) {
    source->isDrawn = true;
    CallVirtual(ground, &PictureTable::BltRotated, source, x, y, part, clip, colour, mode, 0.0, 0.0f, 0.0f);
}
REPLACE_VOID(0x5B2EE0, 28, MemoryImage_BltF, ecx, s0, s1, s2, s3, s4, s5, s6)

// The mode is not looked at: added gives the same.
void MemoryImage_FillRect(MemoryPicture* ground, const Rect* where, const Colour* colour, BlitMode) {
    const std::uint32_t pixel = AsPixel(*colour), alpha = pixel >> 24;
    std::uint32_t* const bits = CallVirtual(ground, &MemoryPictureTable::GetBits);
    for (int y = where->y; y < where->y + where->height; ++y) {
        std::uint32_t* const row = bits + y * ground->width + where->x;
        for (int i = 0; i < where->width; ++i) {
            if (alpha == kWhole) {
                row[i] = pixel;
                continue;
            }
            const Shares shares = SharesOf(row[i] >> 24, alpha);
            const auto mix = [&](std::uint32_t mask) { return ((row[i] & mask) * shares.lower + (pixel & mask) * shares.upper) >> 8 & mask; };
            row[i] = shares.alpha << 24 | mix(kRedBlue) | mix(kGreen);
        }
    }
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5B07A0, 12, MemoryImage_FillRect, ecx, s0, s1, s2)

void MemoryImage_ClearRect(MemoryPicture* ground, const Rect* where) {
    std::uint32_t* const bits = CallVirtual(ground, &MemoryPictureTable::GetBits);
    for (int y = where->y; y < where->y + where->height; ++y)
        for (int x = where->x; x < where->x + where->width; ++x) bits[y * ground->width + x] = 0;
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5B0980, 4, MemoryImage_ClearRect, ecx, s0)

void MemoryImage_Clear(MemoryPicture* ground) {
    std::uint32_t* const bits = CallVirtual(ground, &MemoryPictureTable::GetBits);
    if (!bits) return;
    for (int i = 0; i < ground->width * ground->height; ++i) bits[i] = 0;
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5B0A20, 0, MemoryImage_Clear, ecx)

// Rows of a shape, each pixel with its own cover. Slip: a pixel that is not covered does not move on in the ground, the rest of the row slides left.
void MemoryImage_FillScanLinesWithCoverage(MemoryPicture* ground, const CoveredRow* rows, int count, const Colour* colour, BlitMode, const std::uint8_t* covers, int coverX, int coverY, int coverWidth, int) {
    std::uint32_t* const bits = CallVirtual(ground, &MemoryPictureTable::GetBits);
    const std::uint32_t pixel = AsPixel(*colour);
    for (const CoveredRow* row = rows; row < rows + count; ++row) {
        std::uint32_t* to = bits + row->y * ground->width + row->x;
        const std::uint8_t* cover = covers + (row->y - coverY) * coverWidth + (row->x - coverX);
        for (int i = 0; i < row->width; ++i) {
            const int own = (cover[i] + 1) * colour->alpha >> 8;
            if (own <= 0) continue;
            const Shares shares = SharesOf(*to >> 24, own);
            const auto mix = [&](std::uint32_t mask) { return ((*to & mask) * shares.lower + (pixel & mask) * shares.upper) >> 8 & mask; };
            const std::uint32_t mixed = shares.alpha << 24 | mix(0xFF) | mix(0xFF00) | mix(0xFF0000);
            *to++ = mixed;
        }
    }
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5BAAD0, 36, MemoryImage_FillScanLinesWithCoverage, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)
}  // namespace pvzre
