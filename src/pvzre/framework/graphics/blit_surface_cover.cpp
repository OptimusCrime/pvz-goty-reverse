// Shapes on a surface where every pixel has its own cover, and the clear colour of a surface (re/framework_pixels.md; re/framework_drawing.md).
#include <algorithm>

#include "framework/tables/picture_tables.h"
#include "framework/graphics/blit_memory.h"
#include "framework/graphics/blit_surface.h"

namespace pvzre {
MemoryPicture* MemoryImage_ConstructForThisApp(MemoryPicture* picture);
void MemoryImage_Destruct(MemoryPicture* picture);
void MemoryImage_Create(MemoryPicture* picture, int width, int height);
void MemoryImage_FillScanLinesWithCoverage(MemoryPicture* ground, const CoveredRow* rows, int count, const Colour* colour, BlitMode mode, const std::uint8_t* covers, int coverX, int coverY, int coverWidth, int coverHeight);

namespace {
// The rows of the ground are found by its width, so they must be without bytes to spare.
template <class Word> void FillCovered(const SurfacePicture* ground, const CoveredRow* rows, int count, const Colour& colour, const std::uint8_t* covers, int coverX, int coverY, int coverWidth) {
    const std::uint32_t red = ground->description.red, green = ground->description.green, blue = ground->description.blue;
    const std::uint32_t own = (colour.red * red >> 8 & red) | (colour.green * green >> 8 & green) | (colour.blue * blue >> 8 & blue);
    for (const CoveredRow* row = rows; row < rows + count; ++row) {
        Word* const to = reinterpret_cast<Word*>(ground->description.bits) + row->y * ground->width + row->x;
        const std::uint8_t* const cover = covers + (row->y - coverY) * coverWidth + (row->x - coverX);
        for (int i = 0; i < row->width; ++i) {
            const std::uint32_t share = static_cast<int>((cover[i] + 1) * colour.alpha) >> 8, under = to[i];
            const auto mix = [&](std::uint32_t mask) { return ((under & mask) * (256 - share) + (own & mask) * share) >> 8 & mask; };
            to[i] = static_cast<Word>(mix(red) | mix(green) | mix(blue));
        }
    }
}
// The card gets the shape as a picture; the rows are moved to that picture's corner and stay so.
void FillCoveredByCard(SurfacePicture* ground, CoveredRow* rows, int count, const Colour* colour, BlitMode mode, const std::uint8_t* covers, int coverX, int coverY, int coverWidth, int coverHeight) {
    int left = rows->x, right = left + rows->width, top = rows->y, bottom = top;
    for (int i = 1; i < count; ++i) {
        left = std::min(left, rows[i].x);
        right = std::max(right, rows[i].x + rows[i].width - 1);
        top = std::min(top, rows[i].y);
        bottom = std::max(bottom, rows[i].y);
    }
    for (int i = 0; i < count; ++i) {
        rows[i].x -= left;
        rows[i].y -= top;
    }
    MemoryPicture shape;
    MemoryImage_ConstructForThisApp(&shape);
    const Rect whole{0, 0, right - left + 1, bottom - top + 1};
    MemoryImage_Create(&shape, whole.width, whole.height);
    MemoryImage_FillScanLinesWithCoverage(&shape, rows, count, colour, mode, covers, coverX - left, coverY - top, coverWidth, coverHeight);
    CallVirtual(ground, &PictureTable::Blt, &shape, left, top, &whole, &g_white, mode);
    MemoryImage_Destruct(&shape);
}
}  // namespace

void DDImage_FillScanLinesWithCoverage(SurfacePicture* ground, CoveredRow* rows, int count, const Colour* colour, BlitMode mode, const std::uint8_t* covers, int coverX, int coverY, int coverWidth, int coverHeight) {
    if (count == 0) return;
    if (DDImage_CheckImage3D(ground)) return FillCoveredByCard(ground, rows, count, colour, mode, covers, coverX, coverY, coverWidth, coverHeight);
    DDImage_GetSurface(ground);
    {
        const SurfaceLock lock(ground);
        if (!lock) return;
        if (ground->description.pixelBits == 16) FillCovered<std::uint16_t>(ground, rows, count, *colour, covers, coverX, coverY, coverWidth);
        else if (ground->description.pixelBits == 32) FillCovered<std::uint32_t>(ground, rows, count, *colour, covers, coverX, coverY, coverWidth);
    }
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x59D140, 36, DDImage_FillScanLinesWithCoverage, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

// The first pixel's colour is the clear one from now on, if the card can do that.
void DDImage_SetColorKey(SurfacePicture* ground) {
    if (!DDImage_GenerateSurface(ground) || ground->isLockForbidden || !ground->hasClearPixels || !ground->hasKeyColour) return;
    constexpr std::uint32_t kAsked = 0x1006;  // height, width and the layout
    constexpr std::uint32_t kKeyOfSource = 8;
    SurfaceDescription screen{};
    screen.size = sizeof(screen);
    screen.asked = kAsked;
    void* const card = *reinterpret_cast<void**>(reinterpret_cast<char*>(ground->screen) + 0x60);
    if (CallForeign<int>(card, kCardDescribe, card, &screen) < 0) return;
    if (screen.pixelBits != 16 && screen.pixelBits != 24 && screen.pixelBits != 32) return;
    const SurfaceLock lock(ground);
    if (!lock) return;
    const std::uint32_t first = screen.pixelBits == 16 ? *reinterpret_cast<const std::uint16_t*>(ground->description.bits) : *reinterpret_cast<const std::uint32_t*>(ground->description.bits);
    const std::uint32_t range[] = {first, first};
    CallForeign<int>(ground->surface, kCardSetColorKey, ground->surface, kKeyOfSource, range);
}
REPLACE_VOID(0x5736A0, 0, DDImage_SetColorKey, ecx)
}  // namespace pvzre
