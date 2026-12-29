#pragma once
// What the drawing of the modes, the garden and the animations calls that is still the original's (re/drawing.md, re/framework_drawing.md).
#include "game/mode_shared.h"

namespace pvzre {
struct Image { char head[0x24]; int width, height; };
ORIGINAL(0x59EB00, void, Graphics_SetColorizeImages, (Graphics* g, bool colorize), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EA70, void, Graphics_SetColor, (Graphics* g, const Colour* colour), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E6C0, void, Graphics_ConstructCopy, (Graphics* g, const Graphics* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E8C0, void, Graphics_Destruct, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59EB80, void, Graphics_FillRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F180, void, Graphics_DrawImage, (Graphics* g, void* picture, int x, int y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5A03E0, void, Graphics_DrawImageCelAt, (Graphics* g, void* picture, int x, int y, int column, int row), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x520D90, void, Image_DrawScaled, (void* picture, Graphics* g, float x, float y, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x5200F0, void, Image_DrawStretched, (Graphics* g, int x, int y, float scaleX, float scaleY), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x520A40, void, Image_DrawTransformed, (void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode), STACK(6) STACK(5) STACK(4) STACK(3) REG(eax, 0) REG(ecx, 1) REG(ebx, 2))
ORIGINAL(0x5209C0, void, Matrix_FromScaleAngle, (float* matrix, float x, float y, float angle, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
void Reanim_Draw(Animation* animation, Graphics* g, int group);
void Reanim_DrawAll(Animation* animation, Graphics* g);
void Attachment_DrawAll(Attachment* attachment, Graphics* g, bool partHidden);
ORIGINAL(0x526AE0, void, ParticleSystem_Draw, (Particles* system, Graphics* g), REG(edi, 0) REG(ebx, 1))
ORIGINAL(0x52A600, void, Trail_Draw, (Trail* trail, Graphics* g), STACK(1) REG(edi, 0))
ORIGINAL(0x5213C0, Colour*, Colour_Flash, (Colour* result, int period, int now), STACK(2) REG(edi, 0) REG(esi, 1))
void PlantImage_Draw(Graphics* g, PlantKind type, float x, float y, PlantKind copied, int look);
float Plant_DrawOffset(Plant* maybePlant, PlantKind type, Board* maybeBoard, int column, int row);
float Plant_PotHeight(PlantKind type, float size);
void ZenGarden_DrawPottedPlant(Garden* garden, Graphics* g, float x, float y, PottedPlant* potted, float scale, bool withPot);
ORIGINAL(0x4307A0, void, TreeOfWisdom_Draw, (Challenge* challenge, Graphics* g), STACK(0) REG(ecx, 1))

ORIGINAL(0x5E0E00, bool, App_Is3D, (App* app), REG(ecx, 0))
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
