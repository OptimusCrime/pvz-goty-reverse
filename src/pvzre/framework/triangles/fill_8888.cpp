// Triangles on a ground with 8 bits of each colour and an alpha of its own. Added light is not drawn here at all. The first two also serve the ground without alpha.
// Each line is one of the original's copies of the filler (re/drawing.md): alpha of the picture, colours at the corners, colour of the whole, smoothed.
#include "framework/triangles/fill_triangle.h"
#include "replace.h"

namespace pvzre {
void DrawTriangle_8888Plain(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, 0>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B4720, 0, DrawTriangle_8888Plain, s0, s1, s2, s3, s4)

void DrawTriangle_8888Smooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x49D560, 0, DrawTriangle_8888Smooth, s0, s1, s2, s3, s4)

void DrawTriangle_8888Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x49E800, 0, DrawTriangle_8888Whole, s0, s1, s2, s3, s4)

void DrawTriangle_8888WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x49F770, 0, DrawTriangle_8888WholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_8888Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4A0FE0, 0, DrawTriangle_8888Corners, s0, s1, s2, s3, s4)

void DrawTriangle_8888CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4A27B0, 0, DrawTriangle_8888CornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_8888CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4A49C0, 0, DrawTriangle_8888CornersWhole, s0, s1, s2, s3, s4)

void DrawTriangle_8888CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4A6290, 0, DrawTriangle_8888CornersWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_8888Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4A8590, 0, DrawTriangle_8888Alpha, s0, s1, s2, s3, s4)

void DrawTriangle_8888AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4A93F0, 0, DrawTriangle_8888AlphaSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_8888AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4AAA50, 0, DrawTriangle_8888AlphaWhole, s0, s1, s2, s3, s4)

void DrawTriangle_8888AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4AB970, 0, DrawTriangle_8888AlphaWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_8888AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha | kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4AD190, 0, DrawTriangle_8888AlphaCorners, s0, s1, s2, s3, s4)

void DrawTriangle_8888AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha | kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4AE9A0, 0, DrawTriangle_8888AlphaCornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_8888AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha | kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B0B70, 0, DrawTriangle_8888AlphaCornersWhole, s0, s1, s2, s3, s4)

void DrawTriangle_8888AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat8888, kFillAlpha | kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B2490, 0, DrawTriangle_8888AlphaCornersWholeSmooth, s0, s1, s2, s3, s4)
}  // namespace pvzre
