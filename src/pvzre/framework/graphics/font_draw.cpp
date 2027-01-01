// A line of text in a font of pictures: all letters are collected first, then drawn by their order (re/framework_fonts.md).
#include <algorithm>
#include <cmath>

#include "framework/tables/font_tables.h"
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/graphics/font_shared.h"

namespace pvzre::graphics {
namespace {
using RectList = Chain<Rect>;
struct LetterDrawing {
    Image* picture; int x, y; Rect part; int mode; Colour colour; bool alphaCorrection; LetterDrawing* next;
};
static_assert(In32Bits(sizeof(LetterDrawing) == 0x38));
constexpr int kMostDrawings = 0x1000, kOrders = 0x100, kMiddleOrder = 0x80;
inline LetterDrawing (&g_drawings)[kMostDrawings] = GameVariable<LetterDrawing[kMostDrawings]>(0x7AACC8);
inline LetterDrawing* (&g_firstOfOrder)[kOrders] = GameVariable<LetterDrawing*[kOrders]>(0x730F08);
inline LetterDrawing* (&g_lastOfOrder)[kOrders] = GameVariable<LetterDrawing*[kOrders]>(0x730B00);

// Only one text at a time uses the lists above.
class OneAtATime {
    static constexpr std::uintptr_t kSection = 0x7AAC58, kEnter = 0x6D50E4, kLeave = 0x6D50D4;
public:
    OneAtATime() { CallLibrary<void>(WindowsFunction(kEnter), 0, kSection); }
    ~OneAtATime() { CallLibrary<void>(WindowsFunction(kLeave), 0, kSection); }
    OneAtATime(const OneAtATime&) = delete;
    OneAtATime& operator=(const OneAtATime&) = delete;
};

inline void Rects_Clear(Chain<Rect>* list) { return Same<void>(containers::AddressList_Clear, list); }
inline void Rects_Insert(Chain<Rect>* list, void* owner, ChainNode<Rect>* before, const Rect* rect) { pvzre::containers::RectList_Insert(reinterpret_cast<containers::RectList*>(list), containers::PlaceAt<containers::RectList::Place>(owner, before), reinterpret_cast<const containers::RectList::Value*>(rect)); }
inline const Rect* Places_ValueOf(Tree<char, Rect>* map, const char* letter) { return Same<const Rect*>(containers::GameLetterRectMap_FindOrAdd, map, letter); }

int Whole(double value) { return static_cast<int>(value); }
int Mixed(int value, int factor, int addition) { return std::min(value * factor / kOpaque + addition, kOpaque); }
Colour ColourOf(const FontLayer& layer, const Colour& colour) {
    return {Mixed(colour.red, layer.factor.red, layer.addition.red), Mixed(colour.green, layer.factor.green, layer.addition.green), Mixed(colour.blue, layer.factor.blue, layer.addition.blue),
            Mixed(colour.alpha, layer.factor.alpha, layer.addition.alpha)};
}
void Append(LetterDrawing* drawing, int order) {
    const int at = std::min(std::max(order + kMiddleOrder, 0), kOrders - 1);
    if (g_lastOfOrder[at]) g_lastOfOrder[at]->next = drawing;
    else g_firstOfOrder[at] = drawing;
    g_lastOfOrder[at] = drawing;
}

struct Spot { int x, y, width, spacing; };  // where a letter goes and what it takes
Spot SpotOf(const ImageFont& font, const FontLayer& layer, const CharData& data, int x, int y, char next) {
    double scale = font.scale;
    if (layer.pointSize) scale = static_cast<double>(font.pointSize) / layer.pointSize * scale;
    const int above = layer.ascent - layer.y - data.y;
    const auto* pair = next ? data.kerning.Find(next) : nullptr;
    Spot spot;
    spot.spacing = next ? layer.spacing : 0;
    if (scale == 1) {
        spot.x = x + layer.x + data.x;
        spot.y = y - above;
        spot.width = data.width;
        if (pair) spot.spacing += pair->value;
    } else {
        spot.x = Whole(std::floor((layer.x + data.x) * scale)) + x;
        spot.y = y - Whole(std::floor(above * scale));
        spot.width = Whole(data.width * scale);
        if (pair) spot.spacing += Whole(pair->value * scale);
    }
    return spot;
}

void DrawCollected(Graphics* g) {
    const Colour before = g->now.colour;
    for (const LetterDrawing* drawing : g_firstOfOrder)
        for (; drawing; drawing = drawing->next) {
            const DrawMode usual = g->now.mode;
            if (drawing->mode != kModeOfCanvas) g->now.mode = static_cast<DrawMode>(drawing->mode);
            const Colour colour = drawing->colour;
            Graphics_SetColor(g, &colour);
            if (drawing->picture) {
                const Rect part = drawing->part;
                Graphics_DrawImagePart(g, drawing->picture, drawing->x, drawing->y, &part);
            }
            g->now.mode = usual;
        }
    Graphics_SetColor(g, &before);
}
}  // namespace

// places and width are answers, if they are asked for.
void ImageFont_DrawStringEx(ImageFont* font, Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect* /*clip*/, RectList* places, int* width) {
    OneAtATime alone;
    for (int i = 0; i < kOrders; ++i) g_firstOfOrder[i] = g_lastOfOrder[i] = nullptr;
    if (places) Rects_Clear(places);
    if (!font->data->loaded) {
        if (width) *width = 0;
        return;
    }
    CallVirtual(font, &ImageFontTable::Prepare);
    const bool colorized = g->now.colorizeImages;
    g->now.colorizeImages = true;

    int at = x, count = 0;
    for (std::uint32_t i = 0; i < text->size; ++i) {
        const char letter = static_cast<char>(ImageFont_GetMappedChar(font, LettersOf(*text)[i]));
        const char next = i < text->size - 1 ? static_cast<char>(ImageFont_GetMappedChar(font, LettersOf(*text)[i + 1])) : '\0';
        int end = at;
        for (auto* node = font->active.First(); node != font->active.end; node = node->next) {
            ActiveFontLayer& active = node->value;
            const FontLayer& layer = *active.layer;
            const CharData& data = *FontLayer_GetCharData(active.layer, letter);
            const Spot spot = SpotOf(*font, layer, data, at, y, next);
            if (count >= kMostDrawings) break;
            LetterDrawing& drawing = g_drawings[count++];
            drawing.picture = active.picture;
            drawing.colour = ColourOf(layer, *colour);
            drawing.x = spot.x;
            drawing.y = spot.y;
            drawing.part = *Places_ValueOf(&active.places, &letter);
            drawing.mode = layer.mode;
            drawing.alphaCorrection = layer.alphaCorrection;
            drawing.next = nullptr;
            Append(&drawing, layer.order + data.order);
            if (places) {
                const Rect place = {spot.x, spot.y, drawing.part.width, drawing.part.height};
                Rects_Insert(places, places->owner, places->end, &place);
            }
            end = std::max(end, at + spot.width + spot.spacing);
        }
        at = end;
    }
    if (width) *width = at - x;
    DrawCollected(g);
    g->now.colorizeImages = colorized;
}
REPLACE_VOID(0x5A97B0, 32, ImageFont_DrawStringEx, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

void ImageFont_DrawString(ImageFont* font, Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect* clip) {
    CallVirtual(font, &ImageFontTable::DrawStringEx, g, x, y, text, colour, clip, nullptr, nullptr);
}
REPLACE_VOID(0x5AA240, 24, ImageFont_DrawString, ecx, s0, s1, s2, s3, s4, s5)
}  // namespace pvzre::graphics
