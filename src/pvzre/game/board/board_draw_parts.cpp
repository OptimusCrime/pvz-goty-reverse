// Single parts of the picture of the lawn (re/board_life.md, re/level_end.md).
#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_SurvivalGoalReached(Board* board);

// The room behind the front door, for the walk in of the one that won.
void Board_DrawDoorway(Board* board, Graphics* g) {
    constexpr Shift kPlaces[] = {{-126, 225}, {-125, 196}, {-171, 241}, {-172, 246}};
    const int scene = static_cast<int>(board->scene);
    if (scene >= 0 && scene <= 3) Graphics_DrawImage(g, *g_pictureDoorways[scene], kPlaces[scene].x, kPlaces[scene].y);
}
REPLACE_VOID(0x41B2A0, 0, Board_DrawDoorway, eax, ecx)

// The front of the house, over that one.
void Board_DrawHouseDoor(Board* board, Graphics* g) {
    constexpr Shift kPlaces[] = {{-130, 202}, {-128, 207}, {-172, 234}, {-173, 133}, {-220, 81}, {-220, 81}};
    const int scene = static_cast<int>(board->scene);
    if (scene >= 0 && scene <= 5) Graphics_DrawImage(g, *g_pictureHouseDoors[scene], kPlaces[scene].x, kPlaces[scene].y);
}
REPLACE_VOID(0x41B310, 0, Board_DrawHouseDoor, eax, ecx)

// The end of a level: all turns white, black after every ninth level of ten.
void Board_DrawFadeOut(Board* board, Graphics* g) {
    if (board->fadeOut < 0 || (IsSurvival(board->app->mode) && !Board_SurvivalGoalReached(board))) return;
    const int alpha = Curve_WholeNumber(200, 0, board->fadeOut, 0, kFull, 1);
    const Colour black{0, 0, 0, alpha}, white = White(alpha);
    Graphics_SetColor(g, IsOneOf(board->level, 9, 19, 29, 39, 49) ? &black : &white);
    Graphics_FillRect(g, 0, 0, 800, 600);
}
REPLACE_VOID(0x41D720, 0, Board_DrawFadeOut, eax, ebx)

// The ice of one row: pieces of the picture from its end to the right edge, the first cut so that the last fits; it fades in the end.
void Board_DrawIce(Board* board, int row, Graphics* g) {
    constexpr int kEndWidth = 13, kScreen = 800, kFadeTime = 10;
    const int y = Board_ColumnToPixelY(board, 8, row) + 20, height = Image_GetHeight(g_pictureIce);
    const int alpha = ToByte(board->iceTime[row] * kFull / kFadeTime);
    if (alpha < kFull) DrawTinted(g, White(alpha));
    const int end = board->iceFrom[row], width = Image_GetWidth(g_pictureIce);
    for (int x = end + kEndWidth, piece; x < kScreen; x += piece) {
        piece = x == end + kEndWidth ? (kScreen - x) % width : 0;
        if (piece == 0) piece = width;
        const Rect part{width - piece, 0, piece, height}, to{x, y, piece, height};
        Graphics_DrawImagePartStretched(g, g_pictureIce, &to, &part);
    }
    Graphics_DrawImage(g, g_pictureIceEnd, end, y);
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x4195D0, 4, Board_DrawIce, ecx, eax, s0)
}  // namespace pvzre
