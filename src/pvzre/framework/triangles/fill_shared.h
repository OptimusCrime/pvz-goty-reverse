#pragma once
// Triangles drawn by the processor, for programs without 3D (re/drawing.md, "Triangles without 3D"): what the drawers are handed.
#include "layout.h"
#include "game_data.h"
#include <cstdint>

namespace pvzre {

// Places and colours are whole numbers in 65,536ths.
struct FillCorner {
    std::int32_t x, y;
    std::int32_t alpha, red, green, blue;  // 0 to 255; only looked at by the drawers with colours at the corners
    std::int32_t u, v;                     // place in the picture, in pixels
};
static_assert(sizeof(FillCorner) == 0x20);

struct FillPicture {
    const std::uint32_t* pixels;
    std::int32_t shift;            // 16 less the power of two of the width; no drawer uses it
    std::int32_t highestU, highestV;
    std::uint32_t width, pixelCount, height;
};
static_assert(In32Bits(sizeof(FillPicture) == 0x1C));

// The colour of the whole: 256 leaves everything as it is.
struct FillTint { std::uint32_t alpha, red, green, blue; };

// What a drawer can do, as the original numbers it in its table.
enum FillOption : unsigned { kFillSmooth = 1, kFillWhole = 2, kFillCorners = 4, kFillAlpha = 8, kFillTextured = 0x10 };

using TriangleDrawer = void (*)(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);

// A number cut to a whole one; what is too large becomes the lowest there is, as on a processor with SSE2.
inline std::int32_t CutToWhole(double value) { return value > -2147483649.0 && value < 2147483648.0 ? static_cast<std::int32_t>(value) : INT32_MIN; }

inline bool& g_fillAdds = GameVariable<bool>(0x731C86);  // light is added instead of covering
}  // namespace pvzre
