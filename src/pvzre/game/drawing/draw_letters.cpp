// The letters of a text one by one through a matrix, for texts in animations (re/drawing_details.md).
#include <cmath>

#include "framework/tables/font_tables.h"
#include "framework/graphics/letter_drawing.h"
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/font_shared.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"

namespace pvzre {
void Image_DrawTransformed(void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode);
void Matrix_Multiply(float* out, const float* left, const float* right);

using graphics::ActiveFontLayer, graphics::CharData, graphics::FontLayer, graphics::ImageFont;
inline const Rect* Places_ValueOf(graphics::Tree<char, Rect>* map, const char* letter) { return Same<const Rect*>(containers::GameLetterRectMap_FindOrAdd, map, letter); }

namespace {
constexpr int kOrders = 256;
inline LetterDrawing* (&g_firstOfOrder)[kOrders] = GameVariable<LetterDrawing*[kOrders]>(0x730300);
inline LetterDrawing* (&g_lastOfOrder)[kOrders] = GameVariable<LetterDrawing*[kOrders]>(0x730700);

int CutAt255(int value) { return value < kFull ? value : kFull; }
Colour ColourOfLayer(const FontLayer& layer, const Colour& colour) {
    const auto part = [&](int Colour::*which) { return CutAt255(static_cast<int>(static_cast<unsigned>(layer.factor.*which) * (colour.*which)) / kFull + layer.addition.*which); };
    return {part(&Colour::red), part(&Colour::green), part(&Colour::blue), part(&Colour::alpha)};
}
void Append(LetterDrawing* drawing, int order) {
    constexpr int kMiddle = 128;
    const int at = ToByte(order + kMiddle);
    if (g_lastOfOrder[at]) g_lastOfOrder[at]->next = drawing;
    else g_firstOfOrder[at] = drawing;
    g_lastOfOrder[at] = drawing;
}
}  // namespace

void Text_DrawWithTransform(const Text* text, Graphics* g, ImageFont* font, const float* matrix, const Colour* colour) {
    Words shown;
    Text_Lookup(&shown, text);
    for (int i = 0; i < kOrders; ++i) g_firstOfOrder[i] = g_lastOfOrder[i] = nullptr;
    if (!font->data->loaded) return;
    CallVirtual(font, &ImageFontTable::Prepare);

    int x = 0, count = 0;
    for (std::uint32_t i = 0; i < shown.size; ++i) {
        const char letter = static_cast<char>(ImageFont_GetMappedChar(font, LettersOf(shown)[i]));
        const char next = i < shown.size - 1 ? static_cast<char>(ImageFont_GetMappedChar(font, LettersOf(shown)[i + 1])) : 0;
        int end = x;
        for (ChainNode<ActiveFontLayer>* node = font->active.First(); node != font->active.end; node = node->next) {
            ActiveFontLayer& active = node->value;
            const FontLayer& layer = *active.layer;
            CharData& shape = *FontLayer_GetCharData(active.layer, letter);
            double scale = font->scale;
            if (layer.pointSize != 0) scale = static_cast<double>(font->pointSize) / layer.pointSize * scale;
            const bool scaled = scale != 1;
            int left, top, width, spacing = 0;
            if (!scaled) {
                left = x + shape.x + layer.x;
                top = layer.y - layer.ascent + shape.y;
                width = shape.width;
            } else {
                left = x + Whole(std::floor((layer.x + shape.x) * scale));
                top = -Whole(std::floor((layer.ascent - layer.y - shape.y) * scale));
                width = Whole(shape.width * scale);
            }
            if (next) {
                spacing = layer.spacing;
                graphics::TreePlace<graphics::TreeNode<char, int>> found;
                Same<void>(containers::GameKerningMap_Find, &shape.kerning, &found, &next);
                if (found.node != shape.kerning.head) spacing += scaled ? Whole(found.node->value * scale) : found.node->value;
            }
            const Colour own = ColourOfLayer(layer, *colour);
            const int order = shape.order + layer.order;
            if (count >= kMostDrawings) break;
            LetterDrawing& drawing = g_turnedDrawings[count++];
            drawing.picture = active.picture;
            drawing.colour = own;
            drawing.x = left;
            drawing.y = top;
            drawing.part = *Places_ValueOf(&active.places, &letter);
            drawing.mode = layer.mode;
            drawing.alphaCorrection = layer.alphaCorrection;
            drawing.next = nullptr;
            Append(&drawing, order);
            if (x + width + spacing > end) end = x + width + spacing;
        }
        x = end;
    }

    for (const LetterDrawing* drawing : g_firstOfOrder)
        for (; drawing; drawing = drawing->next) {
            const int mode = drawing->mode == -1 ? ModeOf(*g) : drawing->mode;
            if (!drawing->picture) continue;
            const Rect part = drawing->part;
            const float toX = static_cast<float>(part.width * 0.5 + static_cast<float>(drawing->x)), toY = static_cast<float>(part.height * 0.5 + static_cast<float>(drawing->y));
            float place[9] = {1, 0, toX, 0, 1, toY, 0, 0, 1};
            Matrix_Multiply(place, matrix, place);
            Image_DrawTransformed(drawing->picture, g, &part, place, &g->look[kClipAt], &drawing->colour, mode);
        }
}
REPLACE_VOID(0x5201C0, 0, Text_DrawWithTransform, edx, s0, s1, s2, s3)
}  // namespace pvzre
