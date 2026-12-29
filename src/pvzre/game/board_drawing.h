#pragma once
// What the drawing of the board calls that is still the original's (re/drawing.md, re/framework_drawing.md).
#include "game/board_originals.h"

namespace pvzre {
ORIGINAL(0x59EB00, void, Graphics_SetColorizeImages, (Graphics* g, bool colorize), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EA70, void, Graphics_SetColor, (Graphics* g, const Colour* colour), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EAC0, void, Graphics_SetDrawMode, (Graphics* g, int mode), STACK(1) REG(ecx, 0))
ORIGINAL(0x59FB10, void, Graphics_SetClipRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59E6C0, void, Graphics_ConstructCopy, (Graphics* g, const Graphics* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E8C0, void, Graphics_Destruct, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59EB80, void, Graphics_FillRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F180, void, Graphics_DrawImage, (Graphics* g, void* picture, int x, int y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F900, void, Graphics_DrawImageF, (Graphics* g, void* picture, float x, float y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F2C0, void, Graphics_DrawImagePart, (Graphics* g, void* picture, int x, int y, const Rect* part), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F850, void, Graphics_DrawImagePartStretched, (Graphics* g, void* picture, const Rect* to, const Rect* part), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x520BC0, void, Image_DrawCellScaledCentre, (Graphics* g, void* picture, float x, float y, int cell, float scaleX, float scaleY), STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x520D90, void, Image_DrawScaled, (void* picture, Graphics* g, float x, float y, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x520960, void, Image_DrawCellPlain, (void* picture, Graphics* g, float x, float y, int cell), STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
void Reanim_DrawAll(Animation* animation, Graphics* g);
ORIGINAL(0x526AE0, void, ParticleSystem_Draw, (Particles* system, Graphics* g), REG(edi, 0) REG(ebx, 1))
ORIGINAL(0x478050, void, AlmanacCard_DrawMowerCached, (void* pictures, Graphics* g, int kind, float x, float y), STACK(4) STACK(3) REG(ebx, 0) REG(ecx, 1) REG(eax, 2))
ORIGINAL(0x5213C0, Colour*, Colour_Flash, (Colour* result, int period, int now), STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x520E60, void, Image_DrawScaledCentre, (void* picture, Graphics* g, float x, float y, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x59FCC0, void, Graphics_SetScale, (Graphics* g, float x, float y, float centreX, float centreY), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5A03A0, void, Graphics_DrawImageCel, (Graphics* g, void* picture, int x, int y, int cell), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5A03E0, void, Graphics_DrawImageCelAt, (Graphics* g, void* picture, int x, int y, int column, int row), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59F560, void, Graphics_DrawImageMirror, (Graphics* g, void* picture, int x, int y, const Rect* part, bool mirrored), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59FBE0, void, Graphics_ClipRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x59FAC0, void, Graphics_ClearClipRect, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59EA50, void, Graphics_SetFont, (Graphics* g, void* font), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EB60, void, Graphics_SetLinearBlend, (Graphics* g, bool blend), STACK(1) REG(ecx, 0))
ORIGINAL(0x59F130, void, Graphics_DrawString, (Graphics* g, const Text* text, int x, int y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x44C3B0, void, Button_Draw, (Button* button, Graphics* g), REG(esi, 0) REG(ecx, 1))
ORIGINAL(0x45FC00, void, Message_Draw, (Message* message, Graphics* g), STACK(1) STACK(0))
ORIGINAL(0x529160, void, ToolTip_Draw, (ToolTip* tip, Graphics* g), STACK(0) REG(ebx, 1))
ORIGINAL(0x45ABB0, void, CrazyDave_DrawTalk, (App* app, Graphics* g), STACK(1) REG(ecx, 0))
ORIGINAL(0x445780, void, Intro_DrawGardenButton, (Intro* intro, Graphics* g), STACK(1) REG(ebx, 0))
ORIGINAL(0x4459F0, void, Intro_DrawPresents, (Intro* intro, Graphics* g), STACK(0) REG(ecx, 1))
void Attachment_DrawAll(Attachment* attachment, Graphics* g, bool partHidden);
ORIGINAL(0x495D30, void, SeedPacket_Draw, (Graphics* g, float x, float y, PlantKind type, PlantKind copied, float notReady, int brightness, bool showsCost, bool dimmed), STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
void PlantImage_Draw(Graphics* g, PlantKind type, float x, float y, PlantKind copied, int look);
float Plant_DrawOffset(Plant* maybePlant, PlantKind type, Board* maybeBoard, int column, int row);
void ZenGarden_DrawPottedPlant(Garden* garden, Graphics* g, float x, float y, PottedPlant* potted, float scale, bool withPot);
void ZenGarden_DrawPotSmall(Garden* garden, Graphics* g, PottedPlant* potted, float x, float y);
Text* Text_Lookup(Text* result, const Text* text);
Text* Text_FormatMoney(Text* result, int tens);
ORIGINAL(0x41A9C0, void, Board_DrawProgressMeter, (Board* board, Graphics* g), STACK(1) STACK(0))
ORIGINAL(0x41B3C0, void, Board_DrawLevelName, (Board* board, Graphics* g), STACK(1) STACK(0))
ORIGINAL(0x41BBB0, void, Board_DrawGardenTools, (Board* board, Graphics* g), STACK(1) STACK(0))
ORIGINAL(0x43CB10, void, Hand_Draw, (Hand* hand, Graphics* g), STACK(1) REG(eax, 0))
ORIGINAL(0x41C370, void, Board_DrawDebugText, (Board* board, Graphics* g), STACK(1) REG(ecx, 0))
ORIGINAL(0x41D330, void, Board_DrawTestFrames, (Board* board, Graphics* g), STACK(1) STACK(0))
ORIGINAL(0x419D50, void, Board_DrawSorted, (Board* board, Graphics* g), STACK(1) STACK(0))
ORIGINAL(0x4526D0, void, GridItem_DrawVase, (GridItem* item, Graphics* g), STACK(1) STACK(0))

// A copy of the original's kind, taken back at the end.
struct GraphicsCopy : Graphics {
    explicit GraphicsCopy(const Graphics* from) { Graphics_ConstructCopy(this, from); }
    GraphicsCopy(const GraphicsCopy&) = delete;
    ~GraphicsCopy() { Graphics_Destruct(this); }
};
constexpr int kFull = 255;
inline Colour White(int alpha) { return {kFull, kFull, kFull, alpha}; }
inline int ToByte(int value) { return value <= 0 ? 0 : value >= kFull ? kFull : value; }
inline void DrawTinted(Graphics* g, const Colour& colour) {
    Graphics_SetColorizeImages(g, true);
    Graphics_SetColor(g, &colour);
}
// What is drawn next goes from dark to light and back.
inline void DrawFlashing(Graphics* g, int now) {
    constexpr int kFlashTime = 75;
    Colour flash;
    Colour_Flash(&flash, kFlashTime, now);
    DrawTinted(g, flash);
}
// The page moved to a place, and back.
inline void MoveBy(Graphics* g, int x, int y) {
    g->x = static_cast<float>(static_cast<double>(x) + g->x);
    g->y = static_cast<float>(static_cast<double>(y) + g->y);
}
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
}  // namespace pvzre
