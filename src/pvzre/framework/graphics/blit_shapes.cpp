// Pictures drawn as triangles: through a matrix, and triangles with places in the picture; on pictures in memory and on surfaces (re/framework_pixels.md).
#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/blit_surface.h"
#include "framework/triangles/fill_list.h"

namespace pvzre {
struct Matrix3 { float cells[9]; };
struct Vector3 { float x, y, z; };
struct CornerTriangle { Corner corners[3]; };

inline Vector3* Matrix3_TransformVector(const Matrix3* matrix, Vector3* out, const Vector3* v) { return Same<Vector3*>(static_cast<graphics::Vector3* (*)(const graphics::Matrix3*, graphics::Vector3*, const graphics::Vector3*)>(pvzre::graphics::Matrix3_TransformVector), matrix, out, v); }
inline void D3DInterface_BltTransformed(void* card, Picture* source, const Rect* clip, const Colour* colour, BlitMode mode, const Rect* part, const Matrix3* matrix, bool isSmooth, float x, float y, bool isCentred) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, graphics::PixelImage*, const Rect*, const Colour*, graphics::DrawMode, const Rect*, const graphics::Matrix3*, bool, float, float, bool)>(pvzre::graphics::D3DInterface_BltTransformed), card, source, clip, colour, mode, part, matrix, isSmooth, x, y, isCentred); }
inline void D3DInterface_BltTriangles(void* card, const CornerTriangle* triangles, int count, const Colour* colour, BlitMode mode, Picture* source, float x, float y, bool isSmooth, const Rect* clip) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, const graphics::Triangle*, int, const Colour*, graphics::DrawMode, graphics::PixelImage*, float, float, bool, const Rect*)>(pvzre::graphics::D3DInterface_BltTriangles), card, triangles, count, colour, mode, source, x, y, isSmooth, clip); }
void Software_DrawTriangles(Corner* corners, int count, MemoryPicture* picture, const Colour* colour, int mode, const Rect* clip, void* surface, std::uint32_t pitch, FillLayout layout, bool smooth, bool cornerColours);

// The part's middle goes to x, y; its corners make a strip of two triangles.
void MemoryImage_BltMatrixHelper(MemoryPicture*, Picture* source, float x, float y, const Matrix3* matrix, const Rect* clip, const Colour* colour, BlitMode mode, const Rect* part, void* surface, std::uint32_t pitch, FillLayout layout, bool isSmooth) {
    MemoryPicture* const picture = AsMemoryPicture(source);
    if (!picture) return;
    const float across = static_cast<float>(part->width / 2.0), down = static_cast<float>(part->height / 2.0);
    const auto place = [](int at, int size) { return static_cast<float>(static_cast<double>(at) / size); };
    const float left = place(part->x, picture->width), right = place(part->x + part->width, picture->width), top = place(part->y, picture->height), bottom = place(part->y + part->height, picture->height);
    constexpr std::uint32_t kWhole = 0xFFFFFFFF;
    Corner corners[4] = {{-across, -down, left, top, kWhole}, {across, -down, right, top, kWhole}, {-across, down, left, bottom, kWhole}, {across, down, right, bottom, kWhole}};
    for (Corner& corner : corners) {
        const Vector3 from{corner.x, corner.y, 1.0f};
        Vector3 to;
        Matrix3_TransformVector(matrix, &to, &from);
        corner.x = static_cast<float>(static_cast<double>(to.x) + x - 0.5);
        corner.y = static_cast<float>(static_cast<double>(to.y) + y - 0.5);
    }
    Software_DrawTriangles(corners, 4, picture, colour, static_cast<int>(mode), clip, surface, pitch, layout, isSmooth, false);
}
REPLACE_VOID(0x5BA690, 48, MemoryImage_BltMatrixHelper, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11)

