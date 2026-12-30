// Rectangles and lines of one colour on a surface (re/framework_pixels.md).
#include "framework/graphics/blit_flat.h"

namespace pvzre {
namespace {
template <class Draw> void OnLocked(SurfacePicture* ground, const Draw& draw) {
    DDImage_GetSurface(ground);
    const SurfaceLock lock(ground);
    if (lock) OnGround(ground, draw);
}
template <class Word, class Sum> void FillWith(const SurfaceGround<Word>& ground, const Rect& where, const Sum& sum) {
    Word* row = ground.At(where.x, where.y);
    for (int j = 0; j < where.height; ++j, row += ground.rowWords)
        for (int i = 0; i < where.width; ++i) row[i] = sum(row[i]);
}
// 16 bits are rounded, 32 are not, but for the colour's own share.
template <class Word> void FillOver(const SurfaceGround<Word>& ground, const Rect& where, const ColourMasks& masks, const Colour& colour) {
    constexpr bool is16 = sizeof(Word) == 2;
    constexpr Rounding rounding = is16 ? Rounding::whole : Rounding::none;
    FillWith(ground, where, colour.alpha == 255 ? FlatOver::Solid(masks, colour, rounding) : FlatOver::Mixed(masks, colour, is16 ? 0x80 : 0x7F, Rounding::whole, rounding));
}
// 565 and 555 with 32 steps and each product cut by itself, all others with 256.
template <class Word> struct SmoothOver { ColourMasks masks; std::uint32_t whole, spread; Word operator()(Word ground, std::uint32_t share) const {
    if (spread) {
        const auto part = [&](std::uint32_t pixel, std::uint32_t of256) { return Folded(Spread(pixel, spread) * (of256 >> 3) >> 5 & spread); };
        return static_cast<Word>(part(whole, share) + part(ground, 256 - share));
    }
    const auto mix = [&](std::uint32_t mask) { return ((whole & mask) * share + (ground & mask) * (256 - share)) >> 8 & mask; };
    return static_cast<Word>(sizeof(Word) == 4 ? mix(kRedBlue) | mix(kGreen) : mix(masks.red) | mix(masks.green) | mix(masks.blue));
} };
template <class Word> void AddLine(const SurfaceGround<Word>& ground, const Line& line, const FlatAdded& sum) { WalkLine<sizeof(Word) == 2 ? LineStart::shortSide : LineStart::ignored>(ground, line, sum); }
template <class Word> void DrawSmoothLine(const SurfaceGround<Word>& ground, int height, const Line& line, const ColourMasks& masks, const Colour& colour) {
    WalkSmoothLine(ground, height, line, colour.alpha, SmoothOver<Word>{masks, FlatOver::Solid(masks, colour, Rounding::none).colour, SpreadFor<Word>(masks)});
}
}  // namespace

void DDImage_NormalFillRect(SurfacePicture* ground, const Rect* where, const Colour* colour) {
    if (ground->isLockForbidden) return;
    OnLocked(ground, [&](const auto& pixels) {
        FillOver(pixels, *where, MasksOf(ground), *colour);
    });
}
REPLACE_VOID(0x57B530, 8, DDImage_NormalFillRect, ecx, s0, s1)

void DDImage_AdditiveFillRect(SurfacePicture* ground, const Rect* where, const Colour* colour) {
    if (ground->isLockForbidden) return;
    OnLocked(ground, [&](const auto& pixels) { FillWith(pixels, *where, FlatAdded(ground, *colour)); });
}
REPLACE_VOID(0x57BA90, 8, DDImage_AdditiveFillRect, ecx, s0, s1)

void DDImage_NormalDrawLine(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour) {
    if (ground->isLockForbidden) return;
    OnLocked(ground, [&](const auto& pixels) { DrawLineOver(pixels, {startX, startY, endX, endY}, MasksOf(ground), *colour); });
}
REPLACE_VOID(0x573A10, 36, DDImage_NormalDrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void DDImage_AdditiveDrawLine(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour) {
    if (ground->isLockForbidden) return;
    OnLocked(ground, [&](const auto& pixels) { AddLine(pixels, {startX, startY, endX, endY}, FlatAdded(ground, *colour)); });
}
REPLACE_VOID(0x575500, 36, DDImage_AdditiveDrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void DDImage_NormalDrawLineAA(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour) {
    OnLocked(ground, [&](const auto& pixels) { DrawSmoothLine(pixels, ground->height, {startX, startY, endX, endY}, MasksOf(ground), *colour); });
}
REPLACE_VOID(0x576960, 36, DDImage_NormalDrawLineAA, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

// Never written: smooth lines that add draw nothing.
void DDImage_AdditiveDrawLineAA(SurfacePicture*, double, double, double, double, const Colour*) {}
}  // namespace pvzre
