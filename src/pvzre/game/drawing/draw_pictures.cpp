// Pictures and single cells of them, moved, stretched or through a matrix (re/drawing.md), and a line of text about a place (re/text.md).
#include "framework/tables/font_tables.h"
#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"

namespace pvzre {
void Image_DrawTransformed(void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode);
void Image_FillEdges(void* picture);
bool Image_IsOnScreen3D(void* image);
bool Image_IsOnScreen3D(void* image);
inline bool Image_IsScreen3D(void* target) { return Same<bool>(Image_IsOnScreen3D, target); }
inline void D3DInterface_BltTransformed(void* card, void* picture, const Rect* maybeClip, const Colour* colour, int mode, const Rect* part, const float* matrix, bool smooth, float x, float y, bool centred) {
    graphics::D3DInterface_BltTransformed(static_cast<graphics::D3DInterface*>(card), static_cast<MemoryPicture*>(picture), maybeClip, colour, static_cast<graphics::DrawMode>(mode), part, reinterpret_cast<const graphics::Matrix3*>(matrix), smooth, x, y, centred);
}
inline bool& g_addsInSoftware = GameVariable<bool>(0x731C86);  // the triangles drawn without a graphics card are added (re/drawing.md)

namespace {
constexpr double kHalf = 0.5;
float Placed(double place) { return static_cast<float>(place); }

// Stretched about a middle.
void DrawAbout(void* picture, Graphics* g, const Rect& part, float x, float y, float scaleX, float scaleY) {
    const float matrix[9] = {scaleX, 0, x, 0, scaleY, y, 0, 0, 1};
    Image_DrawTransformed(picture, g, &part, matrix, &g->look[kClipAt], &TintOf(*g), ModeOf(*g));
}
}  // namespace

// The shadow, stretched, from its corner.
void Image_DrawStretched(Graphics* g, int x, int y, float scaleX, float scaleY) {
    void* const picture = g_pictureShadow;
    const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
    const int toHeight = Nearest(static_cast<float>(static_cast<double>(height) * scaleY)), toWidth = Nearest(static_cast<float>(static_cast<double>(width) * scaleX));
    const Rect to{x, y, toWidth, toHeight}, whole{0, 0, width, height};
    Graphics_DrawImagePartStretched(g, picture, &to, &whole);
}
REPLACE_VOID(0x5200F0, 0, Image_DrawStretched, s0, s1, s2, s3, s4)

void Image_DrawCellPlain(void* picture, Graphics* g, float x, float y, int cell) {
    const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
    const Rect part{width * cell, 0, width, height};
    Graphics_DrawImagePartF(g, picture, x, y, &part);
}
REPLACE_VOID(0x520960, 0, Image_DrawCellPlain, esi, s0, s1, s2, s3)

// Everything that is stretched or turned ends here. With a graphics card moved by half a pixel, straight to it where nothing is cut off.
void Image_DrawTransformed(void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode) {
    constexpr unsigned kEdgesToFill = 0x1000;
    constexpr int kScreenWidth = 800, kScreenHeight = 600;
    float shift = 0;
    if (App_Is3D(g_newRecordsApp)) shift = -0.5f;
    else if (mode == kAdded) g_addsInSoftware = true;
    MemoryPicture& cells = CellsOf(picture);
    if (cells.flags & kEdgesToFill) {
        Image_FillEdges(picture);
        cells.flags &= ~kEdgesToFill;
    }
    const int smoothed = static_cast<unsigned char>(reinterpret_cast<const char*>(g)[0x4B]);
    const auto draw = [&](const int* within) { CallVirtual(g->target, &PictureTable::BltMatrix, picture, shift, shift, matrix, within, colour, mode, part, smoothed); };
    if (clip[0] == 0 && clip[1] == 0 && clip[2] == kScreenWidth && clip[3] == kScreenHeight) {
        if (Image_IsOnScreen3D(g->target)) {
            cells.drawn = true;
            void* const screen = *reinterpret_cast<void**>(static_cast<char*>(g->target) + 0x6C);
            void* const card = *reinterpret_cast<void**>(static_cast<char*>(screen) + 0x30);
            D3DInterface_BltTransformed(card, picture, nullptr, colour, mode, part, matrix, smoothed, shift, shift, true);
        } else {
            const int whole[4] = {0, 0, kScreenWidth + 1, kScreenHeight + 1};
            draw(whole);
        }
    } else draw(clip);
    g_addsInSoftware = false;
}
REPLACE_VOID(0x520A40, 0, Image_DrawTransformed, eax, ecx, ebx, s0, s1, s2, s3)

void Image_DrawCellScaledCentre(Graphics* g, void* picture, float x, float y, int cell, float scaleX, float scaleY) {
    const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
    DrawAbout(picture, g, {width * cell, 0, width, height}, Placed(width * kHalf + x + g->x), Placed(height * kHalf + y + g->y), scaleX, scaleY);
}
REPLACE_VOID(0x520BC0, 0, Image_DrawCellScaledCentre, esi, s0, s1, s2, s3, s4, s5)

void Image_DrawCellScaled(Graphics* g, void* picture, float x, float y, int column, int row, float scaleX, float scaleY) {
    const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
    DrawAbout(picture, g, {width * column, height * row, width, height}, Placed(width * kHalf * scaleX + x + g->x), Placed(height * kHalf * scaleY + y + g->y), scaleX, scaleY);
}
REPLACE_VOID(0x520CA0, 0, Image_DrawCellScaled, esi, s0, s1, s2, s3, s4, s5, s6)

void Image_DrawScaled(void* picture, Graphics* g, float x, float y, float scaleX, float scaleY) {
    const int width = CellsOf(picture).width, height = CellsOf(picture).height;
    DrawAbout(picture, g, {0, 0, width, height}, Placed(width * kHalf * scaleX + x + g->x), Placed(height * kHalf * scaleY + y + g->y), scaleX, scaleY);
}
REPLACE_VOID(0x520D90, 0, Image_DrawScaled, edi, esi, s0, s1, s2, s3)

void Image_DrawScaledCentre(void* picture, Graphics* g, float x, float y, float scaleX, float scaleY) {
    const int width = CellsOf(picture).width, height = CellsOf(picture).height;
    DrawAbout(picture, g, {0, 0, width, height}, Placed(width * kHalf + x + g->x), Placed(height * kHalf + y + g->y), scaleX, scaleY);
}
REPLACE_VOID(0x520E60, 0, Image_DrawScaledCentre, edi, esi, s0, s1, s2, s3)

// One line of a text that may be the name of one, from a place on, before it or about it.
void Text_DrawCentred(const Text* text, void* font, int x, Graphics* g, int y, int how, int red, int green, int blue, int alpha) {
    constexpr int kBefore = 1, kAbout = 2;
    Text shown;
    Text_Lookup(&shown, text);
    if (how == kBefore) x -= CallVirtual(font, &FontTable::StringWidth, &shown);
    else if (how == kAbout) x -= CallVirtual(font, &FontTable::StringWidth, &shown) / 2;
    const Colour colour{red, green, blue, alpha};
    CallVirtual(font, &FontTable::DrawString, g, x, y, &shown, &colour, &g->look[kClipAt]);
    String_Free(&shown);
}
REPLACE_VOID(0x520040, 0, Text_DrawCentred, edx, ebx, ecx, s0, s1, s2, s3, s4, s5, s6)
}  // namespace pvzre
