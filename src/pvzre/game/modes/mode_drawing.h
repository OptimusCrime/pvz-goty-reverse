#pragma once
// What the drawing of the modes, the garden and the animations calls that is still the original's (re/drawing.md, re/framework_drawing.md).
#include "game/effects/effects.h"
#include "framework/graphics/drawing.h"
#include "game/modes/mode_shared.h"

namespace pvzre {  // written elsewhere
struct Graphics; namespace effects { struct TrailRecord; void Trail_Draw(TrailRecord* trail, Graphics* g); }
}  // namespace pvzre

namespace pvzre {
struct Image { char head[0x24]; int width, height; };
void Graphics_SetColorizeImages(Graphics* g, bool colorize);
void Graphics_SetColor(Graphics* g, const Colour* colour);
void Graphics_Destruct(Graphics* g);
void Graphics_FillRect(Graphics* g, int x, int y, int width, int height);
void Image_DrawScaled(void* picture, Graphics* g, float x, float y, float scaleX, float scaleY);
void Image_DrawStretched(Graphics* g, int x, int y, float scaleX, float scaleY);
void Image_DrawTransformed(void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode);
void Matrix_FromScaleAngle(float* matrix, float x, float y, float angle, float scaleX, float scaleY);
void Reanim_Draw(Animation* animation, Graphics* g, int group);
void Reanim_DrawAll(Animation* animation, Graphics* g);
void Attachment_DrawAll(Attachment* attachment, Graphics* g, bool partHidden);
inline void Trail_Draw(Trail* trail, Graphics* g) { return Same<void>(static_cast<void (*)(effects::TrailRecord*, Graphics*)>(pvzre::effects::Trail_Draw), trail, g); }
Colour* Colour_Flash(Colour* result, int period, int now);
void PlantImage_Draw(Graphics* g, PlantKind type, float x, float y, PlantKind copied, int look);
float Plant_DrawOffset(Plant* maybePlant, PlantKind type, Board* maybeBoard, int column, int row);
float Plant_PotHeight(PlantKind type, float size);
void ZenGarden_DrawPottedPlant(Garden* garden, Graphics* g, float x, float y, PottedPlant* potted, float scale, bool withPot);
void TreeOfWisdom_Draw(Challenge* tree, Graphics* g);

struct Program; bool SexyAppBase_Is3D(Program* program);
inline bool App_Is3D(App* app) { return Same<bool>(SexyAppBase_Is3D, app); }
bool Board_IsEnding(Board* board);
void Board_DrawModeButton(Board* board, Graphics* g);
void Board_DrawFrontLayer(Board* board, Graphics* g);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);

// A copy of the original's kind, taken back at the end.
struct GraphicsCopy : Graphics {
    explicit GraphicsCopy(const Graphics* from) { Graphics_ConstructCopy(this, from); }
    GraphicsCopy(const GraphicsCopy&) = delete;
    ~GraphicsCopy() { Graphics_Destruct(this); }
};
inline float& ScaleX(Graphics& g) { return reinterpret_cast<float&>(g.clip[0]); }
inline float& ScaleY(Graphics& g) { return reinterpret_cast<float&>(g.clip[1]); }
constexpr int kFull = 255;
inline int ToByte(int value) { return value <= 0 ? 0 : value >= kFull ? kFull : value; }
}  // namespace pvzre
