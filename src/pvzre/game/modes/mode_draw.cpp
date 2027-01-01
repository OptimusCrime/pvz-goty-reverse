// What the special modes draw on the lawn: rain and lightning, pictures to be planted, craters, lines (re/minigames.md, re/credits_and_board_details.md).
#include "framework/widgets/widget_records.h"
#include "game/modes/mode_drawing.h"

namespace pvzre {
void ZenGarden_DrawFreeSpots(Garden* garden, Graphics* g);

namespace {
constexpr int kLinear = 1;
bool IsBetween(Mode mode, Mode first, Mode last) { return mode >= first && mode <= last; }
void FillScreen(Graphics* g, const Colour& colour) {
    Graphics_SetColor(g, &colour);
    Graphics_FillRect(g, -1000, -1000, 2800, 2600);  // more than the window: the lawn may be moved
}
}  // namespace

// Darkness that flickers, and over it a white flash that is gone at half of the time.
void Challenge_DrawFlash(Challenge* challenge, int timeLeft, int brightest, Graphics* g) {
    constexpr int kStart = 150, kFlashEnd = 75, kFlickerEvery = 6, kFlicker = 64;
    Generator random;
    Random_ConstructSeeded(&random, challenge->board->counter / kFlickerEvery);
    const int dark = Curve_WholeNumber(kStart, 0, timeLeft, kFull - brightest, kFull, kLinear);
    FillScreen(g, {0, 0, 0, ToByte(Random_NextBelowPublic(&random, kFlicker) + dark - kFlicker / 2)});
    FillScreen(g, {kFull, kFull, kFull, Curve_WholeNumber(kStart, kFlashEnd, timeLeft, brightest, 0, kLinear)});
}
REPLACE_VOID(0x42A520, 0, Challenge_DrawFlash, eax, ebx, edi, esi)

// In the storm the lawn is black but for the flashes: a weak one before a strong one, a slow one, a single one.
void Challenge_DrawLightning(Challenge* challenge, Graphics* g) {
    enum { kTwoFlashes = 5, kSlowFlash = 6, kOneFlash = 7 };
    constexpr int kFlash = 150, kWeak = 92;
    const int left = challenge->stateTime;
    if (challenge->state == kTwoFlashes && left < 2 * kFlash) {
        if (left > kFlash) Challenge_DrawFlash(challenge, left - kFlash, kFull, g);
        else Challenge_DrawFlash(challenge, left, kWeak, g);
    } else if (challenge->state == kSlowFlash && left < 2 * kFlash) Challenge_DrawFlash(challenge, left / 2, kFull, g);
    else if (challenge->state == kOneFlash && left < kFlash) Challenge_DrawFlash(challenge, left, kFull, g);
    else FillScreen(g, {0, 0, 0, kFull});
    Board_DrawFrontLayer(challenge->board, g);
    Board_DrawModeButton(challenge->board, g);
}
REPLACE_VOID(0x42A980, 4, Challenge_DrawLightning, s0, eax)

// Two layers of the same picture, the nearer one larger and faster.
void Challenge_DrawRain(Challenge* challenge, Graphics* g) {
    constexpr int kSize = 100, kColumns = 9, kRows = 7;
    const Board& board = *challenge->board;
    if (board.intro && board.intro->app->state == AppState::Intro && !board.intro->loaded) return;
    if (!App_Is3D(challenge->app)) return;
    const int time = board.animationCounter;
    const int moved = -kSize * ((board.place.x > 0 ? board.place.x + kSize : board.place.x) / kSize);  // covers the window where the lawn is moved
    const int farX = Curve_WholeNumber(0, 100, time % 100, 0, -kSize, kLinear) + moved, farY = Curve_WholeNumber(0, 20, time % 20, -kSize, 0, kLinear);
    for (int column = 0; column < kColumns; ++column)
        for (int row = 0; row < kRows; ++row) Graphics_DrawImage(g, g_pictureRain, farX + kSize * column, farY + kSize * row);
    constexpr float kNear = 1.5f;
    const int nearX = Curve_WholeNumber(0, 161, time % 161, 0, -kSize, kLinear), nearY = Curve_WholeNumber(0, 33, time % 33, -kSize, 0, kLinear);
    for (int column = 0; column < kColumns; ++column) {
        const float x = static_cast<float>((column * double{kSize} + nearX) * kNear + static_cast<float>(moved));
        for (int row = 0; row < kRows; ++row) Image_DrawScaled(g_pictureRain, g, x, static_cast<float>((row * double{kSize} + nearY) * kNear), kNear, kNear);
    }
}
REPLACE_VOID(0x42A690, 4, Challenge_DrawRain, s0, eax)

void Challenge_DrawWeather(Challenge* challenge, Graphics* g) {
    const App& app = *challenge->app;
    if (IsStormLevel(app) || app.mode == Mode::Rain) Challenge_DrawRain(challenge, g);
    if (IsStormLevel(app)) Challenge_DrawLightning(challenge, g);
}
REPLACE_VOID(0x42A620, 0, Challenge_DrawWeather, esi, edi)

// The machine beside the packets; it flashes until it has been used a few times.
void Challenge_DrawSlotMachine(Challenge* challenge, Graphics* g) {
    constexpr int kKnown = 3, kTurning = 4, kFlashTime = 75;
    if (challenge->app->state == AppState::Lost) return;
    GraphicsCopy page(g);
    Board& board = *challenge->board;
    if (challenge->pulls < kKnown && board.hand->holds == Holds::Nothing && challenge->state != kTurning && !Board_IsEnding(&board)) {
        Colour flash;
        Colour_Flash(&flash, kFlashTime, board.counter);
        Graphics_SetColorizeImages(&page, true);
        Graphics_SetColor(&page, &flash);
    }
    page.x = static_cast<float>(board.bank->place.x - board.place.x);
    page.y = static_cast<float>(board.bank->place.y - board.place.y);
    Reanim_DrawAll(&AnimationOf(challenge->app, challenge->animation), &page);
}
REPLACE_VOID(0x428D60, 0, Challenge_DrawSlotMachine, edx, ecx)

// Plants still missing in the picture to be planted, seen through.
void Challenge_DrawPictureHints(Challenge* challenge, Graphics* g) {
    constexpr Colour kFaint{kFull, kFull, kFull, 100};
    constexpr PlantKind kAny{-1};
    Graphics_SetColorizeImages(g, true);
    Graphics_SetColor(g, &kFaint);
    const Mode mode = challenge->app->mode;
    const LawnPicture* picture = mode == Mode::Picture2 ? &g_lawnPicture2 : mode == Mode::Picture3 ? &g_lawnPicture3 : mode == Mode::Picture ? &g_lawnPicture1 : nullptr;
    Board* board = challenge->board;
    for (int row = 0; picture && row < 6; ++row)
        for (int column = 0; column < 9; ++column) {
            const PlantKind wanted = (*picture)[row][column];
            if (wanted == kAny) continue;
            if (!IsNutLevel(*board->app) || Board_ShovelLesson(board->intro)) {
                PlantsOn on;
                Board_PlantsAt(&on, board, column, row);
                if (on.plant) continue;
            }
            const int x = Board_ColumnToPixelX(board, column, row), y = Board_ColumnToPixelY(board, column, row);
            PlantImage_Draw(g, wanted, static_cast<float>(x), static_cast<float>(y), PlantKind::None, 0);
        }
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x428950, 8, Challenge_DrawPictureHints, s0, s1)

// Craters of match three, and the ring around the four plants that would turn.
void Beghouled_DrawCells(Challenge* challenge, Graphics* g) {
    constexpr int kOnPacket = 3;
    Board* board = challenge->board;
    for (int row = 0; row < 5; ++row)
        for (int column = 0; column < 9; ++column) {
            if (!challenge->holes[column][row]) continue;
            const int x = Board_ColumnToPixelX(board, column, row), y = Board_ColumnToPixelY(board, column, row);
            Graphics_DrawImageCelAt(g, g_pictureCrater, x - 8, y + 40, 1, 0);
        }
    if (challenge->app->mode != Mode::BeghouledTwist) return;
    Hit hit;
    const WidgetManager& pointer = *challenge->app->windows;
    Board_HitTest(board, pointer.mouseX - board->place.x, pointer.mouseY - board->place.y, &hit);
    if (challenge->column == -1 || challenge->row == -1 || hit.kind == kOnPacket) return;
    const float x = static_cast<float>(Board_ColumnToPixelX(board, challenge->column, challenge->row) + 80);
    const float y = static_cast<float>(Board_ColumnToPixelY(board, challenge->column, challenge->row) + 100);
    const Image& ring = *static_cast<const Image*>(g_pictureTurnRing);
    const Rect whole{0, 0, ring.width, ring.height};
    constexpr double kFullTurn = 6.2831854820251465, kTurnsEach = 0.0010000000474974513;
    const float angle = static_cast<float>(-board->counter * kFullTurn * kTurnsEach);
    float matrix[9];
    Matrix_FromScaleAngle(matrix, x, y, angle, 1, 1);
    constexpr Colour kHalf{kFull, kFull, kFull, 128};
    constexpr int kClip = 0, kDrawMode = 9;  // in the state of the page
    Image_DrawTransformed(g_pictureTurnRing, g, &whole, matrix, &g->look[kClip], &kHalf, g->look[kDrawMode]);
}
REPLACE_VOID(0x428B30, 8, Beghouled_DrawCells, s0, s1)

void Challenge_DrawBackdrop(Challenge* challenge, Graphics* g) {
    const App& app = *challenge->app;
    const auto line = [g](int x, int y) { Graphics_DrawImage(g, g_pictureBowlingLine, x, y); };
    if (app.board && IsOneOf(app.mode, Mode::Picture, Mode::Picture2, Mode::Picture3)) Challenge_DrawPictureHints(challenge, g);
    if (app.mode == Mode::Tree) TreeOfWisdom_Draw(challenge, g);
    if (IsMatchThree(app.mode)) Beghouled_DrawCells(challenge, g);
    if (IsNutLevel(app) && challenge->redLine) line(268, 77);
    // How far the zombies of the puzzle may be placed.
    constexpr Mode kSixthPuzzle{0x42}, kNinthPuzzle{0x45};
    if (app.mode >= Mode::ZombiePuzzleFirst && app.mode < kSixthPuzzle) line(352, 73);
    if (IsBetween(app.mode, kSixthPuzzle, Mode::ZombiePuzzleLast) && app.mode != kNinthPuzzle) line(432, 73);
    if (app.mode == kNinthPuzzle) line(512, 73);
    if (app.board && app.mode == Mode::SlotMachine) Challenge_DrawSlotMachine(challenge, g);
    if (app.mode == Mode::Garden) ZenGarden_DrawFreeSpots(app.garden, g);
}
REPLACE_VOID(0x428E80, 0, Challenge_DrawBackdrop, eax, edi)
}  // namespace pvzre
