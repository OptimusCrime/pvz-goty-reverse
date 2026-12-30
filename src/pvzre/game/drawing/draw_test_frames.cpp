// The fourth test view of the original: frames around everything that can be hit or reached (re/board_life.md).
#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"

namespace pvzre {
Rect* Plant_Reach(Rect* box, Plant* plant, int way);
Rect* Plant_HitBox(Rect* box, Plant* plant);
Rect* Zombie_HitBox(Rect* box, Zombie* zombie);
Rect* Zombie_BiteBox(Rect* box, Zombie* zombie);
Rect* Projectile_HitBox(Rect* box, Projectile* shot);
ORIGINAL(0x59EDB0, void, Graphics_DrawRectOf, (Graphics* g, const Rect* rect), STACK(1) REG(ecx, 0))

namespace {
constexpr int kFramesView = 4, kWholeLawn = 800, kDrawnShot = 11, kMowerWidth = 50, kMowerHeight = 80;
void DrawFrame(Graphics* g, const Rect& frame, Colour colour) {
    Graphics_SetColor(g, &colour);
    Graphics_DrawRectOf(g, &frame);
}
}  // namespace

void Board_DrawTestFrames(Board* board, Graphics* g) {
    constexpr Colour kGreen{0, 255, 0, 255}, kRed{255, 0, 0, 255}, kPink{255, 0, 128, 255};
    if (board->testView != kFramesView) return;
    Rect box;
    for (Plant& plant : Each<Plant>(board)) {
        DrawFrame(g, *Plant_HitBox(&box, &plant), kGreen);
        for (int way = 0; way < 2; ++way) {
            Plant_Reach(&box, &plant, way);
            if (box.width < kWholeLawn) DrawFrame(g, box, way ? kPink : kRed);
        }
    }
    for (Zombie& zombie : Each<Zombie>(board)) {
        if (zombie.gone || IsDying(zombie)) continue;
        DrawFrame(g, *Zombie_HitBox(&box, &zombie), kGreen);
        DrawFrame(g, *Zombie_BiteBox(&box, &zombie), kRed);
    }
    for (Mower& mower : Each<Mower>(board)) DrawFrame(g, {Whole(mower.x), Whole(mower.y), kMowerWidth, kMowerHeight}, kRed);
    for (Projectile& shot : Each<Projectile>(board)) if (static_cast<int>(shot.type) == kDrawnShot) DrawFrame(g, *Projectile_HitBox(&box, &shot), kRed);
}
REPLACE_VOID(0x41D330, 8, Board_DrawTestFrames, s0, s1)
}  // namespace pvzre
