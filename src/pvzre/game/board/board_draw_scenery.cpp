// The picture behind the lawn, and the grass that is rolled out in the first levels (re/board_life.md).
#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_IsPlainNight(Board* board);
void Board_DrawDoorway(Board* board, Graphics* g);
void Challenge_DrawBackdrop(Challenge* challenge, Graphics* g);
struct Graphics; struct PoolEffect; void PoolEffect_Draw(PoolEffect* effect, Graphics* g, bool night);
inline void PoolEffect_Draw(PoolSurface* pool, Graphics* g, bool night) { return Same<void>(static_cast<void (*)(PoolEffect*, Graphics*, bool)>(pvzre::PoolEffect_Draw), pool, g, night); }

namespace {
constexpr int kLeft = -220;  // the pictures are wider than the window
constexpr Shift kOneRow = {19, 265}, kThreeRows = {15, 149};

void Draw(Graphics* g, void* picture, Shift at) { Graphics_DrawImage(g, picture, at.x, at.y); }
// So much of it as has been rolled out by now.
void DrawRolledOut(const Board& board, Graphics* g, void* picture, Shift at, int from, int width) {
    constexpr int kRollTime = 1000;
    const int rolled = Curve_WholeNumber(0, kRollTime, board.unused556c, 0, width, static_cast<CurveKind>(1));
    const Rect part{from, 0, rolled, Image_GetHeight(picture)};
    Graphics_DrawImagePart(g, picture, at.x, at.y, &part);
}

void* PictureOf(int scene) {
    void* const pictures[] = {g_pictureLawnDay, g_pictureLawnNight, g_pictureLawnPool, g_pictureLawnFog, g_pictureLawnRoof,
        g_pictureLawnBoss, g_pictureLawnMushrooms, g_pictureLawnGreenhouse, g_pictureLawnAquarium};
    return scene >= 0 && scene < 9 ? pictures[scene] : nullptr;
}

void DrawLawn(const Board& board, Graphics* g) {
    constexpr Mode kThreeRowsOnly = static_cast<Mode>(38);
    const bool first = IsFirstAdventure(*board.app);
    if (board.level == 1 && first) {
        Draw(g, g_pictureBareEarth, {kLeft, 0});
        DrawRolledOut(board, g, g_pictureGrassOneRow, kOneRow, 0, Image_GetWidth(g_pictureGrassOneRow));
    } else if (((board.level == 2 || board.level == 3) && first) || board.app->mode == kThreeRowsOnly) {
        Draw(g, g_pictureBareEarth, {kLeft, 0});
        Draw(g, g_pictureGrassOneRow, kOneRow);
        DrawRolledOut(board, g, g_pictureGrassThreeRows, kThreeRows, 0, Image_GetWidth(g_pictureGrassThreeRows));
    } else if (board.level == 4 && first) {
        constexpr int kLawnLeft = 232, kLawnWidth = 773;
        Draw(g, g_pictureBareEarth, {kLeft, 0});
        Draw(g, g_pictureGrassThreeRows, kThreeRows);
        DrawRolledOut(board, g, g_pictureLawnDay, {kLawnLeft + kLeft, 0}, kLawnLeft, kLawnWidth);
    } else if (void* picture = PictureOf(static_cast<int>(board.scene))) {
        const bool fitsWindow = picture == g_pictureLawnMushrooms || picture == g_pictureLawnGreenhouse || picture == g_pictureLawnAquarium;
        Draw(g, picture, {fitsWindow ? 0 : kLeft, 0});
    }
}
}  // namespace

void Board_DrawScenery(Board* board, Graphics* g) {
    const App& app = *board->app;
    DrawLawn(*board, g);
    if (app.state == AppState::Lost) Board_DrawDoorway(board, g);
    if (board->scene == Scene::Pool || board->scene == Scene::Fog) PoolEffect_Draw(app.poolSurface, g, board->scene == Scene::Fog);
    if (board->lesson == Lesson::PlantIt) {  // here the first plant shall go
        GraphicsCopy flashing(g);
        DrawFlashing(&flashing, board->counter);
        Draw(&flashing, g_pictureGrassOneRow, kOneRow);
        Graphics_SetColorizeImages(&flashing, false);
    }
    Challenge_DrawBackdrop(board->challenge, g);
    if (app.state == AppState::Intro && Board_IsPlainNight(board)) Draw(g, g_pictureNightGrave, {1092, 40});
}
REPLACE_VOID(0x419720, 4, Board_DrawScenery, ebx, s0)
}  // namespace pvzre
