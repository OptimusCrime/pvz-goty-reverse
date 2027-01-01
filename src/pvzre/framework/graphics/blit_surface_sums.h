#pragma once
// How a pixel of a picture and one of a surface become one, for every layout (re/framework_blits.md, "The sums"). The picture's pixels are in the layout already, colours times alpha, alpha in the upper byte.
#include <type_traits>

#include "framework/graphics/blit_surface.h"

namespace pvzre {
struct ColourMasks { std::uint32_t red, green, blue; };
inline ColourMasks MasksOf(const SurfacePicture* p) { return {p->description.red, p->description.green, p->description.blue}; }

// 565 and 555 with room between the colours, so that all three are mixed at once.
constexpr std::uint32_t kSpread565 = 0x7E0F81F, kSpread555 = 0x3E07C1F;
constexpr std::uint32_t Spread(std::uint32_t pixel, std::uint32_t spread) { return ((pixel & 0xFFFF) | pixel << 16) & spread; }
constexpr std::uint32_t Folded(std::uint32_t pixel) { return pixel >> 16 | pixel; }
template <class Word> std::uint32_t SpreadFor(const ColourMasks& masks) { return sizeof(Word) == 4 ? 0 : masks.green == 0x7E0 ? kSpread565 : masks.green == 0x3E0 ? kSpread555 : 0; }

// --- over, in the picture's own colours ---
template <class Word, std::uint32_t spread> struct OverSpread { Word operator()(Word ground, std::uint32_t pixel) const {
    const std::uint32_t alpha = pixel >> 24;
    if (alpha == 0) return ground;
    if (alpha == 255) return static_cast<Word>(pixel);
    const std::uint32_t under = Spread(ground, spread) * ((256 - alpha) >> 3) >> 5 & spread;
    return static_cast<Word>(Folded(under) + pixel);
} };
template <class Word> struct OverByMasks { ColourMasks masks; Word operator()(Word ground, std::uint32_t pixel) const {
    const std::uint32_t alpha = pixel >> 24, rest = 256 - alpha;
    if (alpha == 0) return ground;
    if (alpha == 255) return static_cast<Word>(pixel);
    const auto under = [&](std::uint32_t mask) { return (ground & mask) * rest >> 8 & mask; };
    if constexpr (sizeof(Word) == 4) return under(kRedBlue) + under(kGreen) + pixel;
    else return static_cast<Word>(under(masks.red) + under(masks.green) + under(masks.blue) + pixel);
} };

// --- over, times the colour of the whole; its colours are times its alpha here ---
struct WholeColour {
    std::uint32_t red, green, blue, alpha;
    explicit WholeColour(const Colour& c) : red(c.red * c.alpha / 255), green(c.green * c.alpha / 255), blue(c.blue * c.alpha / 255), alpha(c.alpha) {}
    bool IsGrey() const { return red == green && green == blue; }
    bool IsSolidFor(std::uint32_t pixel) const { return pixel >> 24 == 255 && alpha == 255; }
    std::uint32_t Rest(std::uint32_t pixel) const { return IsSolidFor(pixel) ? 0 : 256 - (pixel >> 24) * alpha / 255; }
};
template <class Word, std::uint32_t spread> struct OverGreySpread { WholeColour whole; Word operator()(Word ground, std::uint32_t pixel) const {
    if (pixel >> 24 == 0) return ground;
    const std::uint32_t rest = static_cast<std::int32_t>(whole.Rest(pixel)) >> 3;
    return static_cast<Word>(Folded((Spread(ground, spread) * rest + Spread(pixel, spread) * (whole.red >> 3)) >> 5 & spread));
} };
template <class Word> struct OverWhole { ColourMasks masks; WholeColour whole; Word operator()(Word ground, std::uint32_t pixel) const {
    if (pixel >> 24 == 0) return ground;
    const std::uint32_t rest = whole.Rest(pixel);
    const auto mix = [&](std::uint32_t mask, std::uint32_t colour) { return ((ground & mask) * rest + (pixel & mask) * colour) >> 8 & mask; };
    if (sizeof(Word) == 4 && whole.IsGrey()) return static_cast<Word>(mix(kRedBlue, whole.red) + mix(kGreen, whole.red));
    return static_cast<Word>(mix(masks.red, whole.red) + mix(masks.green, whole.green) + mix(masks.blue, whole.blue));
} };

// --- added: by the interface's tables, which stop at the brightest ---
struct AddingTables {
    const std::uint32_t *red, *green, *blue;
    explicit AddingTables(const ScreenInterface* screen) {
        const auto& limits = AllOf(screen).limits;
        red = reinterpret_cast<const std::uint32_t*>(limits[0]), green = reinterpret_cast<const std::uint32_t*>(limits[1]), blue = reinterpret_cast<const std::uint32_t*>(limits[2]);
    }
};
template <class Word, bool isWhite> struct AddedBySums { ColourMasks masks; ScreenColours colours; AddingTables tables; WholeColour whole; Word operator()(Word ground, std::uint32_t pixel) const {
    return (pixel & 0xFFFFFF) == 0 ? ground : Add(ground, pixel);
} Word Add(Word ground, std::uint32_t pixel) const {
    const auto add = [&](std::uint32_t mask, std::uint32_t shift, const std::uint32_t* table, std::uint32_t colour) {
        const std::uint32_t more = (pixel & mask) >> shift;
        return table[((ground & mask) >> shift) + (isWhite ? more : more * colour >> 8)] << shift;
    };
    return static_cast<Word>(add(masks.red, colours.shifts[0], tables.red, whole.red) | add(masks.green, colours.shifts[1], tables.green, whole.green) | add(masks.blue, colours.shifts[2], tables.blue, whole.blue));
} };

// --- pictures that change often: from their own pixels, nothing is worked out before ---
template <std::uint32_t spread> std::uint32_t PackedSpread(std::uint32_t p) {
    if constexpr (spread == kSpread565) return (p & 0xFC00) << 11 | p >> 8 & 0xF800 | p >> 3 & 31;
    else return (p & 0xF800) << 10 | p >> 9 & 0x7C00 | p >> 3 & 31;
}
template <std::uint32_t spread> struct RawSpread { std::uint16_t operator()(std::uint16_t ground, std::uint32_t pixel) const {
    const std::uint32_t under = Spread(ground, spread);
    return static_cast<std::uint16_t>(Folded(((PackedSpread<spread>(pixel) - under) * (pixel >> 27) >> 5) + under & spread));
} };
struct Raw32 { std::uint32_t operator()(std::uint32_t ground, std::uint32_t pixel) const {
    const auto mix = [&](std::uint32_t mask) { return (((pixel & mask) - (ground & mask)) * (pixel >> 24) >> 8) + (ground & mask) & mask; };
    return mix(kRedBlue) | mix(kGreen);
} };
template <class Word> struct RawByMasks { ColourMasks masks; Word operator()(Word ground, std::uint32_t pixel) const {
    const std::uint32_t alpha = pixel >> 24;
    const auto mix = [&](std::uint32_t mask, int shift) {
        const std::uint32_t colour = pixel >> shift & 255, share = sizeof(Word) == 2 ? colour * alpha * mask >> 8 : (colour * alpha >> 8) * mask;
        return (share + (ground & mask) * (256 - alpha) + (mask >> 1)) >> 8 & mask;
    };
    return static_cast<Word>(mix(masks.red, 16) + mix(masks.green, 8) + mix(masks.blue, 0));
} };

// Hands the right sum for drawing over to `draw`.
template <class Word, class Draw> void WithOver(const SurfacePicture* ground, const Colour& colour, const Draw& draw) {
    const ColourMasks masks = MasksOf(ground);
    const std::uint32_t spread = SpreadFor<Word>(masks);
    if (IsSame(colour, g_white)) {
        if (spread == kSpread565) draw(OverSpread<Word, kSpread565>{});
        else if (spread == kSpread555) draw(OverSpread<Word, kSpread555>{});
        else draw(OverByMasks<Word>{masks});
        return;
    }
    const WholeColour whole(colour);
    if (spread == kSpread565 && whole.IsGrey()) draw(OverGreySpread<Word, kSpread565>{whole});
    else if (spread == kSpread555 && whole.IsGrey()) draw(OverGreySpread<Word, kSpread555>{whole});
    else draw(OverWhole<Word>{masks, whole});
}
template <class Word, class Draw> void WithAdded(const SurfacePicture* ground, const Colour& colour, const Draw& draw) {
    const ColourMasks masks = MasksOf(ground);
    const ScreenColours& colours = ground->screen->colours;
    const AddingTables tables(ground->screen);
    const WholeColour whole(colour);
    if (IsSame(colour, g_white)) draw(AddedBySums<Word, true>{masks, colours, tables, whole});
    else draw(AddedBySums<Word, false>{masks, colours, tables, whole});
}
}  // namespace pvzre
