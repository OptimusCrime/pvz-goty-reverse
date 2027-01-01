// Lines on pictures in memory, and which of the ways a line takes (re/framework_pixels.md).
#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/blit_flat.h"

namespace pvzre {
namespace {
SurfaceGround<std::uint32_t> PixelsOf(MemoryPicture* picture) { return {CallVirtual(picture, &MemoryPictureTable::GetBits), picture->width}; }
// A colour over a pixel that may be half clear itself: both alphas become one.
struct OverHalfClear { std::uint32_t colour; std::uint32_t operator()(std::uint32_t ground, std::uint32_t share) const {
    const std::uint32_t under = ground >> 24, whole = (255 - under) * share / 255 + under, part = share * 255 / whole, rest = 256 - part;
    const auto mix = [&](std::uint32_t mask) { return ((colour & mask) * part + (ground & mask) * rest) >> 8 & mask; };
    return whole << 24 | mix(0xFF0000) | mix(0xFF00) | mix(0xFF);
} };
}  // namespace

void MemoryImage_NormalDrawLine(MemoryPicture* ground, double startX, double startY, double endX, double endY, const Colour* colour) {
    DrawLineOver(PixelsOf(ground), {startX, startY, endX, endY}, kMemoryMasks, *colour, kSolid);
}
REPLACE_VOID(0x5AC4D0, 36, MemoryImage_NormalDrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void MemoryImage_AdditiveDrawLine(MemoryPicture* ground, double startX, double startY, double endX, double endY, const Colour* colour) {
    const std::uint8_t* const table = AddingTable(ground->app);
    const int red = colour->red * colour->alpha / 255, green = colour->green * colour->alpha / 255, blue = colour->blue * colour->alpha / 255;
    WalkLine<LineStart::ignored>(PixelsOf(ground), {startX, startY, endX, endY}, [&](std::uint32_t under) -> std::uint32_t {
        return kSolid | static_cast<std::uint32_t>(table[(under >> 16 & 255) + red]) << 16 | static_cast<std::uint32_t>(table[(under >> 8 & 255) + green]) << 8 | table[(under & 255) + blue];
    });
}
REPLACE_VOID(0x5AD1D0, 36, MemoryImage_AdditiveDrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void MemoryImage_NormalDrawLineAA(MemoryPicture* ground, double startX, double startY, double endX, double endY, const Colour* colour) {
    WalkSmoothLine(PixelsOf(ground), ground->height, {startX, startY, endX, endY}, colour->alpha, OverHalfClear{AsPixel(*colour)});
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5ADBB0, 36, MemoryImage_NormalDrawLineAA, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

namespace {
// Level and upright lines are rectangles.
bool DrawnAsRect(MemoryPicture* ground, const Line& line, const Colour* colour, BlitMode mode) {
    const auto lower = [](double start, double end) { return Whole(end > start ? start : end); };
    const auto upper = [](double start, double end) { return Whole(end < start ? start : end); };
    Rect where;
    if (line.endY == line.startY) {
        const int left = lower(line.startX, line.endX);
        where = {left, Whole(line.startY), upper(line.startX, line.endX) - left + 1, Whole(line.Down() + 1.0)};
    } else if (line.endX == line.startX) {
        const int top = lower(line.startY, line.endY);
        where = {Whole(line.startX), top, Whole(line.Across() + 1.0), upper(line.startY, line.endY) - top + 1};
    } else return false;
    CallVirtual(ground, &PictureTable::FillRect, &where, colour, mode);
    return true;
}
}  // namespace

void MemoryImage_DrawLine(MemoryPicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode) {
    if (DrawnAsRect(ground, {startX, startY, endX, endY}, colour, mode)) return;
    if (mode == BlitMode::over) MemoryImage_NormalDrawLine(ground, startX, startY, endX, endY, colour);
    else if (mode == BlitMode::added) MemoryImage_AdditiveDrawLine(ground, startX, startY, endX, endY, colour);
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5AD9C0, 40, MemoryImage_DrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)

// Nothing is drawn by the smooth way that adds.
void MemoryImage_DrawLineAA(MemoryPicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode) {
    if (DrawnAsRect(ground, {startX, startY, endX, endY}, colour, mode)) return;
    if (mode == BlitMode::over) MemoryImage_NormalDrawLineAA(ground, startX, startY, endX, endY, colour);
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5AF300, 40, MemoryImage_DrawLineAA, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)

inline void D3DInterface_DrawLine(void* card, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode) {
    graphics::D3DInterface_DrawLine(static_cast<graphics::D3DInterface*>(card), startX, startY, endX, endY, colour, static_cast<graphics::DrawMode>(mode));
}

namespace {
using LineEntry = Entry<void(double startX, double startY, double endX, double endY, const Colour* colour)> SurfacePictureTable::*;
void DrawLineOnSurface(SurfacePicture* ground, const Line& line, const Colour* colour, BlitMode mode, LineEntry over, LineEntry added) {
    if (DDImage_CheckImage3D(ground)) return D3DInterface_DrawLine(CardOf(ground->screen), line.startX, line.startY, line.endX, line.endY, colour, mode);
    const bool is3D = reinterpret_cast<const bool*>(ground->screen)[0x38];
    if (ground->staysInMemory || ground->isPartlyClear || ground->hasClearPixels || is3D) return MemoryImage_DrawLine(ground, line.startX, line.startY, line.endX, line.endY, colour, mode);  // a hard line for a smooth one too
    if (DrawnAsRect(ground, line, colour, mode)) return;
    CallVirtual(ground, &MemoryPictureTable::CommitBits);
    if (mode == BlitMode::over || mode == BlitMode::added) CallVirtual(ground, mode == BlitMode::over ? over : added, line.startX, line.startY, line.endX, line.endY, colour);
    DDImage_DeleteAllNonSurfaceData(ground);
}
}  // namespace

void DDImage_DrawLine(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode) { DrawLineOnSurface(ground, {startX, startY, endX, endY}, colour, mode, &SurfacePictureTable::NormalDrawLine, &SurfacePictureTable::AdditiveDrawLine); }
REPLACE_VOID(0x5766A0, 40, DDImage_DrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)
void DDImage_DrawLineAA(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode) { DrawLineOnSurface(ground, {startX, startY, endX, endY}, colour, mode, &SurfacePictureTable::NormalDrawLineAA, &SurfacePictureTable::AdditiveDrawLineAA); }
REPLACE_VOID(0x57AE20, 40, DDImage_DrawLineAA, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)
}  // namespace pvzre
