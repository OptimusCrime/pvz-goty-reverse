// Drawing of what stands on the squares (re/objects_life.md).
#include <cmath>

#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_ShovelLesson(Intro* intro);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
bool Board_IsNight(Board* board);

namespace {
constexpr int kAdd = 1;
constexpr double kPi = 3.1415927410125732;
float Narrow(double value) { return static_cast<float>(value); }

// The earth over a grave gives way while the plant that eats it goes down.
int SunkByPlant(const GridItem& grave) {
    constexpr int kGoingDown = 9, kFrom = 400;
    Board* board = grave.board;
    if (grave.column > 8 || grave.row > 5 || (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro))) return 0;
    PlantsOn on;
    Board_PlantsAt(&on, board, grave.column, grave.row);
    if (!on.plant || on.plant->state != kGoingDown) return 0;
    const float done = Narrow((on.plant->stateTime - kFrom) / -400.0);
    const float sunk = done <= 0 ? 10.0f : done >= 1 ? 40.0f : Narrow(done * 30.0 + 10.0);
    return static_cast<int>(sunk);
}
}  // namespace

void GridItem_DrawBrain(GridItem* item, Graphics* g) {
    constexpr int kSquashed = 29, kAdviceBrain = 56;
    if (item->look == kSquashed) return Image_DrawScaled(g_pictureBrain, g, item->x, Narrow(item->y + 20.0), 1, 0.25f);
    Board* board = item->board;
    if (board->message->timeLeft > 0 && board->advice == kAdviceBrain) DrawFlashing(g, board->counter);
    Graphics_DrawImageF(g, g_pictureBrain, item->x, item->y);
    if (item->light > 0) {
        Graphics_SetDrawMode(g, kAdd);
        DrawTinted(g, White(ToByte(item->light * 3)));
        Graphics_DrawImageF(g, g_pictureBrain, item->x, item->y);
        Graphics_SetDrawMode(g, 0);
        Graphics_SetColorizeImages(g, false);
    }
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x451E30, 4, GridItem_DrawBrain, s0, ebx)

// A grave comes out of the ground: the stone from below, then the earth before it.
void GridItem_DrawGrave(GridItem* item, Graphics* g) {
    if (item->count <= 0) return;
    Board* board = item->board;
    const int out = Curve_WholeNumber(0, 100, item->count, 1000, 0, 4);
    const int look = board->graveLook[item->column][item->row];
    const Shift shift = board->squareShift[item->column][item->row];
    const int width = Image_CellWidth(g_pictureGraves), height = Image_CellHeight(g_pictureGraves);
    const int across = look % 5, down = item->row == 0 ? 1 : item->look == 1 ? 0 : 2 + look % 2;
    const int stone = Curve_WholeNumber(0, 1000, out, height, 0, 4), covered = Curve_WholeNumber(0, 50, out, 0, 14, 4), earth = Curve_WholeNumber(500, 1000, out, height, 0, 4);
    const int sunk = SunkByPlant(*item);
    const Rect stonePart{across * width, down * height + sunk, width, stone - sunk - covered}, earthPart{across * width, down * height, width, earth};
    const int x = Board_ColumnToPixelX(board, item->column, item->row) + shift.x - 4;
    const int y = Board_ColumnToPixelY(board, item->column, item->row) + height + shift.y - 9;
    Graphics_DrawImagePart(g, g_pictureGraves, x, y - stone + sunk, &stonePart);
    Graphics_DrawImagePart(g, g_pictureGraveEarth, x, y - earth, &earthPart);
}
REPLACE_VOID(0x451F90, 8, GridItem_DrawGrave, s0, s1)

