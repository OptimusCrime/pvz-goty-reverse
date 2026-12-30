// The layers over the lawn (re/board_life.md, re/drawing.md): fog, tools, buttons, money, and what lies on top of all.
#include <cmath>
#include <cstdlib>

#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"

namespace pvzre {
Rect* Board_HasShovel(Board* board, Rect* place);
bool Board_ShowsVaseNext(Board* board);
void Board_DrawModeButton(Board* board, Graphics* g);
void Board_DrawTools(Board* board, Graphics* g);
void SeedBank_Draw(Bank* bank, Graphics* g);
PlantKind Board_PointerSeed(Board* board);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);

namespace {
constexpr double kTwoPi = 6.2831854820251465;
constexpr int kAdd = 1, kFinalWords = 16;  // the last wave's words lie under the tools
float Narrow(double value) { return static_cast<float>(value); }
float Sine(double angle) { return Narrow(std::sin(angle)); }
bool GardenOrTree(const App& app) { return IsOneOf(app.mode, Mode::Garden, Mode::Tree); }
bool InDarkGarden(const Board& board) { return IsOneOf(static_cast<int>(board.scene), 6, 8); }
int PictureWidth(void* picture) { return static_cast<int*>(picture)[9]; }
int PictureHeight(void* picture) { return static_cast<int*>(picture)[10]; }

// In the dark or behind fog the buttons are drawn over it.
bool ButtonsOnTop(const Board& board) { return !(IsStormLevel(*board.app) || board.app->mode == Mode::StormyNight) && board.scene == Scene::Fog; }
bool HeldPotOf(Glow* glow, PottedPlant** pot) {
    enum { kGardenPlant = 3, kWheelbarrow = 5, kWheelbarrowTool = 16 };
    const Board& board = *glow->board;
    if (IsOneOf(board.hand->holds, kWheelbarrowTool, kWheelbarrow)) *pot = ZenGarden_InWheelbarrow(glow->app->garden);
    else if (board.hand->holds == kGardenPlant) *pot = &glow->app->player->pots[board.plants.block[board.hand->gardenPlant & 0xFFFF].pot];
    else return false;
    return *pot != nullptr;
}
}  // namespace

// Clouds that sway a little and change their brightness with it; thicker ones are darker.
void Board_DrawFog(Board* board, Graphics* g) {
    constexpr int kKinds = 8, kRows = 7, kColumns = 9;
    const bool smooth = App_Is3D(board->app);
    void* picture = smooth ? g_pictureFog : g_pictureFogPlain;
    for (int column = 0; column < kColumns; ++column)
        for (int row = 0; row < kRows; ++row) {
            const int thick = board->fog[column][row];
            if (thick == 0) continue;
            const int look = board->graveLook[column][row % 6];
            float x = Narrow(static_cast<double>(column * 80) + board->fogShift - 15.0), y = Narrow(row * 85 + 20.0);
            const double time = board->counter * kTwoPi;
            const float down = Narrow(row * 3.0 * kTwoPi / 7.0), slow = Narrow(time / 900.0), first = Narrow(static_cast<double>(down) + slow);
            const double swayDown = Sine(first) * 4.0 + 13.0;
            const float across = Narrow(column * 3.0 * kTwoPi / 9.0), fast = Narrow(time / 500.0), second = Narrow(static_cast<double>(across) + fast);
            const float sway = Narrow(Sine(second) * 8.0 + swayDown);
            int grey = static_cast<int>(static_cast<int>(255.0 - look * 1.5) - sway * 1.5), blue = static_cast<int>(static_cast<double>(kFull - look) - sway), cell = look % kKinds;
            if (!App_Is3D(board->app)) {
                x = Narrow(x + 10.0);
                y = Narrow(y + 23.0);
                cell = look % static_cast<int*>(g_pictureFogPlain)[12];
                grey = blue = kFull;
            }
            DrawTinted(g, {grey, grey, blue, thick});
            const int left = static_cast<int>(x), top = static_cast<int>(y);
            Graphics_DrawImageCelAt(g, picture, left, top, cell, 0);
            if (column == kColumns - 1) Graphics_DrawImageCelAt(g, picture, left + 80, top, cell, 0);
            Graphics_SetColorizeImages(g, false);
        }
}
REPLACE_VOID(0x41DFF0, 8, Board_DrawFog, s0, s1)

