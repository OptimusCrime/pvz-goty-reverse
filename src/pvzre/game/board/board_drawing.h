#pragma once
// What the drawing of the board calls that is still the original's (re/drawing.md, re/framework_drawing.md).
#include "game/effects/effects.h"
#include "framework/graphics/drawing.h"
#include "game/board/board_originals.h"

namespace pvzre {
void Image_DrawCellScaledCentre(Graphics* g, void* picture, float x, float y, int cell, float scaleX, float scaleY);
void Image_DrawScaled(void* picture, Graphics* g, float x, float y, float scaleX, float scaleY);
void Image_DrawCellPlain(void* picture, Graphics* g, float x, float y, int cell);
void Reanim_DrawAll(Animation* animation, Graphics* g);
void AlmanacCard_DrawMowerCached(void* pictures, Graphics* g, int kind, float x, float y);
Colour* Colour_Flash(Colour* result, int period, int now);
void Image_DrawScaledCentre(void* picture, Graphics* g, float x, float y, float scaleX, float scaleY);
void Button_Draw(Button* button, Graphics* g);
void Message_Draw(Message* message, Graphics* g);
void ToolTip_Draw(ToolTip* tip, Graphics* g);
void CrazyDave_DrawTalk(App* app, Graphics* g);
void Intro_DrawGardenButton(Intro* intro, Graphics* g);
void Intro_DrawPresents(Intro* intro, Graphics* g);
void Attachment_DrawAll(Attachment* attachment, Graphics* g, bool partHidden);
void SeedPacket_Draw(Graphics* g, float x, float y, PlantKind type, PlantKind copied, float notReady, int brightness, bool showsCost, bool dimmed);
void PlantImage_Draw(Graphics* g, PlantKind type, float x, float y, PlantKind copied, int look);
float Plant_DrawOffset(Plant* maybePlant, PlantKind type, Board* maybeBoard, int column, int row);
void ZenGarden_DrawPottedPlant(Garden* garden, Graphics* g, float x, float y, PottedPlant* potted, float scale, bool withPot);
void ZenGarden_DrawPotSmall(Garden* garden, Graphics* g, PottedPlant* potted, float x, float y);
Text* Text_Lookup(Text* result, const Text* text);
Text* Text_FormatMoney(Text* result, int tens);
void Board_DrawProgressMeter(Board* board, Graphics* g);
void Board_DrawLevelName(Board* board, Graphics* g);
void Board_DrawGardenTools(Board* board, Graphics* g);
void Hand_Draw(Hand* hand, Graphics* g);
void Board_DrawDebugText(Board* board, Graphics* g);
void Board_DrawTestFrames(Board* board, Graphics* g);
void Board_DrawSorted(Board* board, Graphics* g);
void GridItem_DrawVase(GridItem* vase, Graphics* g);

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
