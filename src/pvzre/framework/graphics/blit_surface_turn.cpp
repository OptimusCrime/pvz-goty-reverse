// Turned pictures on a surface, and one drawn between whole points (re/framework_blits.md, "Turned").
#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/blit_surface_sums.h"
#include "framework/graphics/blit_turn.h"

namespace pvzre {
inline void Turn_CardBlt(void* card, Picture* source, float x, float y, const Rect* part, const Colour* colour, BlitMode mode, bool isSmooth) { return Same<void>(graphics::D3DInterface_Blt, card, source, x, y, part, colour, mode, isSmooth); }
inline void D3DInterface_BltClipF(void* card, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, graphics::PixelImage*, float, float, const Rect*, const Rect*, const Colour*, graphics::DrawMode)>(pvzre::graphics::D3DInterface_BltClipF), card, source, x, y, part, clip, colour, mode); }
inline void D3DInterface_BltRotated(void* card, Picture* source, float x, float y, const Rect* clip, const Colour* colour, BlitMode mode, double angle, float centreX, float centreY, const Rect* part) {
    graphics::D3DInterface_BltRotated(static_cast<graphics::D3DInterface*>(card), reinterpret_cast<graphics::PixelImage*>(source), x, y, clip, colour, static_cast<graphics::DrawMode>(mode), angle, centreX, centreY, part);
}

namespace {
// The mixed colours to the size of the ground's.
struct TurnedLayout {
    ColourMasks masks;
    ScreenColours colours;
    std::uint32_t Sized(std::uint32_t colour, int i) const { return colour >> (16 - colours.widths[i]) << colours.shifts[i]; }
};
template <class Word> void PutOver(Word& ground, const TurnedLayout& layout, std::uint32_t spread, std::uint32_t alpha, std::uint32_t red, std::uint32_t green, std::uint32_t blue) {
    const std::uint32_t rest = 256 - alpha, over = layout.Sized(red, 0) + layout.Sized(green, 1) + layout.Sized(blue, 2);
    if (spread) {
        ground = static_cast<Word>(Folded(Spread(ground, spread) * (rest >> 3) >> 5 & spread) + over);
        return;
    }
    const auto under = [&](std::uint32_t mask) { return (ground & mask) * rest >> 8 & mask; };
    ground = static_cast<Word>(under(layout.masks.red) + under(layout.masks.green) + under(layout.masks.blue) + over);
}
template <class Word, class Pixels> void DrawTurned(const SurfaceGround<Word>& pixels, const SurfacePicture* ground, Pixels from, int fromWidth, const Turn& turn, const Colour& colour, BlitMode mode) {
    const TurnedLayout layout{MasksOf(ground), ground->screen->colours};
    if (mode != BlitMode::over) {
        const AddingTables tables(ground->screen);
        const WholeColour whole(colour);
        const auto& [masks, colours] = layout;
        const std::uint32_t masksInOrder[] = {masks.red, masks.green, masks.blue}, *const tablesInOrder[] = {tables.red, tables.green, tables.blue};
        EachTurned(pixels, from, fromWidth, turn, kNoAlpha, [&](Word& pixel, const FourMixed& p) {
            const std::uint32_t more[] = {(p.red >> (16 - colours.widths[0])) * whole.red >> 8, p.green * whole.green >> (24 - colours.widths[1]), p.blue * whole.blue >> (24 - colours.widths[2])};
            std::uint32_t sum = 0;
            for (int i = 0; i < 3; ++i) sum |= tablesInOrder[i][((pixel & masksInOrder[i]) >> colours.shifts[i]) + more[i]] << colours.shifts[i];
            pixel = static_cast<Word>(sum);
        });
    } else if (IsSame(colour, g_white)) {
        const std::uint32_t spread = g_isRedOnTop ? SpreadFor<Word>(layout.masks) : 0;
        EachTurned(pixels, from, fromWidth, turn, kNoAlpha, [&](Word& pixel, const FourMixed& p) { PutOver(pixel, layout, spread, p.alpha, p.red, p.green, p.blue); });
    } else {
        const std::uint32_t red = colour.red + 1, green = colour.green + 1, blue = colour.blue + 1;
        EachTurned(pixels, from, fromWidth, turn, colour.alpha, [&](Word& pixel, const FourMixed& p) { PutOver(pixel, layout, 0, p.alpha, p.red * red >> 8, p.green * green >> 8, (p.blue >> 8) * blue); });  // blue is cut once more
    }
}
}  // namespace

void DDImage_BltRotated(SurfacePicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, double angle, float centreX, float centreY) {
    source->isDrawn = true;
    if (ground->isLockForbidden) return;
    CallVirtual(ground, &MemoryPictureTable::CommitBits);
    if (DDImage_CheckImage3D(ground)) return D3DInterface_BltRotated(CardOf(ground->screen), source, x, y, clip, colour, mode, angle, centreX, centreY, part);
    const bool is3D = reinterpret_cast<const bool*>(ground->screen)[0x38];
    if (ground->staysInMemory || ground->isPartlyClear || (ground->hasClearPixels && !ground->hasKeyColour) || is3D) return MemoryImage_BltRotated(ground, source, x, y, part, clip, colour, mode, angle, centreX, centreY);
    RectDouble bounds{};
    if (!MemoryImage_GetRotatedBounds(ground, &x, &y, part, clip, angle, &bounds, centreX, centreY)) return;
    if (MemoryPicture* const picture = AsMemoryPicture(source)) {
        CallVirtual(picture, &MemoryPictureTable::CommitBits);
        const std::uint32_t* const bits = picture->colours ? nullptr : CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetBits);
        const SurfaceLock lock(ground);
        if (!lock) return;
        const Turn turn{x, y, *part, bounds, angle, centreX, centreY};
        const int first = part->x + part->y * picture->width;
        OnGround(ground, [&](const auto& pixels) {
            if (picture->colours) DrawTurned(pixels, ground, NumberedPixels{picture->numbers + first, picture->colours}, picture->width, turn, *colour, mode);
            else DrawTurned(pixels, ground, PlainPixels{bits + first}, picture->width, turn, *colour, mode);
        });
    }
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x58A850, 44, DDImage_BltRotated, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)

// Between whole points: with 3D, or without it as a turned picture with the angle 0.
void DDImage_BltF(SurfacePicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode) {
    source->isDrawn = true;
    if (!DDImage_CheckImage3D(ground)) return CallVirtual(ground, &PictureTable::BltRotated, source, x, y, part, clip, colour, mode, 0.0, 0.0f, 0.0f);
    const RectDouble seen{static_cast<double>(clip->x), static_cast<double>(clip->y), static_cast<double>(clip->width), static_cast<double>(clip->height)};
    const RectDouble whole{x, y, static_cast<double>(part->width), static_cast<double>(part->height)};
    RectDouble shared;
    RectDouble_Intersection(&whole, &shared, &seen);
    void* const card = CardOf(ground->screen);
    if (whole.width == shared.width && whole.height == shared.height) Turn_CardBlt(card, source, x, y, part, colour, mode, true);
    else if (shared.width != 0 && shared.height != 0) D3DInterface_BltClipF(card, source, x, y, part, clip, colour, mode);
}
REPLACE_VOID(0x58A6B0, 28, DDImage_BltF, ecx, s0, s1, s2, s3, s4, s5, s6)
}  // namespace pvzre