// The menu button and the one for starting; they go out of the picture when the tree's shop opens.
void Board_DrawModeButton(Board* board, Graphics* g) {
    constexpr int kLeaving = 8, kLessonMenu = 27, kLessonShop = 25, kUp = -10, kRight = 678;
    if (board->app->mode == Mode::Garden) {
        const Challenge& c = *board->challenge;
        if (c.state == kLeaving) {
            board->menuButton->y = Curve_WholeNumber(50, 0, c.stateTime, kUp, -50, 4);
            board->startButton->x = Curve_WholeNumber(50, 0, board->challenge->stateTime, kRight, 800, 4);
        } else {
            board->menuButton->y = kUp;
            board->startButton->x = kRight;
        }
    }
    if (board->lesson == kLessonMenu) DrawFlashing(g, board->counter);
    Button_Draw(board->menuButton, g);
    Graphics_SetColorizeImages(g, false);
    if (!board->startButton || board->app->mode == Mode::LastStand) return;
    if (board->lesson == kLessonShop) DrawFlashing(g, board->counter);
    Button_Draw(board->startButton, g);
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x41D7E0, 4, Board_DrawModeButton, ebx, s0)

void Board_DrawTools(Board* board, Graphics* g) {
    constexpr int kHoldsShovel = 6, kShovelAsked = 15;
    if (!GardenOrTree(*board->app) && board->shovelShown) {
        Rect place;
        Board_HasShovel(board, &place);
        Graphics_DrawImage(g, g_pictureShovelBank, place.x, place.y);
        if (board->hand->holds != kHoldsShovel) {
            if (board->challenge->state == kShovelAsked) DrawFlashing(g, board->counter);
            Graphics_DrawImage(g, g_pictureShovel, place.x - 7, place.y - 3);
            Graphics_SetColorizeImages(g, false);
        }
    }
    if (GardenOrTree(*board->app)) Board_DrawGardenTools(board, g);
}
REPLACE_VOID(0x41C280, 4, Board_DrawTools, ebx, s0)

namespace {
// Light that moves over the aquarium: one picture, its ends at the sides, forwards and back.
void DrawWaterLight(const Board& board, Graphics* g) {
    constexpr int kPictures = 11;
    const int frame = std::abs(board.counter / 8 % (2 * kPictures) - kPictures);
    Graphics_SetDrawMode(g, kAdd);
    Graphics_DrawImageCel(g, g_pictureWaterSide, 0, 40, frame);
    for (int x = 160; x <= 480; x += 160) Graphics_DrawImageCel(g, g_pictureWaterMiddle, x, 40, frame);
    const int width = Image_CellWidth(g_pictureWaterSide), height = Image_CellHeight(g_pictureWaterSide);
    const Rect part{0, height * frame, width, height};
    Graphics_DrawImageMirror(g, g_pictureWaterSide, 640, 40, &part, true);
    Graphics_SetDrawMode(g, 0);
}
}  // namespace

void Board_DrawFrontLayer(Board* board, Graphics* g) {
    const int scene = static_cast<int>(board->scene);
    if (scene == 8) DrawWaterLight(*board, g);
    if (IsOneOf(scene, 7, 8)) {
        Graphics_SetDrawMode(g, kAdd);
        const Rect all{0, 0, PictureWidth(g_pictureGreenhouseLight), PictureHeight(g_pictureGreenhouseLight)}, page{0, 0, 800, 600};
        Graphics_DrawImagePartStretched(g, g_pictureGreenhouseLight, &page, &all);
        Graphics_SetDrawMode(g, 0);
    }
    if (board->app->state != AppState::Lost) {
        if (board->bank->visible) {
            MoveBy(g, board->bank->place.x, board->bank->place.y);
            SeedBank_Draw(board->bank, g);
            MoveBy(g, -board->bank->place.x, -board->bank->place.y);
        }
        if (board->message->style == kFinalWords) Message_Draw(board->message, g);
    }
    Board_DrawTools(board, g);
    if (!ButtonsOnTop(*board)) Board_DrawModeButton(board, g);
}
REPLACE_VOID(0x41D920, 4, Board_DrawFrontLayer, s0, eax)

