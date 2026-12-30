// Triangles on a ground with 16 bits, six of them green.
// Each line is one of the original's copies of the filler (re/drawing.md): alpha of the picture, colours at the corners, colour of the whole, smoothed.
#include "framework/triangles/fill_triangle.h"
#include "replace.h"

namespace pvzre {
void DrawTriangle_565Plain(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, 0>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4DD0C0, 0, DrawTriangle_565Plain, s0, s1, s2, s3, s4)

void DrawTriangle_565Smooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4DDB20, 0, DrawTriangle_565Smooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4DFCA0, 0, DrawTriangleAdd_565Whole, eax, s0, edx, ecx, esi)
void DrawTriangle_565Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4DEE70, 0, DrawTriangle_565Whole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4E2170, 0, DrawTriangleAdd_565WholeSmooth, eax, s0, edx, ecx, edi)
void DrawTriangle_565WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4E09F0, 0, DrawTriangle_565WholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat565, kFillCorners, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4E4F10, 0, DrawTriangleAdd_565Corners, eax, s0, edx, ecx)
void DrawTriangle_565Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4E3800, 0, DrawTriangle_565Corners, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat565, kFillCorners | kFillSmooth, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4E8610, 0, DrawTriangleAdd_565CornersSmooth, eax, s0, edx, ecx)
void DrawTriangle_565CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4E64B0, 0, DrawTriangle_565CornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillCorners | kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4EBE20, 0, DrawTriangleAdd_565CornersWhole, eax, s0, edx, ecx, esi)
void DrawTriangle_565CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4EA600, 0, DrawTriangle_565CornersWhole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillCorners | kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4EF770, 0, DrawTriangleAdd_565CornersWholeSmooth, eax, s0, edx, ecx, esi)
void DrawTriangle_565CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4ED520, 0, DrawTriangle_565CornersWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat565, kFillAlpha, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4F2630, 0, DrawTriangleAdd_565Alpha, eax, s0, edx, ecx)
void DrawTriangle_565Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4F18C0, 0, DrawTriangle_565Alpha, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat565, kFillAlpha | kFillSmooth, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4F4890, 0, DrawTriangleAdd_565AlphaSmooth, eax, s0, edx, ecx)
void DrawTriangle_565AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4F32D0, 0, DrawTriangle_565AlphaSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillAlpha | kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4F6BA0, 0, DrawTriangleAdd_565AlphaWhole, eax, s0, edx, ecx, esi)
void DrawTriangle_565AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4F5D70, 0, DrawTriangle_565AlphaWhole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillAlpha | kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4F90D0, 0, DrawTriangleAdd_565AlphaWholeSmooth, eax, s0, edx, ecx, s1)
void DrawTriangle_565AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4F7940, 0, DrawTriangle_565AlphaWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat565, kFillAlpha | kFillCorners, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4FBEF0, 0, DrawTriangleAdd_565AlphaCorners, eax, s0, edx, ecx)
void DrawTriangle_565AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha | kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4FA790, 0, DrawTriangle_565AlphaCorners, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture) { FillTriangle<FillFormat565, kFillAlpha | kFillCorners | kFillSmooth, true>(corners, surface, pitch, picture, nullptr); }
REPLACE_VOID(0x4FF5E0, 0, DrawTriangleAdd_565AlphaCornersSmooth, eax, s0, edx, ecx)
void DrawTriangle_565AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha | kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x4FD470, 0, DrawTriangle_565AlphaCornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillAlpha | kFillCorners | kFillWhole, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x502D50, 0, DrawTriangleAdd_565AlphaCornersWhole, eax, s0, edx, ecx, esi)
void DrawTriangle_565AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha | kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x501510, 0, DrawTriangle_565AlphaCornersWhole, s0, s1, s2, s3, s4)

void DrawTriangleAdd_565AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { FillTriangle<FillFormat565, kFillAlpha | kFillCorners | kFillWhole | kFillSmooth, true>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x506710, 0, DrawTriangleAdd_565AlphaCornersWholeSmooth, eax, s0, edx, ecx, s1)
void DrawTriangle_565AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat565, kFillAlpha | kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x5044C0, 0, DrawTriangle_565AlphaCornersWholeSmooth, s0, s1, s2, s3, s4)
}  // namespace pvzre