// The garden's snail with every second place it has just been at, paler the longer ago.
void GridItem_DrawSnail(GridItem* item, Graphics* g) {
    constexpr int kSnail = 10;
    Animation& snail = item->app->effects->animations->block[item->animation & 0xFFFF];
    const float now = snail.at;
    for (int i = item->trailLength - 1; i >= 0; --i) {
        if (i % 2 == 0) continue;
        const TrailPoint& past = item->trail[i];
        const float right = past.x - item->x, below = past.y - item->y, back = Narrow(i / 11.0);
        const float alpha = back >= 1 ? 16.0f : Narrow(back * -48.0 + 64.0);
        const Colour pale = White(static_cast<int>(alpha + 0.5));
        Graphics_SetColor(g, &pale);
        Graphics_SetColorizeImages(g, true);
        snail.at = past.at;
        g->x += right;
        g->y += below;
        Reanim_DrawAll(&snail, g);
        Graphics_SetColorizeImages(g, false);
        g->x -= right;
        g->y -= below;
    }
    snail.at = now;
    if (item->type == kSnail && item->lit) {
        snail.hasAdded = true;
        const Colour light = White(196);
        snail.added[0] = light.red;
        snail.added[1] = light.green;
        snail.added[2] = light.blue;
        snail.added[3] = light.alpha;
    }
    Reanim_DrawAll(&snail, g);
    snail.hasAdded = false;
}
REPLACE_VOID(0x452280, 4, GridItem_DrawSnail, s0, eax)

// A crater by the ground it is in; in the pool it bobs, near its end it looks shallower and then fades.
void GridItem_DrawCrater(GridItem* item, Graphics* g) {
    constexpr int kFadeTime = 25, kShallowBelow = 9000, kWater = 3;
    Board* board = item->board;
    const int column = item->column, row = item->row;
    float x = Narrow(Board_ColumnToPixelX(board, column, row) - 8.0), y = Narrow(Board_ColumnToPixelY(board, column, row) + 40.0);
    if (item->count < kFadeTime) {
        const Colour fading = White(Curve_WholeNumber(kFadeTime, 0, item->count, kFull, 0, 1));
        Graphics_SetColor(g, &fading);
        Graphics_SetColorizeImages(g, true);
    }
    const bool shallow = item->count < kShallowBelow;
    void* picture = g_pictureCrater;
    int cell = shallow;
    if (column >= 0 && row >= 0 && board->squares[column][row] == kWater) {
        picture = Board_IsNight(board) ? g_pictureCraterPoolNight : g_pictureCraterPool;
        const float place = Narrow(row * kPi + column * 0.7853981852531433), time = Narrow(board->counter * 6.2831854820251465 / 200.0);
        const float angle = place + time, wave = Narrow(std::sin(static_cast<double>(angle))), rise = wave + wave;
        y = rise + y;
    } else if (IsOneOf(board->scene, Scene::Roof, Scene::RoofNight)) {
        picture = column < 5 ? g_pictureCraterRoofLeft : g_pictureCraterRoof;
        x = Narrow(x + (column < 5 ? 16.0 : 18.0));
        y = Narrow(y - (column < 5 ? 16.0 : 9.0));
    } else {
        cell = Board_IsNight(board);
        if (shallow) picture = g_pictureCraterFading;
    }
    Image_DrawCellPlain(picture, g, x, y, cell);
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x452450, 8, GridItem_DrawCrater, s0, s1)

void GridItem_DrawLadder(GridItem* item, Graphics* g) {
    const int x = Board_ColumnToPixelX(item->board, item->column, item->row), y = Board_ColumnToPixelY(item->board, item->column, item->row);
    Image_DrawScaled(g_pictureLadder, g, Narrow(x + 25.0), Narrow(y - 4.0), 0.8f, 0.8f);
}
REPLACE_VOID(0x452BC0, 8, GridItem_DrawLadder, s0, s1)

void GridItem_Draw(GridItem* item, Graphics* g) {
    enum { kGrave = 1, kCrater = 2, kLadder = 3, kStillBrain = 6, kVase = 7, kSnail = 10, kBrain = 12 };
    switch (item->type) {
    case kGrave: GridItem_DrawGrave(item, g); break;
    case kCrater: GridItem_DrawCrater(item, g); break;
    case kLadder: GridItem_DrawLadder(item, g); break;
    case kStillBrain: Graphics_DrawImageF(g, g_pictureBrain, item->x, item->y); break;
    case kVase: GridItem_DrawVase(item, g); break;
    case kSnail: return GridItem_DrawSnail(item, g);
    case kBrain: GridItem_DrawBrain(item, g); break;
    default: break;
    }
    if (item->app->effects)
        if (Animation* animation = FindAnimation(*item->app, item->animation)) Reanim_DrawAll(animation, g);
    if (Particles* particles = item->app->effects->particles->systems.Find(item->particles)) ParticleSystem_Draw(particles, g);
}
REPLACE_VOID(0x451D10, 4, GridItem_Draw, s0, eax)
}  // namespace pvzre
