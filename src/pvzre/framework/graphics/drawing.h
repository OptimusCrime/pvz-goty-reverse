#pragma once
// Drawing, for everybody outside of framework/graphics/: written there in a namespace of its own, with its own view of the records, and declared here once with the types of game/records.h.
// A picture is a void*: the game keeps pictures of several kinds, and all of them begin as graphics::Image does.
#include <cstdint>

#include "game/records.h"

namespace pvzre {
namespace graphics {
struct Graphics; struct Image; struct Font;
enum class DrawMode : int;
enum class Align : int;

Graphics* Graphics_Construct(Graphics* g, Image* target);
Graphics* Graphics_ConstructCopy(Graphics* g, const Graphics* from);
Graphics* Graphics_Create(const Graphics* g);
void Graphics_Destruct(Graphics* g);
void Graphics_PushState(Graphics* g);
void Graphics_PopState(Graphics* g);
void Graphics_Translate(Graphics* g, int x, int y);
void Graphics_SetScale(Graphics* g, float scaleX, float scaleY, float originX, float originY);
void Graphics_SetFont(Graphics* g, Font* font);
void Graphics_SetColor(Graphics* g, const Colour* colour);
const Colour* Graphics_GetColor(const Graphics* g);
void Graphics_SetColorizeImages(Graphics* g, bool colorize);
void Graphics_SetDrawMode(Graphics* g, DrawMode mode);
DrawMode Graphics_GetDrawMode(const Graphics* g);
void Graphics_SetFastStretch(Graphics* g, bool fast);
void Graphics_SetLinearBlend(Graphics* g, bool linear);
void Graphics_ClipRect(Graphics* g, int x, int y, int width, int height);
void Graphics_ClipRectOf(Graphics* g, const Rect* rect);
void Graphics_SetClipRect(Graphics* g, int x, int y, int width, int height);
void Graphics_SetClipRectOf(Graphics* g, const Rect* rect);
void Graphics_ClearClipRect(Graphics* g);
void Graphics_FillRect(Graphics* g, int x, int y, int width, int height);
void Graphics_FillRectOf(Graphics* g, const Rect* rect);
void Graphics_DrawRect(Graphics* g, int x, int y, int width, int height);
void Graphics_DrawRectOf(Graphics* g, const Rect* rect);
void Graphics_DrawLine(Graphics* g, int x1, int y1, int x2, int y2);
void Graphics_DrawImage(Graphics* g, Image* image, int x, int y);
void Graphics_DrawImageF(Graphics* g, Image* image, float x, float y);
void Graphics_DrawImagePart(Graphics* g, Image* image, int x, int y, const Rect* part);
void Graphics_DrawImagePartF(Graphics* g, Image* image, float x, float y, const Rect* part);
void Graphics_DrawImagePartStretched(Graphics* g, Image* image, const Rect* to, const Rect* part);
void Graphics_DrawImageStretched(Graphics* g, Image* image, int x, int y, int width, int height);
void Graphics_DrawImageMirror(Graphics* g, Image* image, int x, int y, const Rect* part, bool mirrored);
void Graphics_DrawImageMirrorStretched(Graphics* g, Image* image, const Rect* to, const Rect* part, bool mirrored);
void Graphics_DrawImageCel(Graphics* g, Image* image, int x, int y, int cell);
void Graphics_DrawImageCelAt(Graphics* g, Image* image, int x, int y, int column, int row);
void Graphics_DrawTrianglesTex(Graphics* g, Image* texture, const void* triangles, int count);
void Graphics_DrawString(Graphics* g, const Text* text, int x, int y);
int Graphics_WriteString(Graphics* g, const Text* text, int x, int y, int width, Align align, bool draws, int from, int length, int firstColour);
int Graphics_WriteWordWrapped(Graphics* g, const Rect* place, const Text* text, int lineHeight, Align align, int* widest, int end, int* lastWidth, Colour* lastColour);
int Graphics_DrawStringWordWrapped(Graphics* g, const Text* text, int x, int y, int width, int lineHeight, Align align, int* widest);
int Graphics_GetWordWrappedHeight(const Graphics* g, int width, const Text* text, int lineHeight, int* widest);
int Image_GetWidth(const Image* image);
int Image_GetHeight(const Image* image);
int Image_CellWidth(const Image* image);
int Image_CellHeight(const Image* image);
int Color_ToInt(const Colour* colour);

inline Graphics* Inner(pvzre::Graphics* g) { return reinterpret_cast<Graphics*>(g); }
inline const Graphics* Inner(const pvzre::Graphics* g) { return reinterpret_cast<const Graphics*>(g); }
inline Image* AsImage(void* picture) { return static_cast<Image*>(picture); }
inline const Image* AsImage(const void* picture) { return static_cast<const Image*>(picture); }
}  // namespace graphics

// A canvas: made for a picture or as a copy of another, with its own colour, place and edges.
inline Graphics* Graphics_Construct(Graphics* g, void* target) { graphics::Graphics_Construct(graphics::Inner(g), graphics::AsImage(target)); return g; }
inline Graphics* Graphics_ConstructCopy(Graphics* g, const Graphics* from) { graphics::Graphics_ConstructCopy(graphics::Inner(g), graphics::Inner(from)); return g; }
inline Graphics* Graphics_Create(const Graphics* g) { return reinterpret_cast<Graphics*>(graphics::Graphics_Create(graphics::Inner(g))); }
inline void Graphics_Destruct(Graphics* g) { graphics::Graphics_Destruct(graphics::Inner(g)); }
inline void Graphics_PushState(Graphics* g) { graphics::Graphics_PushState(graphics::Inner(g)); }
inline void Graphics_PopState(Graphics* g) { graphics::Graphics_PopState(graphics::Inner(g)); }
inline void Graphics_Translate(Graphics* g, int x, int y) { graphics::Graphics_Translate(graphics::Inner(g), x, y); }
inline void Graphics_SetScale(Graphics* g, float x, float y, float centreX, float centreY) { graphics::Graphics_SetScale(graphics::Inner(g), x, y, centreX, centreY); }
inline void Graphics_SetFont(Graphics* g, void* font) { graphics::Graphics_SetFont(graphics::Inner(g), static_cast<graphics::Font*>(font)); }
inline void Graphics_SetColor(Graphics* g, const Colour* colour) { graphics::Graphics_SetColor(graphics::Inner(g), colour); }
inline const Colour* Graphics_GetColor(const Graphics* g) { return graphics::Graphics_GetColor(graphics::Inner(g)); }
inline void Graphics_SetColorizeImages(Graphics* g, bool colorize) { graphics::Graphics_SetColorizeImages(graphics::Inner(g), colorize); }
inline void Graphics_SetDrawMode(Graphics* g, int mode) { graphics::Graphics_SetDrawMode(graphics::Inner(g), static_cast<graphics::DrawMode>(mode)); }
inline int Graphics_GetDrawMode(const Graphics* g) { return static_cast<int>(graphics::Graphics_GetDrawMode(graphics::Inner(g))); }
inline void Graphics_SetFastStretch(Graphics* g, bool fast) { graphics::Graphics_SetFastStretch(graphics::Inner(g), fast); }
inline void Graphics_SetLinearBlend(Graphics* g, bool linear) { graphics::Graphics_SetLinearBlend(graphics::Inner(g), linear); }

// Its edges. Clip makes them narrower, SetClip sets them anew.
inline void Graphics_ClipRect(Graphics* g, int x, int y, int width, int height) { graphics::Graphics_ClipRect(graphics::Inner(g), x, y, width, height); }
inline void Graphics_ClipRectOf(Graphics* g, const Rect* rect) { graphics::Graphics_ClipRectOf(graphics::Inner(g), rect); }
inline void Graphics_SetClipRect(Graphics* g, int x, int y, int width, int height) { graphics::Graphics_SetClipRect(graphics::Inner(g), x, y, width, height); }
inline void Graphics_SetClipRectOf(Graphics* g, const Rect* rect) { graphics::Graphics_SetClipRectOf(graphics::Inner(g), rect); }
inline void Graphics_ClearClipRect(Graphics* g) { graphics::Graphics_ClearClipRect(graphics::Inner(g)); }

// Shapes.
inline void Graphics_FillRect(Graphics* g, int x, int y, int width, int height) { graphics::Graphics_FillRect(graphics::Inner(g), x, y, width, height); }
inline void Graphics_FillRectOf(Graphics* g, const Rect* rect) { graphics::Graphics_FillRectOf(graphics::Inner(g), rect); }
inline void Graphics_DrawRect(Graphics* g, int x, int y, int width, int height) { graphics::Graphics_DrawRect(graphics::Inner(g), x, y, width, height); }
inline void Graphics_DrawRectOf(Graphics* g, const Rect* rect) { graphics::Graphics_DrawRectOf(graphics::Inner(g), rect); }
inline void Graphics_DrawLine(Graphics* g, int x1, int y1, int x2, int y2) { graphics::Graphics_DrawLine(graphics::Inner(g), x1, y1, x2, y2); }

// Pictures: whole, a part, a cell; `to` is where on the canvas.
inline void Graphics_DrawImage(Graphics* g, void* picture, int x, int y) { graphics::Graphics_DrawImage(graphics::Inner(g), graphics::AsImage(picture), x, y); }
inline void Graphics_DrawImageF(Graphics* g, void* picture, float x, float y) { graphics::Graphics_DrawImageF(graphics::Inner(g), graphics::AsImage(picture), x, y); }
inline void Graphics_DrawImagePart(Graphics* g, void* picture, int x, int y, const Rect* part) { graphics::Graphics_DrawImagePart(graphics::Inner(g), graphics::AsImage(picture), x, y, part); }
inline void Graphics_DrawImagePartF(Graphics* g, void* picture, float x, float y, const Rect* part) { graphics::Graphics_DrawImagePartF(graphics::Inner(g), graphics::AsImage(picture), x, y, part); }
inline void Graphics_DrawImagePartStretched(Graphics* g, void* picture, const Rect* to, const Rect* part) { graphics::Graphics_DrawImagePartStretched(graphics::Inner(g), graphics::AsImage(picture), to, part); }
inline void Graphics_DrawImageStretched(Graphics* g, void* picture, int x, int y, int width, int height) { graphics::Graphics_DrawImageStretched(graphics::Inner(g), graphics::AsImage(picture), x, y, width, height); }
inline void Graphics_DrawImageMirror(Graphics* g, void* picture, int x, int y, const Rect* part, bool mirrored) { graphics::Graphics_DrawImageMirror(graphics::Inner(g), graphics::AsImage(picture), x, y, part, mirrored); }
inline void Graphics_DrawImageMirrorStretched(Graphics* g, void* picture, const Rect* to, const Rect* part, bool mirrored) { graphics::Graphics_DrawImageMirrorStretched(graphics::Inner(g), graphics::AsImage(picture), to, part, mirrored); }
inline void Graphics_DrawImageCel(Graphics* g, void* picture, int x, int y, int cell) { graphics::Graphics_DrawImageCel(graphics::Inner(g), graphics::AsImage(picture), x, y, cell); }
inline void Graphics_DrawImageCelAt(Graphics* g, void* picture, int x, int y, int column, int row) { graphics::Graphics_DrawImageCelAt(graphics::Inner(g), graphics::AsImage(picture), x, y, column, row); }
inline void Graphics_DrawTrianglesTex(Graphics* g, void* picture, const void* triangles, int count) { graphics::Graphics_DrawTrianglesTex(graphics::Inner(g), graphics::AsImage(picture), triangles, count); }

// Texts. align: -1 left, 0 middle, 1 right.
inline void Graphics_DrawString(Graphics* g, const Text* text, int x, int y) { graphics::Graphics_DrawString(graphics::Inner(g), text, x, y); }
inline int Graphics_WriteString(Graphics* g, const Text* text, int x, int y, int width, int align, bool draws, int from, int length, int firstColour) {
    return graphics::Graphics_WriteString(graphics::Inner(g), text, x, y, width, static_cast<graphics::Align>(align), draws, from, length, firstColour);
}
inline int Graphics_WriteWordWrapped(Graphics* g, const Rect* place, const Text* text, int lineHeight, int align, int* widest, int end, int* lastWidth, Colour* lastColour) {
    return graphics::Graphics_WriteWordWrapped(graphics::Inner(g), place, text, lineHeight, static_cast<graphics::Align>(align), widest, end, lastWidth, lastColour);
}
inline int Graphics_DrawStringWordWrapped(Graphics* g, const Text* text, int x, int y, int width, int lineHeight, int align, int* widest) {
    return graphics::Graphics_DrawStringWordWrapped(graphics::Inner(g), text, x, y, width, lineHeight, static_cast<graphics::Align>(align), widest);
}
inline int Graphics_GetWordWrappedHeight(const Graphics* g, int width, const Text* text, int lineHeight, int* widest) { return graphics::Graphics_GetWordWrappedHeight(graphics::Inner(g), width, text, lineHeight, widest); }

// The size of a picture and of one of its cells; a colour as one number.
inline int Image_GetWidth(const void* picture) { return graphics::Image_GetWidth(graphics::AsImage(picture)); }
inline int Image_GetHeight(const void* picture) { return graphics::Image_GetHeight(graphics::AsImage(picture)); }
inline int Image_CellWidth(const void* picture) { return graphics::Image_CellWidth(graphics::AsImage(picture)); }
inline int Image_CellHeight(const void* picture) { return graphics::Image_CellHeight(graphics::AsImage(picture)); }
inline std::uint32_t Color_ToInt(const Colour* colour) { return static_cast<std::uint32_t>(graphics::Color_ToInt(colour)); }
}  // namespace pvzre
