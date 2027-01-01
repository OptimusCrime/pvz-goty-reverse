// Collecting the triangles of one picture and drawing them (re/drawing.md).
#include "layout.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/drawing.h"
#include "game_data.h"
#include "game/board/board_walk.h"
#include "game/effects/triangles_shared.h"
#include "game/object_calls.h"

namespace pvzre {
struct PagePicture {
    char unknown0[0x4];
    bool drawnOnce;                           // 0x4
    char unknown5[0x1f];
    int width;                                // 0x24
    int height;                               // 0x28
    char unknown2C[0x18];
    unsigned flags;                           // 0x44
};
static_assert(In32Bits(sizeof(PagePicture) == 0x48));
struct CanvasPlace { float x, y; };
struct Program; bool SexyAppBase_Is3D(Program* program);
inline bool App_Is3D(App* app) { return Same<bool>(SexyAppBase_Is3D, app); }
void Image_FillEdges(void* picture);
bool Image_IsOnScreen3D(void* image);
bool Image_IsOnScreen3D(void* image);
inline bool Image_IsScreen3D(void* target) { return Same<bool>(Image_IsOnScreen3D, target); }
inline const CanvasPlace* Matrix3_TransformPoint(const float* matrix, CanvasPlace* result, const CanvasPlace* place) { return Same<const CanvasPlace*>(static_cast<graphics::PointF* (*)(const graphics::Matrix3*, graphics::PointF*, const graphics::PointF*)>(pvzre::graphics::Matrix3_TransformPoint), matrix, result, place); }
inline void D3DInterface_BltTriangles(void* card, const Corner* corners, int count, const Colour* colour, int mode, void* picture, float x, float y, bool smooth, const Rect* maybeClip) {
    graphics::D3DInterface_BltTriangles(static_cast<graphics::D3DInterface*>(card), reinterpret_cast<const graphics::Triangle*>(corners), count, colour, static_cast<graphics::DrawMode>(mode), static_cast<MemoryPicture*>(picture), x, y, smooth, maybeClip);
}
inline bool& g_addingWithoutCard = GameVariable<bool>(0x731C86);  // the program's own drawing asks for it

namespace {
constexpr unsigned kEdgesToFill = 0x1000;
constexpr int kAdded = 1;
struct PageEdges { float left, top, right, bottom; };
}  // namespace

void Triangles_DrawAll(Triangles* triangles, Graphics* g) {
    if (!triangles->picture || triangles->count == 0) return;
    if (!App_Is3D(g_newRecordsApp) && triangles->mode == kAdded) g_addingWithoutCard = true;
    PagePicture* const picture = static_cast<PagePicture*>(triangles->picture);
    if (picture->flags & kEdgesToFill) {
        Image_FillEdges(picture);
        picture->flags &= ~kEdgesToFill;
    }
    const int smooth = reinterpret_cast<const unsigned char*>(g)[0x4B];
    if (Image_IsOnScreen3D(g->target)) {
        static_cast<PagePicture*>(triangles->picture)->drawnOnce = true;
        void* const screen = *reinterpret_cast<void**>(static_cast<char*>(g->target) + 0x6C);
        void* const card = *reinterpret_cast<void**>(static_cast<char*>(screen) + 0x30);
        D3DInterface_BltTriangles(card, triangles->corners, triangles->count, &g_white, triangles->mode, triangles->picture, 0, 0, smooth, nullptr);
    } else {
        const Rect page{0, 0, kPageWidth, kPageHeight};
        CallVirtual<void>(g->target, kTargetTriangles, triangles->picture, triangles->corners, triangles->count, &page, &g_white, triangles->mode, 0.0f, 0.0f, smooth);
    }
    triangles->count = 0;
    g_addingWithoutCard = false;
}
REPLACE_VOID(0x44A8A0, 4, Triangles_DrawAll, esi, s0)

// One cell of a picture as two triangles, its middle put in place by the matrix.
void Triangles_AddPicture(const int* clip, Triangles* triangles, Graphics* g, void* picture, const float* matrix, const Colour* colour, int mode, const Rect* part) {
    if (triangles->count > 0 && (triangles->mode != mode || triangles->picture != picture)) Triangles_DrawAll(triangles, g);
    triangles->picture = picture;
    triangles->mode = mode;
    const float x0 = static_cast<float>(-part->width * 0.5), y0 = static_cast<float>(-part->height * 0.5);
    const float x1 = static_cast<float>(static_cast<double>(x0) + part->width), y1 = static_cast<float>(static_cast<double>(y0) + part->height);
    const CanvasPlace corners[4] = {{x0, y0}, {x0, y1}, {x1, y0}, {x1, y1}};
    CanvasPlace at[4];
    for (int i = 0; i < 4; ++i) {
        CanvasPlace moved;
        at[i] = *Matrix3_TransformPoint(matrix, &moved, &corners[i]);
        at[i].x = static_cast<float>(at[i].x - 0.5);
        at[i].y = static_cast<float>(at[i].y - 0.5);
    }
    const PagePicture& whole = *static_cast<PagePicture*>(triangles->picture);
    const float perColumn = static_cast<float>(1.0 / whole.width), perRow = static_cast<float>(1.0 / whole.height);
    const float u0 = static_cast<float>(static_cast<double>(part->x) * perColumn), v0 = static_cast<float>(static_cast<double>(part->y) * perRow);
    const float u1 = static_cast<float>(static_cast<double>(part->x + part->width) * perColumn), v1 = static_cast<float>(static_cast<double>(part->y + part->height) * perRow);
    const std::uint32_t tint = Color_ToInt(colour);

    const Rect& page = *reinterpret_cast<const Rect*>(clip);
    const PageEdges edges{static_cast<float>(page.x), static_cast<float>(page.y), static_cast<float>(page.x + page.width), static_cast<float>(page.y + page.height)};
    const auto liesWithin = [&] {
        for (const CanvasPlace& p : at) if (!(edges.left <= p.x && p.x <= edges.right && edges.top <= p.y && p.y <= edges.bottom)) return false;
        return true;
    };
    const bool isWholePage = page.x == 0 && page.y == 0 && page.width == kPageWidth && page.height == kPageHeight;
    const bool uncut = triangles->count + 2 <= kMostTriangles && ((isWholePage && App_Is3D(g_newRecordsApp)) || liesWithin());

    Corner own[6];
    Corner* to = own;
    if (uncut) {
        to = &triangles->corners[3 * triangles->count];
        triangles->count += 2;
    }
    to[0] = {at[0].x, at[0].y, u0, v0, tint};
    to[1] = {at[1].x, at[1].y, u0, v1, tint};
    to[2] = {at[2].x, at[2].y, u1, v0, tint};
    to[3] = {at[2].x, at[2].y, u1, v0, tint};
    to[4] = {at[1].x, at[1].y, u0, v1, tint};
    to[5] = {at[3].x, at[3].y, u1, v1, tint};
    if (uncut) {
        if (triangles->count == kMostTriangles) Triangles_DrawAll(triangles, g);
        return;
    }
    for (int half = 0; half < 2; ++half) {
        Corner* left[64];
        const int count = Triangles_ClipAll(own + 3 * half, left, edges.left, edges.right, edges.top, edges.bottom);
        for (int i = 0; i < count - 2; ++i) {  // a fan round its first corner
            Corner* const next = &triangles->corners[3 * triangles->count];
            next[0] = *left[0];
            next[1] = *left[i + 1];
            next[2] = *left[i + 2];
            if (++triangles->count == kMostTriangles) Triangles_DrawAll(triangles, g);
        }
    }
}
REPLACE_VOID(0x44A9C0, 24, Triangles_AddPicture, eax, edi, s0, s1, s2, s3, s4, s5)
}  // namespace pvzre
