#pragma once
// What the drawing of the screens (draw_screen_*.cpp) shares: almanac, shop, choice of games, awards, menus (re/screens_detail.md, re/almanac.md).
#include "game/app/app_originals.h"

namespace pvzre {
ORIGINAL(0x59EB00, void, Graphics_SetColorizeImages, (Graphics* g, bool colorize), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EA70, void, Graphics_SetColor, (Graphics* g, const Colour* colour), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EAC0, void, Graphics_SetDrawMode, (Graphics* g, int mode), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EA50, void, Graphics_SetFont, (Graphics* g, void* font), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EB60, void, Graphics_SetLinearBlend, (Graphics* g, bool blend), STACK(1) REG(ecx, 0))
ORIGINAL(0x59FB10, void, Graphics_SetClipRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59FBE0, void, Graphics_ClipRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59FC60, void, Graphics_ClipRectOf, (Graphics* g, const Rect* rect), STACK(1) REG(ecx, 0))
ORIGINAL(0x59FAC0, void, Graphics_ClearClipRect, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59E760, void, Graphics_Construct, (Graphics* g, void* picture), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E6C0, void, Graphics_ConstructCopy, (Graphics* g, const Graphics* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E8C0, void, Graphics_Destruct, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59EB80, void, Graphics_FillRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59EC10, void, Graphics_FillRectOf, (Graphics* g, const Rect* rect), STACK(1) REG(ecx, 0))
ORIGINAL(0x59F180, void, Graphics_DrawImage, (Graphics* g, void* picture, int x, int y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F900, void, Graphics_DrawImageF, (Graphics* g, void* picture, float x, float y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F2C0, void, Graphics_DrawImagePart, (Graphics* g, void* picture, int x, int y, const Rect* part), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5A03E0, void, Graphics_DrawImageCelAt, (Graphics* g, void* picture, int x, int y, int column, int row), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F130, void, Graphics_DrawString, (Graphics* g, const Text* text, int x, int y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
void Button_Draw(Button* record, Graphics* g);
ORIGINAL(0x5213C0, Colour*, Colour_Flash, (Colour* result, int period, int now), STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x405F00, void, String_FromC, (Text* text, const char* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x401AE0, void, String_Free, (Text* text), REG(ecx, 0))
ORIGINAL(0x5E0E00, bool, App_Is3D, (App* app), REG(ecx, 0))
ORIGINAL(0x59F850, void, Graphics_DrawImagePartStretched, (Graphics* g, void* picture, const Rect* to, const Rect* part), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59FCC0, void, Graphics_SetScale, (Graphics* g, float x, float y, float centreX, float centreY), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59FC90, void, Graphics_Translate, (Graphics* g, int x, int y), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5A08F0, int, Graphics_WriteWordWrapped, (Graphics* g, const Rect* frame, const Text* text, int lineHeight, int align, int* widest, int rest, int* letters, int* lastWidth), STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
constexpr int kFull = 255;
inline int ToByte(int value) { return value <= 0 ? 0 : value >= kFull ? kFull : value; }
}  // namespace pvzre
#include "game/drawing/draw_shared.h"

namespace pvzre {
Animation* Reanim_SetDefaults(Animation* animation);
void Reanim_LoadAndInitialise(Animation* animation, int kind, float x, float y);
void Reanim_FreeWithSlot(Animation* animation);
bool Reanim_HasTrack(Animation* animation, const char* track);
void Reanim_DrawAll(Animation* animation, Graphics* g);
void Plant_Draw(Plant* plant, Graphics* g);
void Zombie_Draw(Zombie* zombie, Graphics* g);
void Image_DrawScaled(void* picture, Graphics* g, float x, float y, float scaleX, float scaleY);
void SeedPacket_Draw(Graphics* g, float x, float y, PlantKind type, PlantKind copied, float notReady, int brightness, bool showsCost, bool dimmed);
void ToolTip_Draw(ToolTip* tip, Graphics* g);
void Text_DrawCentred(const Text* text, void* font, int x, Graphics* g, int y, int how, int red, int green, int blue, int alpha);
int Text_DrawWrapped(const Text* text, const Rect* frame, const Colour* colour, Graphics* g, void* font, int how, bool all);
int Text_DrawLines(Graphics* g, const Text* text, const Rect* frame, void* font, int how, bool draws, bool all, int red, int green, int blue, int alpha);

inline const Colour& g_black = *reinterpret_cast<const Colour*>(0x7AACB8);
inline const char* const g_partStands = reinterpret_cast<const char*>(0x6EDFD8);  // the first part of most animations
inline void* PictureAt(std::uintptr_t variable) { return *reinterpret_cast<void**>(variable); }
enum TextPlace { kTextAt = 0, kTextBefore = 1, kTextAbout = 2 };
constexpr int kWindowWidth = 800, kWindowHeight = 600;

// An animation of the function's own, given back at the end.
struct OwnAnimation : Animation {
    OwnAnimation() { Reanim_SetDefaults(this); }
    OwnAnimation(int kind, float x, float y) : OwnAnimation() { Reanim_LoadAndInitialise(this, kind, x, y); }
    OwnAnimation(const OwnAnimation&) = delete;
    ~OwnAnimation() { Reanim_FreeWithSlot(this); }
};
struct GraphicsCopy : Graphics {
    explicit GraphicsCopy(const Graphics* from) { Graphics_ConstructCopy(this, from); }
    GraphicsCopy(const GraphicsCopy&) = delete;
    ~GraphicsCopy() { Graphics_Destruct(this); }
};
inline float& ScaleX(Graphics& g) { return reinterpret_cast<float&>(g.clip[0]); }
inline float& ScaleY(Graphics& g) { return reinterpret_cast<float&>(g.clip[1]); }
// The page moved to a place.
inline void MoveBy(Graphics* g, int x, int y) {
    g->x = static_cast<float>(static_cast<double>(x) + g->x);
    g->y = static_cast<float>(static_cast<double>(y) + g->y);
}
inline void DrawAbout(Graphics* g, const Text* text, void* font, int x, int y, const Colour& colour) {
    Text_DrawCentred(text, font, x, g, y, kTextAbout, colour.red, colour.green, colour.blue, colour.alpha);
}
inline void DrawAbout(Graphics* g, const char* letters, void* font, int x, int y, const Colour& colour) {
    const OwnText text(letters);
    DrawAbout(g, &text, font, x, y, colour);
}
inline void DrawPlantAt(Graphics* g, Plant* plant) {
    GraphicsCopy page(g);
    MoveBy(&page, plant->place.x, plant->place.y);
    Plant_Draw(plant, &page);
}
inline void DrawZombieAt(Graphics* g, Zombie* zombie) {
    GraphicsCopy page(g);
    MoveBy(&page, zombie->place.x, zombie->place.y);
    Zombie_Draw(zombie, &page);
}
// The pictures drawn once and kept (draw_screen_cards.cpp).
struct CopiedCard { int type; int copied; void* picture; CopiedCard* next; CopiedCard* before; };  // of a plant copied by the imitater
struct CopiedCards { CopiedCard* first; CopiedCard* last; int count; BlockPool* store; };
constexpr int kPlantCards = 53, kMowerCards = 4, kZombieCards = 36;
struct CardPictures { void* plants[kPlantCards]; CopiedCards copied; void* mowers[kMowerCards]; void* zombies[kZombieCards]; App* app; };
static_assert(sizeof(CardPictures) == 0x188);

void* AlmanacCard_DrawZombie(int type);
void* AlmanacCard_DrawPlant(int type, int copied);
}  // namespace pvzre
