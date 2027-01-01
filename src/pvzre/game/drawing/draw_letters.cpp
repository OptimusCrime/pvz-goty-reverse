// The letters of a text one by one through a matrix, for texts in animations (re/drawing_details.md).
#include <cmath>

#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"

namespace pvzre {
void Image_DrawTransformed(void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode);
void Matrix_Multiply(float* out, const float* left, const float* right);

// Fonts of the framework: several layers of pictures over each other, each with places and distances of its letters (re/framework_fonts.md).
struct LetterNode { LetterNode* sides[3]; char letter; int distance; };
struct LetterMap { void* proxy; int unused[5]; LetterNode* end; };
struct FoundLetter { void* proxy; LetterNode* node; };
struct LetterShape { union { char all[0x40];
    AT(0x10, int, x);
    AT(0x14, int, y);
    AT(0x18, LetterMap, distances);  // to the letter that follows
    AT(0x38, int, width);
    AT(0x3C, int, order);
}; };
struct FontLayer { union { char all[0x110];
    AT_LIST(0x90, int, times, [4]);   // of the colour
    AT_LIST(0xA0, int, plus, [4]);
    AT(0xD8, int, mode);              // -1: the page's
    AT(0xDC, int, x);
    AT(0xE0, int, y);
    AT(0xE4, int, spacing);
    AT(0xF0, int, pointSize);
    AT(0xF4, int, ascent);
    AT(0x108, int, order);
    AT(0x10C, bool, flag);
}; };
struct LayerNode { LayerNode* next; LayerNode* before; int unused; FontLayer* layer; void* picture; int number; char parts[0x20]; };
struct ImageFont { union { char all[0x60];
    AT(0x14, bool*, data);
    AT(0x18, int, pointSize);
    AT(0x4C, LayerNode*, layers);     // the head of a ring
    AT(0x58, double, scale);
}; };
struct LetterDrawing { void* picture; int x, y; Rect part; int mode; Colour colour; bool flag; LetterDrawing* next; };
static_assert(In32Bits(sizeof(LetterDrawing) == 0x38));

inline unsigned char ImageFont_GetMappedChar(ImageFont* font, unsigned char letter) { return Same<unsigned char>(static_cast<std::uint8_t (*)(const graphics::ImageFont*, char)>(pvzre::graphics::ImageFont_GetMappedChar), font, letter); }
inline LetterShape* FontLayer_GetCharData(FontLayer* layer, unsigned char letter) { return Same<LetterShape*>(static_cast<graphics::CharData* (*)(graphics::FontLayer*, char)>(pvzre::graphics::FontLayer_GetCharData), layer, letter); }
inline void LetterMap_Find521c90(LetterMap* map, FoundLetter* found, const char* letter) { return Same<void>(containers::GameKerningMap_Find, map, found, letter); }
inline const Rect* Map_ValueOf521d20(void* map, const char* letter) { return Same<const Rect*>(containers::GameLetterRectMap_FindOrAdd, map, letter); }

namespace {
constexpr int kMostDrawings = 4096, kOrders = 256;
inline LetterDrawing (&g_letterDrawings)[kMostDrawings] = GameVariable<LetterDrawing[kMostDrawings]>(0x732828);
inline LetterDrawing* (&g_firstOfOrder)[kOrders] = GameVariable<LetterDrawing*[kOrders]>(0x730300);
inline LetterDrawing* (&g_lastOfOrder)[kOrders] = GameVariable<LetterDrawing*[kOrders]>(0x730700);

int CutAt255(int value) { return value < kFull ? value : kFull; }
Colour ColourOfLayer(const FontLayer& layer, const Colour& colour) {
    const auto part = [&](int value, int i) { return CutAt255(static_cast<int>(static_cast<unsigned>(layer.times[i]) * value) / kFull + layer.plus[i]); };
    return {part(colour.red, 0), part(colour.green, 1), part(colour.blue, 2), part(colour.alpha, 3)};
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
    constexpr int kInitialised = 0x88, kPrepare = 0x58;
    Words shown;
    Text_Lookup(&shown, text);
    for (int i = 0; i < kOrders; ++i) g_firstOfOrder[i] = g_lastOfOrder[i] = nullptr;
    if (!font->data[kInitialised]) return;
    CallVirtual<void>(font, kPrepare);

    int x = 0, count = 0;
    for (std::uint32_t i = 0; i < shown.size; ++i) {
        const char letter = static_cast<char>(ImageFont_GetMappedChar(font, LettersOf(shown)[i]));
        const char next = i < shown.size - 1 ? static_cast<char>(ImageFont_GetMappedChar(font, LettersOf(shown)[i + 1])) : 0;
        int end = x;
        for (LayerNode* node = font->layers->next; node != font->layers; node = node->next) {
            const FontLayer& layer = *node->layer;
            LetterShape& shape = *FontLayer_GetCharData(node->layer, letter);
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
                FoundLetter found;
                LetterMap_Find521c90(&shape.distances, &found, &next);
                if (found.node != shape.distances.end) spacing += scaled ? Whole(found.node->distance * scale) : found.node->distance;
            }
            const Colour own = ColourOfLayer(layer, *colour);
            const int order = shape.order + layer.order;
            if (count >= kMostDrawings) break;
            LetterDrawing& drawing = g_letterDrawings[count++];
            drawing.picture = node->picture;
            drawing.colour = own;
            drawing.x = left;
            drawing.y = top;
            drawing.part = *Map_ValueOf521d20(node->parts, &letter);
            drawing.mode = layer.mode;
            drawing.flag = layer.flag;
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
