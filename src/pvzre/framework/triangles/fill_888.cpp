// Triangles on a ground with 8 bits of each colour.
// Each line is one of the original's copies of the filler (re/drawing.md): alpha of the picture, colours at the corners, colour of the whole, smoothed.
#include "framework/triangles/fill_triangle.h"
#include "replace.h"

namespace pvzre {
void DrawTriangleAdd_888Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B5E20, 0, DrawTriangleAdd_888Whole, eax, s0, edx, ecx, esi)
void DrawTriangle_888Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B5120, 0, DrawTriangle_888Whole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B8130, 0, DrawTriangleAdd_888WholeSmooth, eax, s0, edx, ecx, edi)
void DrawTriangle_888WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B6AB0, 0, DrawTriangle_888WholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat888, kFillCorners, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4BAD50, 0, DrawTriangleAdd_888Corners, eax, s0, edx, ecx)
void DrawTriangle_888Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4B9760, 0, DrawTriangle_888Corners, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat888, kFillCorners | kFillSmooth, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4BE240, 0, DrawTriangleAdd_888CornersSmooth, eax, s0, edx, ecx)
void DrawTriangle_888CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4BC230, 0, DrawTriangle_888CornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillCorners | kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4C1870, 0, DrawTriangleAdd_888CornersWhole, eax, s0, edx, ecx, esi)
void DrawTriangle_888CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4C01B0, 0, DrawTriangle_888CornersWhole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillCorners | kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4C4FC0, 0, DrawTriangleAdd_888CornersWholeSmooth, eax, s0, edx, ecx, esi)
void DrawTriangle_888CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4C2EE0, 0, DrawTriangle_888CornersWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat888, kFillAlpha, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4C7D00, 0, DrawTriangleAdd_888Alpha, eax, s0, edx, ecx)
void DrawTriangle_888Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4C7090, 0, DrawTriangle_888Alpha, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat888, kFillAlpha | kFillSmooth, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4C9D70, 0, DrawTriangleAdd_888AlphaSmooth, eax, s0, edx, ecx)
void DrawTriangle_888AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4C88D0, 0, DrawTriangle_888AlphaSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillAlpha | kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4CBEB0, 0, DrawTriangleAdd_888AlphaWhole, eax, s0, edx, ecx, esi)
void DrawTriangle_888AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4CB1B0, 0, DrawTriangle_888AlphaWhole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillAlpha | kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4CE200, 0, DrawTriangleAdd_888AlphaWholeSmooth, eax, s0, edx, ecx, s1)
void DrawTriangle_888AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4CCB70, 0, DrawTriangle_888AlphaWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat888, kFillAlpha | kFillCorners, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4D0E40, 0, DrawTriangleAdd_888AlphaCorners, eax, s0, edx, ecx)
void DrawTriangle_888AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha | kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4CF820, 0, DrawTriangle_888AlphaCorners, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat888, kFillAlpha | kFillCorners | kFillSmooth, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4D4380, 0, DrawTriangleAdd_888AlphaCornersSmooth, eax, s0, edx, ecx)
void DrawTriangle_888AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha | kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4D2370, 0, DrawTriangle_888AlphaCornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillAlpha | kFillCorners | kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4D7910, 0, DrawTriangleAdd_888AlphaCornersWhole, eax, s0, edx, ecx, esi)
void DrawTriangle_888AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha | kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4D6210, 0, DrawTriangle_888AlphaCornersWhole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_888AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat888, kFillAlpha | kFillCorners | kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4DB0F0, 0, DrawTriangleAdd_888AlphaCornersWholeSmooth, eax, s0, edx, ecx, s1)
void DrawTriangle_888AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat888, kFillAlpha | kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4D8FA0, 0, DrawTriangle_888AlphaCornersWholeSmooth, s0, s1, s2, s3, s4)
}  // namespace pvzre
