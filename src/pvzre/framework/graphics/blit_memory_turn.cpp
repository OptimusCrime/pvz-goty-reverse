// Turned pictures on pictures in memory, and the box around a turned one (re/framework_blits.md, "Turned").
#include "framework/graphics/blit_turn.h"

namespace pvzre {
ORIGINAL(0x436E20, float, Turn_CosOfFloat, (float angle), STACK(0))
ORIGINAL(0x422D30, float, Turn_SinOfFloat, (float angle), STACK(0))

RectDouble* RectDouble_Intersection(const RectDouble* a, RectDouble* shared, const RectDouble* b) {
    const double left = b->x < a->x ? a->x : b->x, right = b->x + b->width > a->x + a->width ? a->x + a->width : b->x + b->width;
    const double top = a->y > b->y ? a->y : b->y, bottom = b->y + b->height > a->y + a->height ? a->y + a->height : b->y + b->height;
    if (right - left < 0 || bottom - top < 0) *shared = {0, 0, 0, 0};
    else *shared = {left, top, right - left, bottom - top};
    return shared;
}
REPLACE(0x5BD0D0, 8, RectDouble_Intersection, ecx, s0, s1)

// Where the turned part lies in the clip; the bounds stay as they were if it does not.
bool MemoryImage_GetRotatedBounds(MemoryPicture*, const float* x, const float* y, const Rect* part, const Rect* clip, double angle, RectDouble* bounds, float centreX, float centreY) {
    const float cosine = Turn_CosOfFloat(static_cast<float>(angle)), sine = Turn_SinOfFloat(static_cast<float>(angle));
    const float width = static_cast<float>(part->width), height = static_cast<float>(part->height);
    const float corners[4][2] = {{0, 0}, {width, 0}, {width, height}, {0, height}};
    constexpr float kFar = 10000000.0f;
    float left = kFar, right = -kFar, top = kFar, bottom = -kFar;
    for (const auto& corner : corners) {
        const float across = static_cast<float>(static_cast<double>(corner[0]) - centreX), down = static_cast<float>(static_cast<double>(corner[1]) - centreY);
        const float atX = static_cast<float>(static_cast<double>(across) * cosine + centreX + static_cast<double>(down) * sine + *x);
        const float atY = static_cast<float>(static_cast<double>(down) * cosine + centreY - static_cast<double>(across) * sine + *y);
        if (left > atX) left = atX;
        if (right < atX) right = atX;
        if (top > atY) top = atY;
        if (bottom < atY) bottom = atY;
    }
    const RectDouble box{left, top, static_cast<double>(right) - left, static_cast<double>(bottom) - top};
    const RectDouble seen{static_cast<double>(clip->x), static_cast<double>(clip->y), static_cast<double>(clip->width), static_cast<double>(clip->height)};
    RectDouble shared;
    RectDouble_Intersection(&box, &shared, &seen);
    if (!(shared.width > 0 && shared.height > 0)) return false;
    *bounds = shared;
    return true;
}
REPLACE(0x5B2F40, 36, MemoryImage_GetRotatedBounds, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

namespace {
constexpr std::uint32_t kNearlySolid = 250;  // from here on nothing of the ground is mixed in

// Over a pixel that may be half clear itself: both weighted by their alpha.
void MixOver(std::uint32_t& ground, const FourMixed& p, std::uint32_t red, std::uint32_t green, std::uint32_t blue) {
    if (p.alpha == 0) return;
    if (p.alpha > kNearlySolid) {
        ground = kSolid | red >> 8 << 16 | green & 0xFF00 | blue >> 8;
        return;
    }
    const std::uint32_t under = ground >> 24, rest = 256 - p.alpha, whole = 256 - (rest * (256 - under) >> 8);
    const auto mix = [&](int shift, std::uint32_t colour) { return ((rest * ((ground >> shift & 0xFF) * under >> 8) + (colour & 0xFF00)) / whole & 0xFF) << shift; };
    ground = (whole - 1) << 24 | mix(16, red) | mix(8, green) | mix(0, blue);
}
template <class Pixels> void DrawTurned(const SurfaceGround<std::uint32_t>& ground, Pixels from, int fromWidth, const Turn& turn, const Colour& colour, BlitMode mode, const std::uint8_t* table) {
    if (mode != BlitMode::over) {
        const std::uint32_t red = colour.red * colour.alpha / 255, green = colour.green * colour.alpha / 255, blue = colour.blue * colour.alpha / 255;
        const bool isWhite = IsSame(colour, g_white);
        EachTurned(ground, from, fromWidth, turn, kNoAlpha, [&](std::uint32_t& pixel, const FourMixed& p) {
            if (p.alpha == 0) return;
            const std::uint32_t more[] = {isWhite ? p.red >> 8 : (p.red >> 8) * red >> 8, isWhite ? p.green >> 8 : p.green * green >> 16, isWhite ? p.blue >> 8 : p.blue * blue >> 16};
            pixel = (pixel & kSolid) | static_cast<std::uint32_t>(table[(pixel >> 16 & 0xFF) + more[0]]) << 16 | static_cast<std::uint32_t>(table[(pixel >> 8 & 0xFF) + more[1]]) << 8 | table[(pixel & 0xFF) + more[2]];
        });
    } else if (IsSame(colour, g_white)) {
        EachTurned(ground, from, fromWidth, turn, kNoAlpha, [&](std::uint32_t& pixel, const FourMixed& p) { MixOver(pixel, p, p.red, p.green, p.blue); });
    } else {
        const std::uint32_t red = colour.red + 1, green = colour.green + 1, blue = colour.blue + 1;
        EachTurned(ground, from, fromWidth, turn, colour.alpha, [&](std::uint32_t& pixel, const FourMixed& p) { MixOver(pixel, p, p.red * red >> 8, (p.green >> 8) * green, (p.blue >> 8) * blue); });  // red is cut only once
    }
}
}  // namespace

// Part of a sheet: the first row is found with the part's width, not the sheet's, a slip of the original.
void MemoryImage_BltRotated(MemoryPicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, double angle, float centreX, float centreY) {
    source->isDrawn = true;
    RectDouble bounds{};
    if (!MemoryImage_GetRotatedBounds(ground, &x, &y, part, clip, angle, &bounds, centreX, centreY)) return;
    MemoryPicture* const picture = AsMemoryPicture(source);
    if (!picture) return;
    const Turn turn{x, y, *part, bounds, angle, centreX, centreY};
    const int first = part->x + part->y * part->width;
    const auto draw = [&](auto from) { DrawTurned(SurfaceGround<std::uint32_t>(CallVirtual<std::uint32_t*>(ground, kPictureGetBits), ground->width), from, picture->width, turn, *colour, mode, AddingTable(ground->app)); };
    if (picture->colours) draw(NumberedPixels{picture->numbers + first, picture->colours});
    else draw(PlainPixels{CallVirtual<const std::uint32_t*>(picture, kPictureGetBits) + first});
    CallVirtual<void>(ground, kPictureBitsChanged);
}
REPLACE_VOID(0x5B34D0, 44, MemoryImage_BltRotated, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)
}  // namespace pvzre
