// The table of the 62 drawers and what uses it (re/drawing.md, "Triangles without 3D").
#include "framework/tables/picture_tables.h"
#include "game_data.h"
#include "framework/triangles/fill_list.h"
#include "framework/graphics/blit_shared.h"
#include "replace.h"

namespace pvzre {
inline constexpr GamePlace<TriangleDrawer> g_triangleDrawers{0x731DB0};  // 32 of each layout, by options

namespace {
constexpr double kOneIn65536ths = 65536.0;
constexpr unsigned kOptionSets = 16;

// The original's drawers; the first two of the layout with alpha also serve the one without.
struct LayoutDrawers { FillLayout layout; std::uintptr_t drawers[kOptionSets]; };
constexpr LayoutDrawers kDrawers[] = {
    {FillLayout::k8888, {0x4B4720, 0x49D560, 0x49E800, 0x49F770, 0x4A0FE0, 0x4A27B0, 0x4A49C0, 0x4A6290, 0x4A8590, 0x4A93F0, 0x4AAA50, 0x4AB970, 0x4AD190, 0x4AE9A0, 0x4B0B70, 0x4B2490}},
    {FillLayout::k888, {0x4B4720, 0x49D560, 0x4B5120, 0x4B6AB0, 0x4B9760, 0x4BC230, 0x4C01B0, 0x4C2EE0, 0x4C7090, 0x4C88D0, 0x4CB1B0, 0x4CCB70, 0x4CF820, 0x4D2370, 0x4D6210, 0x4D8FA0}},
    {FillLayout::k565, {0x4DD0C0, 0x4DDB20, 0x4DEE70, 0x4E09F0, 0x4E3800, 0x4E64B0, 0x4EA600, 0x4ED520, 0x4F18C0, 0x4F32D0, 0x4F5D70, 0x4F7940, 0x4FA790, 0x4FD470, 0x501510, 0x5044C0}},
    {FillLayout::k555, {0x508740, 0x5091A0, 0x50A4F0, 0x50B2A0, 0x50C970, 0x50DF80, 0x510050, 0x511740, 0x513850, 0x514550, 0x515A40, 0x5167E0, 0x517ED0, 0x519520, 0x51B5B0, 0x51CCC0}}};

unsigned PlaceOf(bool textured, bool alpha, bool corners, bool whole, bool smooth, FillLayout layout) {
    const unsigned options = (textured ? kFillTextured : 0) | (alpha ? kFillAlpha : 0) | (corners ? kFillCorners : 0) | (whole ? kFillWhole : 0) | (smooth ? kFillSmooth : 0);
    switch (layout) {
        case FillLayout::k888: return options | 0x20;
        case FillLayout::k565: return options | 0x40;
        case FillLayout::k555: return options | 0x60;
        default: return options;
    }
}
std::int32_t In65536ths(double value) { return CutToWhole(value * kOneIn65536ths); }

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
                fill[k].u = In65536ths(static_cast<double>(picture->width) * c.u);
                fill[k].v = In65536ths(static_cast<double>(picture->height) * c.v);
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