void MemoryImage_BltTrianglesHelper(MemoryPicture*, Picture* source, const CornerTriangle* triangles, int count, const Rect* clip, const Colour* colour, BlitMode mode, void* surface, std::uint32_t pitch, FillLayout layout, float x, float y, bool isSmooth) {
    MemoryPicture* const picture = AsMemoryPicture(source);
    for (int i = 0; i < count; ++i) {
        Corner corners[3];
        bool hasColours = false;
        for (int k = 0; k < 3; ++k) {
            corners[k] = triangles[i].corners[k];
            corners[k].x = corners[k].x + x;
            corners[k].y = corners[k].y + y;
            hasColours |= corners[k].colour != 0;
        }
        Software_DrawTriangles(corners, 3, picture, colour, static_cast<int>(mode), clip, surface, pitch, layout, isSmooth, hasColours);
    }
}
REPLACE_VOID(0x5BA960, 48, MemoryImage_BltTrianglesHelper, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11)

namespace {
// Pixels without alpha are only trusted if they were declared so.
FillLayout LayoutOf(const MemoryPicture* picture) { return picture->isModeForced && !picture->isPartlyClear && !picture->hasClearPixels ? FillLayout::k888 : FillLayout::k8888; }
FillLayout LayoutOf(const SurfacePicture* ground) {
    const SurfaceDescription& d = ground->description;
    if (d.pixelBits == 32) return FillLayout::k888;
    if (d.red == 0xF800 && d.green == 0x7E0 && d.blue == 0x1F) return FillLayout::k565;
    if (d.red == 0x7C00 && d.green == 0x3E0 && d.blue == 0x1F) return FillLayout::k555;
    return FillLayout{};  // left unset by the original: nothing draws there
}
constexpr int kPixelSize = 4;
}  // namespace

void MemoryImage_BltMatrix(MemoryPicture* ground, Picture* source, float x, float y, const Matrix3* matrix, const Rect* clip, const Colour* colour, BlitMode mode, const Rect* part, bool isSmooth) {
    source->isDrawn = true;
    void* const bits = CallVirtual<void*>(ground, &MemoryPictureTable::GetBits);
    MemoryImage_BltMatrixHelper(ground, source, x, y, matrix, clip, colour, mode, part, bits, ground->width * kPixelSize, LayoutOf(ground), isSmooth);
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5BA8B0, 36, MemoryImage_BltMatrix, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void MemoryImage_BltTrianglesTex(MemoryPicture* ground, Picture* source, const CornerTriangle* triangles, int count, const Rect* clip, const Colour* colour, BlitMode mode, float x, float y, bool isSmooth) {
    source->isDrawn = true;
    void* const bits = CallVirtual<void*>(ground, &MemoryPictureTable::GetBits);
    MemoryImage_BltTrianglesHelper(ground, source, triangles, count, clip, colour, mode, bits, ground->width * kPixelSize, LayoutOf(ground), x, y, isSmooth);
    CallVirtual(ground, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5BACA0, 36, MemoryImage_BltTrianglesTex, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void DDImage_BltMatrix(SurfacePicture* ground, Picture* source, float x, float y, const Matrix3* matrix, const Rect* clip, const Colour* colour, BlitMode mode, const Rect* part, bool isSmooth) {
    source->isDrawn = true;
    if (DDImage_CheckImage3D(ground)) return D3DInterface_BltTransformed(CardOf(ground->screen), source, clip, colour, mode, part, matrix, isSmooth, x, y, true);
    DDImage_GetSurface(ground);
    {
        const SurfaceLock lock(ground);
        if (!lock) return;
        MemoryImage_BltMatrixHelper(ground, source, x, y, matrix, clip, colour, mode, part, ground->description.bits, ground->description.rowBytes, LayoutOf(ground), isSmooth);
    }
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x59CE30, 36, DDImage_BltMatrix, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void DDImage_BltTrianglesTex(SurfacePicture* ground, Picture* source, const CornerTriangle* triangles, int count, const Rect* clip, const Colour* colour, BlitMode mode, float x, float y, bool isSmooth) {
    source->isDrawn = true;
    if (DDImage_CheckImage3D(ground)) return D3DInterface_BltTriangles(CardOf(ground->screen), triangles, count, colour, mode, source, x, y, isSmooth, clip);
    DDImage_GetSurface(ground);
    {
        const SurfaceLock lock(ground);
        if (!lock) return;
        MemoryImage_BltTrianglesHelper(ground, source, triangles, count, clip, colour, mode, ground->description.bits, ground->description.rowBytes, LayoutOf(ground), x, y, isSmooth);
    }
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x59CFA0, 36, DDImage_BltTrianglesTex, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)
}  // namespace pvzre