// The player's money, while it changes or the neighbour sells.
void Board_DrawMoney(Board* board, Graphics* g) {
    constexpr int kWidthSlot = 0x1C, kShownFor = 15;
    const App& app = *board->app;
    if ((app.state != AppState::Playing && app.neighbour == 0) || board->moneyShown <= 0) return;
    const int y = 599 - PictureHeight(g_pictureMoneyBank);
    const int x = app.mode == Mode::Garden || app.neighbour != 0 ? 450 - board->drawnX : 57;
    Graphics_SetColorizeImages(g, true);
    const int alpha = ToByte(board->moneyShown * kFull / kShownFor);
    const Colour white = White(alpha), green{180, 255, 90, alpha};
    Graphics_SetColor(g, &white);
    Graphics_DrawImage(g, g_pictureMoneyBank, x, y);
    Graphics_SetColor(g, &green);
    Graphics_SetFont(g, g_fontMoney);
    Text amount;
    Text_FormatMoney(&amount, app.player->money);
    Graphics_DrawString(g, &amount, x - CallVirtual<int>(g_fontMoney, kWidthSlot, &amount) + 116, y + 24);
    Graphics_SetColorizeImages(g, false);
    String_Free(&amount);
}
REPLACE_VOID(0x41DB50, 4, Board_DrawMoney, s0, edi)

namespace {
void Cover(Graphics* g, const Colour& colour) {
    Graphics_SetColor(g, &colour);
    Graphics_FillRect(g, 0, 0, 800, 600);
}
}  // namespace

void Board_DrawTop(Board* board, Graphics* g) {
    App& app = *board->app;
    if (ButtonsOnTop(*board)) Board_DrawModeButton(board, g);
    if (board->frozenFor > 0) Cover(g, {200, 200, 200, 210});
    if (board->app->state == AppState::Playing || board->app->mode == Mode::Tree) {
        Board_DrawProgressMeter(board, g);
        Board_DrawLevelName(board, g);
    }
    if (board->startButton && app.mode == Mode::LastStand) Button_Draw(board->startButton, g);
    if (IsOneOf(app.mode, Mode::Advert, Mode::Credits) && board->intro->done) Cover(g, {0, 0, 0, kFull});
    if (app.mode == Mode::Advert) Intro_DrawGardenButton(board->intro, g);
    if (app.mode == Mode::Credits) Intro_DrawPresents(board->intro, g);
    if (app.state == AppState::Intro || GardenOrTree(app) || Board_ShowsVaseNext(board)) {
        GraphicsCopy still(g);
        still.x = Narrow(static_cast<double>(still.x) - board->drawnX);
        still.y = Narrow(static_cast<double>(still.y) - board->drawnY);
        CrazyDave_DrawTalk(board->app, &still);
    }
    if (board->message->style != kFinalWords) Message_Draw(board->message, g);
    if (board->frozenFor == 0 && board->hand->visible) {
        MoveBy(g, board->hand->x, board->hand->y);
        Hand_Draw(board->hand, g);
        MoveBy(g, -board->hand->x, -board->hand->y);
    }
    ToolTip_Draw(board->toolTip, g);
    Board_DrawDebugText(board, g);
    Board_DrawTestFrames(board, g);
}
REPLACE_VOID(0x41E300, 4, Board_DrawTop, edi, s0)

// The pale plant on the square where the held one would stand; in the level with columns on all rows.
void Board_DrawPlantPreview(Glow* glow, Graphics* g) {
    constexpr int kImpHead = 73;
    const PlantKind type = Board_PointerSeed(glow->board);
    if (type == PlantKind::None) return;
    DrawTinted(g, White(100));
    const auto draw = [&](float x, double y) { PlantImage_Draw(g, glow->board->hand->type, x, Narrow(y), glow->board->hand->copied, 0); };
    PottedPlant* pot = nullptr;
    if (HeldPotOf(glow, &pot)) ZenGarden_DrawPottedPlant(glow->app->garden, g, 0, 0, pot, 1, !InDarkGarden(*glow->board));
    else if (IsZombiePuzzle(*glow->app)) {
        float down = Plant_DrawOffset(nullptr, type, glow->board, glow->column, glow->row);
        if (static_cast<int>(type) == kImpHead) down = Narrow(down - 30.0);
        draw(-49, down - 78.0);
    } else draw(0, Plant_DrawOffset(nullptr, type, glow->board, glow->column, glow->row));
    if (glow->app->mode == Mode::Columns)
        for (int row = 0; row < 6; ++row) {
            if (row == glow->row || Board_CanPlantAt(glow->board, glow->column, row, type) != 0) continue;
            const float down = Plant_DrawOffset(nullptr, type, glow->board, glow->column, row);
            draw(0, (row - glow->row) * 85.0 + down);
        }
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x43D170, 4, Board_DrawPlantPreview, ebx, s0)
}  // namespace pvzre
