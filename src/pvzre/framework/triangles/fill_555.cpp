// Triangles on a ground with 15 bits. Added light is not drawn here at all.
// Each line is one of the original's copies of the filler (re/drawing.md): alpha of the picture, colours at the corners, colour of the whole, smoothed.
#include "framework/triangles/fill_triangle.h"
#include "replace.h"

namespace pvzre {
void DrawTriangle_555Plain(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, 0>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x508740, 0, DrawTriangle_555Plain, s0, s1, s2, s3, s4)

void DrawTriangle_555Smooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x5091A0, 0, DrawTriangle_555Smooth, s0, s1, s2, s3, s4)

void DrawTriangle_555Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x50A4F0, 0, DrawTriangle_555Whole, s0, s1, s2, s3, s4)

void DrawTriangle_555WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x50B2A0, 0, DrawTriangle_555WholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_555Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x50C970, 0, DrawTriangle_555Corners, s0, s1, s2, s3, s4)

void DrawTriangle_555CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x50DF80, 0, DrawTriangle_555CornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_555CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x510050, 0, DrawTriangle_555CornersWhole, s0, s1, s2, s3, s4)

void DrawTriangle_555CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x511740, 0, DrawTriangle_555CornersWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_555Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x513850, 0, DrawTriangle_555Alpha, s0, s1, s2, s3, s4)

void DrawTriangle_555AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x514550, 0, DrawTriangle_555AlphaSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_555AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x515A40, 0, DrawTriangle_555AlphaWhole, s0, s1, s2, s3, s4)

void DrawTriangle_555AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x5167E0, 0, DrawTriangle_555AlphaWholeSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_555AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha | kFillCorners>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x517ED0, 0, DrawTriangle_555AlphaCorners, s0, s1, s2, s3, s4)

void DrawTriangle_555AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha | kFillCorners | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x519520, 0, DrawTriangle_555AlphaCornersSmooth, s0, s1, s2, s3, s4)

void DrawTriangle_555AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha | kFillCorners | kFillWhole>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x51B5B0, 0, DrawTriangle_555AlphaCornersWhole, s0, s1, s2, s3, s4)

void DrawTriangle_555AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) { DrawTriangle<FillFormat555, kFillAlpha | kFillCorners | kFillWhole | kFillSmooth>(corners, surface, pitch, picture, whole); }
REPLACE_VOID(0x51CCC0, 0, DrawTriangle_555AlphaCornersWholeSmooth, s0, s1, s2, s3, s4)
}  // namespace pvzre
