// A canvas: made, copied, its state kept and put back, its clip, shift and scale (re/framework_fonts.md, re/framework_textures.md).
#include "game_data.h"
#include "framework/graphics/graphics_shared.h"
#include "framework/library.h"

namespace pvzre::graphics {
namespace {
constexpr GamePlace<void> kGraphicsTable{0x6FDE84};

// Field by field: what lies between and behind them stays as it is.
void CopyState(GraphicsState& to, const GraphicsState& from) {
    to.target = from.target;
    to.x = from.x;
    to.y = from.y;
    to.clip = from.clip;
    to.font = from.font;
    to.colour = from.colour;
    to.mode = from.mode;
    to.colorizeImages = from.colorizeImages;
    to.fastStretch = from.fastStretch;
    to.readsColourCodes = from.readsColourCodes;
    to.linearBlend = from.linearBlend;
    to.scaleX = from.scaleX;
    to.scaleY = from.scaleY;
    to.originX = from.originX;
    to.originY = from.originY;
    to.is3D = from.is3D;
}
int Shifted(float shift, int at) { return static_cast<int>(static_cast<double>(shift) + at); }
Rect WholePicture(const Graphics* g) { return {0, 0, g->now.target->width, g->now.target->height}; }
}  // namespace

void Graphics_CopyStateFrom(GraphicsState* state, const GraphicsState* from) { CopyState(*state, *from); }
REPLACE_VOID(0x59E5C0, 4, Graphics_CopyStateFrom, ecx, s0)

Graphics* Graphics_ConstructCopy(Graphics* g, const Graphics* from) {
    g->now.clip = {0, 0, 0, 0};
    g->now.colour = {0, 0, 0, kOpaque};
    g->table = kGraphicsTable;
    States_Construct(&g->kept);
    CopyState(g->now, from->now);
    return g;
}
REPLACE(0x59E6C0, 4, Graphics_ConstructCopy, ecx, s0)

Graphics* Graphics_Construct(Graphics* g, Image* target) {
    g->now.colour = {0, 0, 0, kOpaque};
    g->table = kGraphicsTable;
    States_Construct(&g->kept);
    g->now.x = g->now.y = 0;
    g->now.scaleX = g->now.scaleY = 1;
    g->now.originX = g->now.originY = 0;
    g->now.font = nullptr;
    g->now.target = target;
    g->now.mode = DrawMode::Over;
    g->now.colorizeImages = g->now.fastStretch = g->now.linearBlend = false;
    g->now.readsColourCodes = true;
    g->now.is3D = target && Image_IsOnScreen3D(target);
    if (!target) g->now.target = &g_noImage;
    g->now.clip = WholePicture(g);
    return g;
}
REPLACE(0x59E760, 4, Graphics_Construct, ecx, s0)

void Graphics_Destruct(Graphics* g) {
    g->table = kGraphicsTable;
    States_Destruct(&g->kept);
}
REPLACE_VOID(0x59E8C0, 0, Graphics_Destruct, ecx)

Graphics* Graphics_Delete(Graphics* g, int how) { return DeleteWith(g, how, Graphics_Destruct); }
REPLACE(0x59E730, 4, Graphics_Delete, ecx, s0)

Graphics* Graphics_Create(const Graphics* g) { return Graphics_ConstructCopy(static_cast<Graphics*>(Library_New(sizeof(Graphics))), g); }
REPLACE(0x59E9B0, 0, Graphics_Create, ecx)

void Graphics_PushState(Graphics* g) {
    States_AddLast(&g->kept, &g->now);
}
REPLACE_VOID(0x59E8F0, 0, Graphics_PushState, ecx)

void Graphics_PopState(Graphics* g) {
    if (g->kept.count == 0) return;
    CopyState(g->now, *States_Last(&g->kept));
    States_RemoveLast(&g->kept);
}
REPLACE_VOID(0x59E970, 0, Graphics_PopState, ecx)

Font* Graphics_GetFont(const Graphics* g) { return g->now.font; }
REPLACE(0x59EA30, 0, Graphics_GetFont, ecx)

void Graphics_SetFont(Graphics* g, Font* font) { g->now.font = font; }
REPLACE_VOID(0x59EA50, 4, Graphics_SetFont, ecx, s0)

void Graphics_SetColor(Graphics* g, const Colour* colour) { g->now.colour = *colour; }
REPLACE_VOID(0x59EA70, 4, Graphics_SetColor, ecx, s0)

const Colour* Graphics_GetColor(const Graphics* g) { return &g->now.colour; }
REPLACE(0x59EAA0, 0, Graphics_GetColor, ecx)

void Graphics_SetDrawMode(Graphics* g, DrawMode mode) { g->now.mode = mode; }
REPLACE_VOID(0x59EAC0, 4, Graphics_SetDrawMode, ecx, s0)

DrawMode Graphics_GetDrawMode(const Graphics* g) { return g->now.mode; }
REPLACE(0x59EAE0, 0, Graphics_GetDrawMode, ecx)

void Graphics_SetColorizeImages(Graphics* g, bool colorize) { g->now.colorizeImages = colorize; }
REPLACE_VOID(0x59EB00, 4, Graphics_SetColorizeImages, ecx, s0)

bool Graphics_GetColorizeImages(const Graphics* g) { return g->now.colorizeImages; }
REPLACE(0x59EB20, 0, Graphics_GetColorizeImages, ecx)

void Graphics_SetFastStretch(Graphics* g, bool fast) { g->now.fastStretch = fast; }
REPLACE_VOID(0x59EB40, 4, Graphics_SetFastStretch, ecx, s0)

void Graphics_SetLinearBlend(Graphics* g, bool linear) { g->now.linearBlend = linear; }
REPLACE_VOID(0x59EB60, 4, Graphics_SetLinearBlend, ecx, s0)

void Graphics_ClearClipRect(Graphics* g) { g->now.clip = WholePicture(g); }
REPLACE_VOID(0x59FAC0, 0, Graphics_ClearClipRect, ecx)

// Never larger than the picture.
void Graphics_SetClipRect(Graphics* g, int x, int y, int width, int height) {
    const Rect wanted{Shifted(g->now.x, x), Shifted(g->now.y, y), width, height}, whole = WholePicture(g);
    Rect_Intersection(&g->now.clip, &whole, &wanted);
}
REPLACE_VOID(0x59FB10, 16, Graphics_SetClipRect, ecx, s0, s1, s2, s3)

void Graphics_SetClipRectOf(Graphics* g, const Rect* rect) { Graphics_SetClipRect(g, rect->x, rect->y, rect->width, rect->height); }
REPLACE_VOID(0x59FBB0, 4, Graphics_SetClipRectOf, ecx, s0)

void Graphics_ClipRect(Graphics* g, int x, int y, int width, int height) {
    const Rect wanted{Shifted(g->now.x, x), Shifted(g->now.y, y), width, height}, before = g->now.clip;
    Rect_Intersection(&g->now.clip, &before, &wanted);
}
REPLACE_VOID(0x59FBE0, 16, Graphics_ClipRect, ecx, s0, s1, s2, s3)

void Graphics_ClipRectOf(Graphics* g, const Rect* rect) { Graphics_ClipRect(g, rect->x, rect->y, rect->width, rect->height); }
REPLACE_VOID(0x59FC60, 4, Graphics_ClipRectOf, ecx, s0)

void Graphics_Translate(Graphics* g, int x, int y) {
    g->now.x = static_cast<float>(static_cast<double>(g->now.x) + x);
    g->now.y = static_cast<float>(static_cast<double>(g->now.y) + y);
}
REPLACE_VOID(0x59FC90, 8, Graphics_Translate, ecx, s0, s1)

void Graphics_SetScale(Graphics* g, float scaleX, float scaleY, float originX, float originY) {
    g->now.scaleX = scaleX;
    g->now.scaleY = scaleY;
    g->now.originX = originX + g->now.x;
    g->now.originY = originY + g->now.y;
}
REPLACE_VOID(0x59FCC0, 16, Graphics_SetScale, ecx, s0, s1, s2, s3)
}  // namespace pvzre::graphics
