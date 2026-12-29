#pragma once
// What the drawing of zombies calls that is still the original's (re/drawing.md, re/framework_drawing.md).
#include "game/zombie_originals.h"
#include "game/zombie_pictures.h"

namespace pvzre {
namespace zombies {
ORIGINAL(0x59EB00, void, Graphics_SetColorizeImages, (Graphics* g, bool colorize), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EA70, void, Graphics_SetColor, (Graphics* g, const Colour* colour), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EAC0, void, Graphics_SetDrawMode, (Graphics* g, int mode), STACK(1) REG(ecx, 0))
ORIGINAL(0x59FB10, void, Graphics_SetClipRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59FBB0, void, Graphics_SetClipRectOf, (Graphics* g, const Rect* rect), STACK(1) REG(ecx, 0))
ORIGINAL(0x59FAC0, void, Graphics_ClearClipRect, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59E6C0, void, Graphics_ConstructCopy, (Graphics* g, const Graphics* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E8C0, void, Graphics_Destruct, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59F900, void, Graphics_DrawImageF, (Graphics* g, void* picture, float x, float y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x520E60, void, Image_DrawScaledCentre, (void* picture, Graphics* g, float x, float y, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x520BC0, void, Image_DrawCellScaledCentre, (Graphics* g, void* picture, float x, float y, int cell, float scaleX, float scaleY), STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x5A1300, int, Image_CellHeight, (void* picture), REG(ecx, 0))
ORIGINAL(0x540860, void, Zombie_DrawFlag540860, (Zombie* zombie, Graphics* g, const BodyPlace* place), STACK(2) STACK(1) REG(eax, 0))
}  // namespace zombies
// Written elsewhere.
void Reanim_Draw(Animation* animation, Graphics* g, int group);
void Plant_Draw(Plant* plant, Graphics* g);
void Attachment_DrawById(std::uint32_t id, Graphics* g, bool partHidden);

// A copy of the original's kind, taken back at the end.
struct GraphicsCopy : Graphics {
    explicit GraphicsCopy(const Graphics* from) { Graphics_ConstructCopy(this, from); }
    GraphicsCopy(const GraphicsCopy&) = delete;
    ~GraphicsCopy() { Graphics_Destruct(this); }
};
constexpr int kFull = 255;
constexpr Colour kNothingAdded{0, 0, 0, kFull};
constexpr double kNoCut = -100;  // a height to cut at is above this
inline Colour Glow(int strength) { return {strength * 10, strength * 10, strength * 10, kFull}; }
inline void DrawTinted(Graphics* g, const Colour& colour) {
    Graphics_SetColorizeImages(g, true);
    Graphics_SetColor(g, &colour);
}
Zombie* Board_FindBoss(Board* board);
// zombie_draw.cpp, zombie_draw_kinds.cpp
void Zombie_DrawAnimation(Zombie* zombie, Graphics* g, const BodyPlace* place, int group);
void Zombie_DrawBobsled(Zombie* zombie, Graphics* g, const BodyPlace* place, bool before);
void Zombie_DrawBungee(Zombie* zombie, Graphics* g);
void Zombie_DrawBungeeCord(Zombie* zombie, int below, Graphics* g);
void Zombie_DrawDancerLight(Graphics* g, Zombie* zombie);
void Zombie_DrawIceBlock(Zombie* zombie, Graphics* g, const BodyPlace* place, bool front);
// boss_draw.cpp
void Boss_DrawFrozen(Zombie* boss, Graphics* g);
void Boss_DrawVan(Zombie* boss, Graphics* g, const BodyPlace* place);
}  // namespace pvzre
