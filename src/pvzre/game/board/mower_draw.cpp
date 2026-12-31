// Drawing of the mowers (re/objects_life.md).
#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_IsNight(Board* board);

namespace {
enum { kPlain, kPoolCleaner, kRoofCleaner, kTrickedOut };
constexpr int kDriving = 2, kFlat = 3, kGoesUnder = 1, kComesUp = 3;
void Move(Graphics& g, double x, double y) {
    g.x = static_cast<float>(g.x + x);
    g.y = static_cast<float>(g.y + y);
}
void DrawShadow(const Mower& mower, Graphics* g) {
    float x = static_cast<float>(mower.x - 7.0), y = static_cast<float>(static_cast<double>(mower.y) - mower.height + 47.0), stretched = 1;
    if (mower.kind == kPoolCleaner) {
        x = static_cast<float>(x - 17.0);
        y = static_cast<float>(y - 8.0);
    } else if (mower.kind == kRoofCleaner) {
        x = static_cast<float>(x - 9.0);
        y = static_cast<float>(y - 36.0);
        stretched = 1.2f;
        if (mower.state == kDriving) y = static_cast<float>(y + 36.0);
    }
    Image_DrawCellScaledCentre(g, Board_IsNight(mower.board) ? g_pictureShadowNight : g_pictureShadow, x, y, 0, 1, stretched);
}
}  // namespace

void LawnMower_Draw(Mower* mower, Graphics* g) {
    if (!mower->visible) return;
    if (mower->poolState == 0 || mower->poolState < 0 || mower->poolState > kComesUp)
        if (mower->state != kFlat) DrawShadow(*mower, g);
    GraphicsCopy own(g);
    own.x = static_cast<float>(mower->x + 6.0 + own.x);
    own.y = static_cast<float>(static_cast<double>(mower->y) - mower->height + own.y);
    const bool drives = mower->state == kDriving;
    if (mower->kind == kPoolCleaner) {
        Move(own, drives ? -10 : 0, drives ? -7 : -33);
        if (IsOneOf(mower->poolState, kGoesUnder, kComesUp)) Graphics_SetClipRect(&own, -50, -50, 150, static_cast<int>(mower->height + 132.0));
    } else if (mower->kind == kRoofCleaner) Move(own, drives ? -10 : 0, drives ? -4 : -40);
    if (drives || mower->state == kFlat) Reanim_DrawAll(&mower->app->effects->animations->block[mower->animation & 0xFFFF], &own);
    else AlmanacCard_DrawMowerCached(mower->app->smallPictures, &own, mower->kind == kPlain && mower->board->trickedOut ? kTrickedOut : mower->kind, 0, 19);
}
REPLACE_VOID(0x45EC90, 0, LawnMower_Draw, edx, ecx)
}  // namespace pvzre
