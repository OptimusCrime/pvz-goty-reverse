// Colours: four numbers from 0 to 255, or packed into one as alpha, red, green, blue (re/framework_textures.md).
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
namespace {
constexpr int kByte = 0xFF;
constexpr bool Same(const Colour& a, const Colour& b) { return a.red == b.red && a.green == b.green && a.blue == b.blue && a.alpha == b.alpha; }
constexpr Colour Unpacked(int packed, int alpha) { return {packed >> 16 & kByte, packed >> 8 & kByte, packed & kByte, alpha}; }
}  // namespace

Colour* Color_Construct(Colour* colour) {
    *colour = {0, 0, 0, kOpaque};
    return colour;
}
REPLACE(0x567C90, 0, Color_Construct, ecx)

// Without alpha the colour is meant to be solid.
Colour* Color_ConstructFromInt(Colour* colour, int packed) {
    *colour = Unpacked(packed, packed >> 24 & kByte);
    if (colour->alpha == 0) colour->alpha = kOpaque;
    return colour;
}
REPLACE(0x567CD0, 4, Color_ConstructFromInt, ecx, s0)

Colour* Color_ConstructFromIntAlpha(Colour* colour, int packed, int alpha) {
    *colour = Unpacked(packed, alpha);
    return colour;
}
REPLACE(0x567D40, 8, Color_ConstructFromIntAlpha, ecx, s0, s1)

Colour* Color_ConstructRGB(Colour* colour, int red, int green, int blue) {
    *colour = {red, green, blue, kOpaque};
    return colour;
}
REPLACE(0x567D90, 12, Color_ConstructRGB, ecx, s0, s1, s2)

Colour* Color_ConstructFromInts(Colour* colour, const ColourRGB* parts) {
    *colour = {parts->red, parts->green, parts->blue, kOpaque};
    return colour;
}
REPLACE(0x567DD0, 4, Color_ConstructFromInts, ecx, s0)

int Color_ToInt(const Colour* colour) { return static_cast<int>(static_cast<unsigned>(colour->alpha) << 24 | static_cast<unsigned>(colour->red) << 16 | static_cast<unsigned>(colour->green) << 8 | static_cast<unsigned>(colour->blue)); }
REPLACE(0x567E40, 0, Color_ToInt, ecx)

bool Color_Equal(const Colour* a, const Colour* b) { return Same(*a, *b); }
REPLACE(0x567E70, 0, Color_Equal, s0, s1)

bool Color_NotEqual(const Colour* a, const Colour* b) { return !Same(*a, *b); }
REPLACE(0x567ED0, 0, Color_NotEqual, s0, s1)
}  // namespace pvzre::graphics
