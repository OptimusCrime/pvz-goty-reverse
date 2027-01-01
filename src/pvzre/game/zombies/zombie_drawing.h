#pragma once
// What the drawing of zombies calls that is still the original's (re/drawing.md, re/framework_drawing.md).
#include "framework/graphics/drawing.h"
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
void Zombie_DrawFlag540860(Zombie* zombie, Graphics* g, const BodyPlace* place);
namespace zombies {
}  // namespace zombies
void Image_DrawScaledCentre(void* picture, Graphics* g, float x, float y, float scaleX, float scaleY);
void Image_DrawCellScaledCentre(Graphics* g, void* picture, float x, float y, int cell, float scaleX, float scaleY);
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
