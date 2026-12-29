#pragma once
// What the drawing of plants and shots calls that is still the original's (re/drawing.md), and where the original keeps their pictures.
#include "game/plant_parts.h"

namespace pvzre {
ORIGINAL(0x59EB00, void, Graphics_SetColorizeImages, (Graphics* g, bool colorize), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EA70, void, Graphics_SetColor, (Graphics* g, const Colour* colour), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EAC0, void, Graphics_SetDrawMode, (Graphics* g, int mode), STACK(1) REG(ecx, 0))
ORIGINAL(0x5A03E0, void, Graphics_DrawImageCelAt, (Graphics* g, void* picture, int x, int y, int column, int row), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x520BC0, void, Image_DrawCellScaledCentre, (Graphics* g, void* picture, float x, float y, int cell, float scaleX, float scaleY), STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x520CA0, void, Image_DrawCellScaled, (Graphics* g, void* picture, float x, float y, int column, int row, float scaleX, float scaleY), STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
void Reanim_Draw(Animation* animation, Graphics* g, int group);
ORIGINAL(0x59FCC0, void, Graphics_SetScale, (Graphics* g, float x, float y, float centreX, float centreY), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59E6C0, void, Graphics_ConstructCopy, (Graphics* g, const Graphics* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E8C0, void, Graphics_Destruct, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59F6C0, void, Graphics_DrawImageMirrorStretched, (Graphics* g, void* picture, const Rect* to, const Rect* part, bool mirrored), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x520960, void, Image_DrawCellPlain, (void* picture, Graphics* g, float x, float y, int cell), STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x520D90, void, Image_DrawScaled, (void* picture, Graphics* g, float x, float y, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x520A40, void, Image_DrawTransformed, (void* picture, Graphics* g, const Rect* part, const float* matrix, const int* clip, const Colour* colour, int mode), STACK(6) STACK(5) STACK(4) STACK(3) REG(eax, 0) REG(ecx, 1) REG(ebx, 2))
ORIGINAL(0x5209C0, void, Matrix_FromScaleAngle, (float* matrix, float x, float y, float angle, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
void Attachment_DrawAll(Attachment* attachment, Graphics* g, bool partHidden);
ORIGINAL(0x477F00, void, AlmanacCard_FindCached, (void* pictures, int look, Graphics* g, float x, float y, PlantKind type), STACK(5) STACK(4) STACK(3) STACK(2) REG(eax, 0) REG(edx, 1))
ORIGINAL(0x4780C0, void, AlmanacCard_DrawZombieCached, (void* pictures, Graphics* g, int kind, float x, float y), STACK(4) STACK(3) REG(ebx, 0) REG(ecx, 1) REG(eax, 2))
int IZombie_PacketToZombie(int packet);
Plant* Board_IsPumpkinAt(Board* board, int column, int row);
bool Reanim_ShowsTrack(Animation* animation, const char* track);
ORIGINAL(0x5E0E00, bool, App_Is3D, (App* app), REG(ecx, 0))

struct GraphicsCopy : Graphics {
    explicit GraphicsCopy(const Graphics* from) { Graphics_ConstructCopy(this, from); }
    GraphicsCopy(const GraphicsCopy&) = delete;
    ~GraphicsCopy() { Graphics_Destruct(this); }
};
inline float& ScaleX(Graphics& g) { return reinterpret_cast<float&>(g.clip[0]); }
inline float& ScaleY(Graphics& g) { return reinterpret_cast<float&>(g.clip[1]); }
struct Image { char head[0x2C]; int rows, columns; };

float Curve_BetweenTimes(int start, int end, int now, float from, float to, CurveKind curve);
void Plant_ApplyColourAll(Challenge* owner, Plant* plant, unsigned colour);

enum class PlantPicture : std::uint32_t {
    None = 0, NutBody = 0x72EC28, Shadow = 0x72F574, ShadowAtNight = 0x72EDB0, ShotShadows = 0x72F824,
    Bucket = 0x72EE2C, Bucket2 = 0x72F860, Bucket3 = 0x72ED78, Helmet = 0x72F2C4, Helmet2 = 0x72EDDC, Helmet3 = 0x72F784, Door = 0x72EE0C, Door2 = 0x72F404, Door3 = 0x72F248,
    PogoStick = 0x72F35C, MusicBox = 0x72F194, Ladder = 0x72F270, Ladder2 = 0x72F1BC, Ladder3 = 0x72F408, LadderPlaced = 0x72F174, Pickaxe = 0x72EE78,
    Silver = 0x72ED28, Gold = 0x72F5C8, Diamond = 0x72F23C,
    Pea = 0x72F260, SnowPea = 0x72EE9C, Spike = 0x72F288, Star = 0x72F000, Puff = 0x72F48C, Cob = 0x72F210, BossBall = 0x72ED20, Cabbage = 0x72F5D8, Kernel = 0x72F2D4,
    Butter = 0x72EC84, Melon = 0x72F580, WinterMelon = 0x72ED3C
};
inline void* PictureOf(PlantPicture picture) { return *reinterpret_cast<void**>(static_cast<std::uintptr_t>(picture)); }
}  // namespace pvzre
