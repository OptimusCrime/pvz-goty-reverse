// Stretched pictures on a surface, also mirrored: always the nearest pixel, places counted with 16 bits behind the point (re/framework_blits.md, "Stretched"; re/framework_textures.md).
#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/blit_stretch.h"
#include "framework/graphics/blit_surface_sums.h"

namespace pvzre {
inline void D3DInterface_StretchBlt(void* card, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast, bool isMirrored) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, graphics::PixelImage*, const Rect*, const Rect*, const Rect*, const Colour*, graphics::DrawMode, bool, bool)>(pvzre::graphics::D3DInterface_StretchBlt), card, source, where, part, clip, colour, mode, isFast, isMirrored); }
bool Card_CopyStretched(SurfacePicture* ground, SurfacePicture* source, const Rect& where, const RectDouble& part);
MemoryPicture* MemoryImage_ConstructForApp(MemoryPicture* picture, void* app);
void MemoryImage_Destruct(MemoryPicture* picture);
void MemoryImage_Create(MemoryPicture* picture, int width, int height);

namespace {
constexpr double kPlaceOne = 65536.0;

// Unlike the straight ways a solid pixel is mixed like any other, and 565 and 555 are not mixed at once.
template <class Word> struct StretchedOver { ColourMasks masks; Word operator()(Word ground, std::uint32_t pixel) const {
    const std::uint32_t alpha = pixel >> 24;
    if (alpha == 0) return ground;
    const auto under = [&](std::uint32_t mask) { return (ground & mask) * (256 - alpha) >> 8 & mask; };
    return static_cast<Word>(under(masks.red) + pixel + under(masks.green) + under(masks.blue));
} };
template <class Word> struct StretchedWhole { ColourMasks masks; WholeColour whole; Word operator()(Word ground, std::uint32_t pixel) const {
    const std::uint32_t alpha = (pixel >> 24) * whole.alpha / 255;
    if (alpha == 0) return ground;
    const auto mix = [&](std::uint32_t mask, std::uint32_t colour) { return ((ground & mask) * (256 - alpha) + (pixel & mask) * colour) >> 8 & mask; };
    return static_cast<Word>(mix(masks.red, whole.red) + mix(masks.green, whole.green) + mix(masks.blue, whole.blue));
} };
// Only a pixel that is nothing at all is left out, not every black one.
template <class Sum> struct StretchedAdded { Sum sum; template <class Word> Word operator()(Word ground, std::uint32_t pixel) const { return pixel == 0 ? ground : sum.Add(ground, pixel); } };

template <bool isMirrored> bool DrawStretched(SurfacePicture* ground, MemoryPicture* picture, const Rect& where, const RectDouble& part, const Colour& colour, BlitMode mode) {
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    const auto* const native = CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetNativeAlphaData, ground->screen);
    const SurfaceLock lock(ground);
    if (!lock) return false;
    const int stepX = static_cast<int>(part.width * kPlaceOne / where.width), stepY = static_cast<int>(part.height * kPlaceOne / where.height);
    const auto draw = [&](auto from) {
        OnGround(ground, [&]<class Word>(const SurfaceGround<Word>& pixels) {
            const auto each = [&](const auto& sum) {
                Word* row = pixels.At(where.x, where.y);
                int y = static_cast<int>(part.y * kPlaceOne);
                for (int j = 0; j < where.height; ++j, y += stepY, row += pixels.rowWords) {
                    const auto line = from.From((y >> 16) * picture->width);
                    int x = static_cast<int>(part.x * kPlaceOne);
                    for (int i = 0; i < where.width; ++i, x += stepX) {
                        Word& pixel = isMirrored ? row[-i] : row[i];
                        pixel = sum(pixel, static_cast<std::uint32_t>(line[x >> 16]));
                    }
                }
            };
            const ColourMasks masks = MasksOf(ground);
            const WholeColour whole(colour);
            if (mode != BlitMode::over) WithAdded<Word>(ground, colour, [&](const auto& sum) { each(StretchedAdded<std::decay_t<decltype(sum)>>{sum}); });
            else if (IsSame(colour, g_white)) each(StretchedOver<Word>{masks});
            else each(StretchedWhole<Word>{masks, whole});
        });
    };
    if (picture->colours) draw(NumberedPixels{picture->numbers, native});
    else draw(PlainPixels{native});
    return true;
}
}  // namespace

void DDImage_StretchBlt(SurfacePicture* ground, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast) {
    source->isDrawn = true;
    SurfacePicture* const onSurface = AsSurfacePicture(source);
    MemoryPicture* const picture = AsMemoryPicture(source);
    CallVirtual(ground, &MemoryPictureTable::CommitBits);
    if (DDImage_CheckImage3D(ground)) return D3DInterface_StretchBlt(CardOf(ground->screen), source, where, part, clip, colour, mode, isFast, false);
    Rect seen{};
    RectDouble seenPart{};
    if (!MemoryImage_ClipStretch(ground, part, clip, where, &seenPart, &seen)) return;
    if (isFast) {
        if (onSurface && IsSame(*colour, g_white) && mode == BlitMode::over && !onSurface->isPartlyClear && DDImage_GetSurface(onSurface)) {
            if (!Card_CopyStretched(ground, onSurface, seen, seenPart)) return;
        } else if (picture && !DrawStretched<false>(ground, picture, seen, seenPart, *colour, mode)) return;
    } else {
        const bool is3D = reinterpret_cast<const bool*>(ground->screen)[0x38];
        if (ground->staysInMemory || ground->isPartlyClear || ground->hasClearPixels || is3D) return MemoryImage_StretchBlt(ground, source, where, part, clip, colour, mode, isFast);
        MemoryPicture smooth;
        MemoryImage_ConstructForApp(&smooth, ground->app);
        const Rect whole{0, 0, seen.width, seen.height};
        MemoryImage_Create(&smooth, seen.width, seen.height);
        MemoryImage_SlowStretchBlt(&smooth, source, &whole, &seenPart, colour, BlitMode::over);
        CallVirtual(ground, &PictureTable::Blt, &smooth, seen.x, seen.y, &whole, colour, mode);
        MemoryImage_Destruct(&smooth);
    }
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x596790, 28, DDImage_StretchBlt, ecx, s0, s1, s2, s3, s4, s5, s6)

void DDImage_StretchBltMirror(SurfacePicture* ground, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast) {
    source->isDrawn = true;
    AsSurfacePicture(source);  // asked for and never used
    MemoryPicture* const picture = AsMemoryPicture(source);
    CallVirtual(ground, &MemoryPictureTable::CommitBits);
    if (DDImage_CheckImage3D(ground)) return D3DInterface_StretchBlt(CardOf(ground->screen), source, where, part, clip, colour, mode, isFast, true);
    Rect seen{};
    RectDouble seenPart{};
    if (!MemoryImage_ClipStretchMirror(ground, part, clip, where, &seenPart, &seen)) return;
    seen.x += seen.width - 1;
    if (picture && !DrawStretched<true>(ground, picture, seen, seenPart, *colour, mode)) return;
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x599D00, 28, DDImage_StretchBltMirror, ecx, s0, s1, s2, s3, s4, s5, s6)
}  // namespace pvzre
