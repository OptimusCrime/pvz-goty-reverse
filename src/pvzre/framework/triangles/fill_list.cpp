// The table of the 62 drawers and what uses it (re/drawing.md, "Triangles without 3D").
#include "framework/tables/picture_tables.h"
#include "game_data.h"
#include "framework/triangles/fill_list.h"
#include "framework/graphics/blit_shared.h"
#include "replace.h"

namespace pvzre {
// fill_8888.cpp, fill_888.cpp, fill_565.cpp, fill_555.cpp
void DrawTriangle_8888Plain(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888Smooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_8888AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_888AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565Plain(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565Smooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_565AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555Plain(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555Smooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555Whole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555WholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555Corners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555CornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555CornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555CornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555Alpha(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555AlphaSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555AlphaWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555AlphaWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555AlphaCorners(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555AlphaCornersSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555AlphaCornersWhole(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);
void DrawTriangle_555AlphaCornersWholeSmooth(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole);

inline constexpr GamePlace<TriangleDrawer> g_triangleDrawers{0x731DB0};  // 32 of each layout, by options

namespace {
constexpr Real kOneIn65536ths = 65536.0;
constexpr unsigned kOptionSets = 16;

// The original's drawers; the first two of the layout with alpha also serve the one without.
struct LayoutDrawers { FillLayout layout; std::uintptr_t drawers[kOptionSets]; };
const LayoutDrawers kDrawers[] = {
    {FillLayout::k8888, {
        PLACE_OF(0x4B4720, DrawTriangle_8888Plain),
        PLACE_OF(0x49D560, DrawTriangle_8888Smooth),
        PLACE_OF(0x49E800, DrawTriangle_8888Whole),
        PLACE_OF(0x49F770, DrawTriangle_8888WholeSmooth),
        PLACE_OF(0x4A0FE0, DrawTriangle_8888Corners),
        PLACE_OF(0x4A27B0, DrawTriangle_8888CornersSmooth),
        PLACE_OF(0x4A49C0, DrawTriangle_8888CornersWhole),
        PLACE_OF(0x4A6290, DrawTriangle_8888CornersWholeSmooth),
        PLACE_OF(0x4A8590, DrawTriangle_8888Alpha),
        PLACE_OF(0x4A93F0, DrawTriangle_8888AlphaSmooth),
        PLACE_OF(0x4AAA50, DrawTriangle_8888AlphaWhole),
        PLACE_OF(0x4AB970, DrawTriangle_8888AlphaWholeSmooth),
        PLACE_OF(0x4AD190, DrawTriangle_8888AlphaCorners),
        PLACE_OF(0x4AE9A0, DrawTriangle_8888AlphaCornersSmooth),
        PLACE_OF(0x4B0B70, DrawTriangle_8888AlphaCornersWhole),
        PLACE_OF(0x4B2490, DrawTriangle_8888AlphaCornersWholeSmooth),
    }},
    {FillLayout::k888, {
        PLACE_OF(0x4B4720, DrawTriangle_8888Plain),
        PLACE_OF(0x49D560, DrawTriangle_8888Smooth),
        PLACE_OF(0x4B5120, DrawTriangle_888Whole),
        PLACE_OF(0x4B6AB0, DrawTriangle_888WholeSmooth),
        PLACE_OF(0x4B9760, DrawTriangle_888Corners),
        PLACE_OF(0x4BC230, DrawTriangle_888CornersSmooth),
        PLACE_OF(0x4C01B0, DrawTriangle_888CornersWhole),
        PLACE_OF(0x4C2EE0, DrawTriangle_888CornersWholeSmooth),
        PLACE_OF(0x4C7090, DrawTriangle_888Alpha),
        PLACE_OF(0x4C88D0, DrawTriangle_888AlphaSmooth),
        PLACE_OF(0x4CB1B0, DrawTriangle_888AlphaWhole),
        PLACE_OF(0x4CCB70, DrawTriangle_888AlphaWholeSmooth),
        PLACE_OF(0x4CF820, DrawTriangle_888AlphaCorners),
        PLACE_OF(0x4D2370, DrawTriangle_888AlphaCornersSmooth),
        PLACE_OF(0x4D6210, DrawTriangle_888AlphaCornersWhole),
        PLACE_OF(0x4D8FA0, DrawTriangle_888AlphaCornersWholeSmooth),
    }},
    {FillLayout::k565, {
        PLACE_OF(0x4DD0C0, DrawTriangle_565Plain),
        PLACE_OF(0x4DDB20, DrawTriangle_565Smooth),
        PLACE_OF(0x4DEE70, DrawTriangle_565Whole),
        PLACE_OF(0x4E09F0, DrawTriangle_565WholeSmooth),
        PLACE_OF(0x4E3800, DrawTriangle_565Corners),
        PLACE_OF(0x4E64B0, DrawTriangle_565CornersSmooth),
        PLACE_OF(0x4EA600, DrawTriangle_565CornersWhole),
        PLACE_OF(0x4ED520, DrawTriangle_565CornersWholeSmooth),
        PLACE_OF(0x4F18C0, DrawTriangle_565Alpha),
        PLACE_OF(0x4F32D0, DrawTriangle_565AlphaSmooth),
        PLACE_OF(0x4F5D70, DrawTriangle_565AlphaWhole),
        PLACE_OF(0x4F7940, DrawTriangle_565AlphaWholeSmooth),
        PLACE_OF(0x4FA790, DrawTriangle_565AlphaCorners),
        PLACE_OF(0x4FD470, DrawTriangle_565AlphaCornersSmooth),
        PLACE_OF(0x501510, DrawTriangle_565AlphaCornersWhole),
        PLACE_OF(0x5044C0, DrawTriangle_565AlphaCornersWholeSmooth),
    }},
    {FillLayout::k555, {
        PLACE_OF(0x508740, DrawTriangle_555Plain),
        PLACE_OF(0x5091A0, DrawTriangle_555Smooth),
        PLACE_OF(0x50A4F0, DrawTriangle_555Whole),
        PLACE_OF(0x50B2A0, DrawTriangle_555WholeSmooth),
        PLACE_OF(0x50C970, DrawTriangle_555Corners),
        PLACE_OF(0x50DF80, DrawTriangle_555CornersSmooth),
        PLACE_OF(0x510050, DrawTriangle_555CornersWhole),
        PLACE_OF(0x511740, DrawTriangle_555CornersWholeSmooth),
        PLACE_OF(0x513850, DrawTriangle_555Alpha),
        PLACE_OF(0x514550, DrawTriangle_555AlphaSmooth),
        PLACE_OF(0x515A40, DrawTriangle_555AlphaWhole),
        PLACE_OF(0x5167E0, DrawTriangle_555AlphaWholeSmooth),
        PLACE_OF(0x517ED0, DrawTriangle_555AlphaCorners),
        PLACE_OF(0x519520, DrawTriangle_555AlphaCornersSmooth),
        PLACE_OF(0x51B5B0, DrawTriangle_555AlphaCornersWhole),
        PLACE_OF(0x51CCC0, DrawTriangle_555AlphaCornersWholeSmooth),
    }}};

unsigned PlaceOf(bool textured, bool alpha, bool corners, bool whole, bool smooth, FillLayout layout) {
    const unsigned options = (textured ? kFillTextured : 0) | (alpha ? kFillAlpha : 0) | (corners ? kFillCorners : 0) | (whole ? kFillWhole : 0) | (smooth ? kFillSmooth : 0);
    switch (layout) {
        case FillLayout::k888: return options | 0x20;
        case FillLayout::k565: return options | 0x40;
        case FillLayout::k555: return options | 0x60;
        default: return options;
    }
}
std::int32_t In65536ths(Real value) { return CutToWhole(value * kOneIn65536ths); }

FillPicture PictureFor(MemoryPicture* picture) {
    FillPicture out;
    out.pixels = CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetBits);
    out.width = picture->width;
    out.height = picture->height;
    out.pixelCount = picture->width * picture->height;
    int bits = 0;
    for (std::uint32_t rest = out.width >> 1; rest; rest >>= 1) ++bits;
    out.shift = 16 - bits;
    out.highestU = (picture->width - 1) << 16;
    out.highestV = (picture->height - 1) << 16;
    return out;
}
}  // namespace

void AddTriangleDrawer(bool textured, bool alpha, bool corners, bool whole, FillLayout layout, bool smooth, TriangleDrawer drawer) {
    g_triangleDrawers[PlaceOf(textured, alpha, corners, whole, smooth, layout)] = drawer;
}
REPLACE_VOID(0x63F6B0, 0, AddTriangleDrawer, s0, s1, s2, s3, s4, s5, s6)

void RegisterTriangleDrawers() {
    for (const LayoutDrawers& set : kDrawers)
        for (unsigned options = 0; options < kOptionSets; ++options)
            AddTriangleDrawer(true, options & kFillAlpha, options & kFillCorners, options & kFillWhole, set.layout, options & kFillSmooth, reinterpret_cast<TriangleDrawer>(set.drawers[options]));
}
REPLACE_VOID(0x51EE30, 0, RegisterTriangleDrawers, eax)

void Software_PickDrawer(bool textured, bool alpha, bool corners, bool whole, FillCorner* triangle, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* tint, FillLayout layout, bool smooth) {
    if (const TriangleDrawer drawer = g_triangleDrawers[PlaceOf(textured, alpha, corners, whole, smooth, layout)]) drawer(triangle, surface, pitch, picture, tint);
}
REPLACE_VOID(0x63F770, 0, Software_PickDrawer, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)

// The corners make a strip: each one from the third on closes a triangle with the two before it.
void Software_DrawTriangles(Corner* corners, int count, MemoryPicture* picture, const Colour* colour, int, const Rect* clip, void* surface, std::uint32_t pitch, FillLayout layout, bool smooth, bool cornerColours) {
    const float left = static_cast<float>(clip->x), top = static_cast<float>(clip->y);
    const float right = static_cast<float>(clip->x + clip->width - 1), bottom = static_cast<float>(clip->y + clip->height - 1);
    const FillTint tint{static_cast<std::uint32_t>(colour->alpha), static_cast<std::uint32_t>(colour->red), static_cast<std::uint32_t>(colour->green), static_cast<std::uint32_t>(colour->blue)};
    const bool isTinted = colour->red != g_white.red || colour->green != g_white.green || colour->blue != g_white.blue || colour->alpha != g_white.alpha;
    if (picture) CallVirtual(picture, &MemoryPictureTable::CommitBits);
    const bool hasAlpha = picture && (picture->isPartlyClear || picture->hasClearPixels || smooth);

    FillPicture texture{};
    FillCorner fill[kFillMostCorners];
    for (int i = 0; i + 3 <= count; ++i) {
        Corner* const first = corners + i;
        Corner* triangle[3] = {first, first + (i % 2 ? 2 : 1), first + (i % 2 ? 1 : 2)};  // every other one the other way round
        Corner* cut[kFillMostCorners];
        const int kept = Software_ClipTriangle(cut, triangle, left, right, top, bottom);
        if (kept == 0) continue;
        for (int k = 0; k < kept; ++k) {
            const Corner& c = *cut[k];
            fill[k].x = In65536ths(c.x);
            fill[k].y = In65536ths(c.y);
            if (picture) {
                fill[k].u = In65536ths(static_cast<Real>(picture->width) * c.u);
                fill[k].v = In65536ths(static_cast<Real>(picture->height) * c.v);
            }
            if (cornerColours) {
                fill[k].alpha = static_cast<std::int32_t>(c.colour >> 8 & 0xFF0000);
                fill[k].red = static_cast<std::int32_t>(c.colour & 0xFF0000);
                fill[k].green = static_cast<std::int32_t>(c.colour << 8 & 0xFF0000);
                fill[k].blue = static_cast<std::int32_t>(c.colour << 16 & 0xFF0000);
            }
        }
        if (picture) texture = PictureFor(picture);
        // A fan round the first corner. The drawers for corner colours with a colour of the whole write that into the corners, so the ones used again get darker each time.
        for (int k = 2; k < kept; ++k) {
            if (k > 2) {
                fill[1] = fill[k - 1];
                fill[2] = fill[k];
            }
            Software_PickDrawer(picture != nullptr, hasAlpha, cornerColours, isTinted, fill, surface, pitch, &texture, &tint, layout, smooth);
        }
    }
}
REPLACE_VOID(0x63F110, 0, Software_DrawTriangles, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)
}  // namespace pvzre
