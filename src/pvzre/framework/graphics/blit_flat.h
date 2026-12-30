#pragma once
// One colour onto a pixel: over or added, by the masks of the ground.
#include "framework/graphics/blit_line.h"
#include "framework/graphics/blit_surface_sums.h"

namespace pvzre {
constexpr ColourMasks kMemoryMasks{0xFF0000, 0xFF00, 0xFF};

// What is added to a sum before it is cut: rectangles add the whole mask, so that 255 stays the brightest; lines add half of it.
enum class Rounding { none, half, whole };
constexpr std::uint32_t Added(Rounding r, std::uint32_t mask) { return r == Rounding::none ? 0 : r == Rounding::half ? mask >> 1 : mask; }

// The colour's share is worked out once.
struct FlatOver {
    ColourMasks masks;
    std::uint32_t colour = 0, rest = 0;
    Rounding onGround = Rounding::none;
    // One of 0 to 255 to the size of its mask.
    static std::uint32_t Sized(int value, std::uint32_t mask, Rounding r) { return (value * mask + Added(r, mask)) >> 8 & mask; }
    static FlatOver Solid(const ColourMasks& m, const Colour& c, Rounding r) { return {m, Sized(c.red, m.red, r) | Sized(c.green, m.green, r) | Sized(c.blue, m.blue, r)}; }
    static FlatOver Mixed(const ColourMasks& m, const Colour& c, int added, Rounding onColour, Rounding onGround) {
        const auto part = [&](int value, std::uint32_t mask) { return Sized((value * c.alpha + added) >> 8, mask, onColour); };
        return {m, part(c.red, m.red) + part(c.green, m.green) + part(c.blue, m.blue), static_cast<std::uint32_t>(256 - c.alpha), onGround};
    }
    template <class Word> Word operator()(Word ground) const {
        if (rest == 0) return static_cast<Word>(colour);
        const auto under = [&](std::uint32_t mask) { return ((ground & mask) * rest + Added(onGround, mask)) >> 8 & mask; };
        return static_cast<Word>(colour + under(masks.red) + under(masks.green) + under(masks.blue));
    }
};
// A hard line drawn over, on a surface or in memory; `more` is part of every pixel.
template <class Word> void DrawLineOver(const SurfaceGround<Word>& ground, const Line& line, const ColourMasks& masks, const Colour& colour, std::uint32_t more = 0) {
    const bool isSolid = colour.alpha == 255;
    FlatOver sum = isSolid ? FlatOver::Solid(masks, colour, Rounding::half) : FlatOver::Mixed(masks, colour, 0x80, Rounding::half, Rounding::half);
    sum.colour |= more;
    if (sizeof(Word) == 4 && !isSolid) WalkLine<LineStart::alwaysAcross>(ground, line, sum);
    else WalkLine<LineStart::shortSide>(ground, line, sum);
}
struct FlatAdded {
    ColourMasks masks;
    ScreenColours colours;
    AddingTables tables;
    std::uint32_t red, green, blue;
    FlatAdded(const SurfacePicture* ground, const Colour& c) : masks(MasksOf(ground)), colours(ground->screen->colours), tables(ground->screen) {
        const auto part = [&](int value, int i) { return static_cast<std::uint32_t>(value * c.alpha / 255 >> (8 - colours.widths[i])); };
        red = part(c.red, 0), green = part(c.green, 1), blue = part(c.blue, 2);
    }
    template <class Word> Word operator()(Word ground) const {
        const auto add = [&](std::uint32_t mask, int i, const std::uint32_t* table, std::uint32_t more) { return table[((ground & mask) >> colours.shifts[i]) + more] << colours.shifts[i]; };
        return static_cast<Word>(add(masks.red, 0, tables.red, red) | add(masks.green, 1, tables.green, green) | add(masks.blue, 2, tables.blue, blue));
    }
};
}  // namespace pvzre
