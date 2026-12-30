// Under and over the lawn: how far the level is, its name, and the tools of the garden (re/board_life.md).
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"
#include "game/object_calls.h"

namespace pvzre {
bool Board_HasMeter(Board* board);
bool Board_MeterSections(Board* board);
bool Board_ToolUnlocked(Board* board, int tool);
int Board_WavesPerFlag(Board* board);
int Board_FlagsDone(Board* board);
Rect* Board_HasShovel(Board* board, Rect* place);
bool TreeOfWisdom_CanFeed(Challenge* challenge);
void Board_DrawHeldGardenTool(Board* board, Graphics* g, int top);
void Text_DrawCentred(const Text* text, void* font, int x, Graphics* g, int y, int how, int red, int green, int blue, int alpha);
Rect* Board_FirstTool(Rect* place, Board* board, int tool);
bool App_IsSlotMachine(App* app);
bool App_IsFinalBoss(App* app);
Text* Text_Translate(Text* result, const char* name);
Text* Text_ReplaceNumber(Text* result, const Text* in, const char* name, int number);
ORIGINAL(0x405DD0, void, String_AssignLetters, (Text* text, const char* letters, int length), STACK(2) STACK(1) REG(ecx, 0))
Text* Level_FormatName(Text* result, int level);
ORIGINAL(0x421E90, Text*, String_Concat, (Text* result, const Text* first, const char* second), STACK(1) REG(esi, 0) REG(edi, 2))
ORIGINAL(0x421F40, Text*, String_ConcatText, (Text* result, const Text* first, const Text* second), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x607010, Text*, Text_FormatThree, (Text* result, const char* pattern, int first, int second, const char* word), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatWords, (Text* result, const char* pattern, const char* first, const char* second), STACK(3) STACK(2) STACK(1) STACK(0))

namespace {
constexpr int kLinear = 1, kFlagLesson = 8;  // state of a mode while the first flag of the tutorial moves
constexpr int kMeterX = 600, kMeterTop = 575, kMeterTextY = 589, kLevelLength = 150;
constexpr Colour kGold{224, 187, 98, kFull};
inline void*& g_pictureMeter = *reinterpret_cast<void**>(0x72EF18);
inline void*& g_pictureMeterParts = *reinterpret_cast<void**>(0x72F128);  // a head, a pole, a flag
inline void*& g_pictureMeterLevel = *reinterpret_cast<void**>(0x72EF54);
inline void*& g_fontMeter = *reinterpret_cast<void**>(0x72F1C8);
inline void*& g_fontName = *reinterpret_cast<void**>(0x72EF94);
inline void*& g_pictureNextGarden = *reinterpret_cast<void**>(0x72F114);
inline void*& g_pictureToolBank = *reinterpret_cast<void**>(0x72EB7C);
inline void*& g_pictureCan = *reinterpret_cast<void**>(0x72ECD8);
inline void*& g_pictureGoldCan = *reinterpret_cast<void**>(0x72EFDC);
inline void*& g_pictureFertilizer = *reinterpret_cast<void**>(0x72EB80);
inline void*& g_pictureBugSpray = *reinterpret_cast<void**>(0x72EF1C);
inline void*& g_picturePhonograph = *reinterpret_cast<void**>(0x72EEFC);
inline void*& g_pictureChocolateTool = *reinterpret_cast<void**>(0x72F060);
inline void*& g_pictureGlove = *reinterpret_cast<void**>(0x72F140);
inline void*& g_pictureMoneySign = *reinterpret_cast<void**>(0x72F8C8);
inline void*& g_pictureTreeFood = *reinterpret_cast<void**>(0x72EDD8);
const char* TextAt(std::uint32_t address) { return reinterpret_cast<const char*>(address); }

int WidthOf(void* font, const Text* text) { return CallVirtual<int>(font, kFontWidth, text); }
void DrawWith(void* font, Graphics* g, int x, int y, const Text* text, const Colour& colour) { CallVirtual<void>(font, kFontDraw, g, x, y, text, &colour, &g->look[kClipAt]); }

struct Translated : MadeWords {
    explicit Translated(const char* name) { Text_Translate(this, name); }
    const char* Letters() const { return LettersOf(*this); }
};

// So many of so many, in the words of the mode.
struct CountOf : MadeWords {
    CountOf(const char* what, int now, int goal) {
        const Translated word(what), pattern(TextAt(0x6EC834));
        Text_FormatThree(this, pattern.Letters(), now, goal, word.Letters());
    }
};
void DrawCount(Graphics* g, int width, const char* what, int now, int goal) {
    constexpr int kMiddle = 2;
    const CountOf count(what, now, goal);
    Text_DrawCentred(&count, g_fontMeter, width / 2 + kMeterX, g, kMeterTextY, kMiddle, kGold.red, kGold.green, kGold.blue, kGold.alpha);
}
int Between(int value, int most) { return value <= 0 ? 0 : value >= most ? most : value; }

// A flag stands where each big wave will be; it goes up when that wave comes.
void DrawFlags(Board* board, Graphics* g, int width) {
    constexpr int kPole = 1, kFlag = 2, kPoleY = 571, kFlagY = 572, kRaised = 14, kRaiseTime = 100, kFirstX = 590, kLastX = 606;
    const int perFlag = Board_WavesPerFlag(board);
    for (int flag = 1; flag <= board->waves / perFlag; ++flag) {
        const int wave = flag * perFlag;
        int up = 0;
        if (wave < board->wavesStarted) up = kRaised;
        else if (wave == board->wavesStarted) up = Curve_WholeNumber(kRaiseTime, 0, board->flagRises, 0, kRaised, kLinear);
        const int x = Curve_WholeNumber(0, board->waves, wave, width + kFirstX, kLastX, kLinear);
        Graphics_DrawImageCelAt(g, g_pictureMeterParts, x, kPoleY, kPole, 0);
        Graphics_DrawImageCelAt(g, g_pictureMeterParts, x, kFlagY - up, kFlag, 0);
    }
}
}  // namespace

// The bar fills from the right to the left while the zombies come.
void Board_DrawProgressMeter(Board* board, Graphics* g) {
    enum { kSunGoal = 2000, kZombies = 1000, kMatches = 75, kMatchesOfBossLess = 7, kBrains = 5 };
    constexpr int kFull143 = 143, kHeadFull = 135, kHeadX = 580, kHeadY = 572, kLevelX = 638;
    if (!Board_HasMeter(board)) return;
    Graphics_DrawImageCel(g, g_pictureMeter, kMeterX, kMeterTop, 0);
    const int width = Image_CellWidth(g_pictureMeter), height = Image_CellHeight(g_pictureMeter);
    const int done = Curve_WholeNumber(0, kLevelLength, board->meter, 0, kFull143, kLinear), left = width - done;
    const Rect from{left - 7, height, done, height}, to{left + kMeterX - 7, kMeterTop, done, height};
    Graphics_DrawImagePartStretched(g, g_pictureMeter, &to, &from);

    const App& app = *board->app;
    const int mode = static_cast<int>(app.mode);
    const bool match = app.mode == Mode::Beghouled || app.mode == Mode::BeghouledTwist, squirrel = app.board && mode == 49, zombiquarium = mode == 23;
    if (match) {
        const CountOf count(TextAt(0x6EC828), board->challenge->points, kMatches);
        Words shown;
        String_Free(&shown);
        Text_Lookup(&shown, &count);
        const int half = WidthOf(g_fontMeter, &shown) / 2;
        DrawWith(g_fontMeter, g, width / 2 - half + kMeterX, kMeterTextY, &shown, kGold);
    } else if (squirrel) DrawCount(g, width, TextAt(0x6EC84C), board->challenge->points, kMatchesOfBossLess);
    else if (app.mode == Mode::SlotMachine) DrawCount(g, width, TextAt(0x6EC858), Between(board->sun, kSunGoal), kSunGoal);
    else if (zombiquarium) DrawCount(g, width, TextAt(0x6EC858), Between(board->sun, kZombies), kZombies);
    else if (IsZombiePuzzle(app)) DrawCount(g, width, TextAt(0x6EC860), board->challenge->points, kBrains);
    else if (Board_MeterSections(board)) DrawFlags(board, g, width);
    Graphics_DrawImage(g, g_pictureMeterLevel, kLevelX, kMeterTextY);
    if (match || zombiquarium || squirrel || App_IsSlotMachine(board->app) || IsZombiePuzzle(app) || App_IsFinalBoss(board->app)) return;
    Graphics_DrawImageCelAt(g, g_pictureMeterParts, width - Curve_WholeNumber(0, kLevelLength, board->meter, 0, kHeadFull, kLinear) + kHeadX, kHeadY, 0, 0);
}
REPLACE_VOID(0x41A9C0, 8, Board_DrawProgressMeter, s0, s1)

namespace {
struct ModeRow { int mode; int unused[4]; const char* name; };
inline const ModeRow* const g_modeRows = reinterpret_cast<const ModeRow*>(0x72A358);

void Assign(Text* text, const char* letters) {
    int length = 0;
    while (letters[length]) ++length;
    String_AssignLetters(text, letters, length);
}

void AssignNameWith(Text* name, const char* mode, const Text& count) {
    const Translated words(mode), pattern(TextAt(0x6EC88C));
    MadeWords both;
    String_AssignPart(name, Text_FormatWords(&both, pattern.Letters(), words.Letters(), LettersOf(count)), 0, -1);
}

void NameOf(Text* name, Board* board) {
    constexpr int kVasesEndless = 60, kIZombieEndless = 70;
    const int mode = static_cast<int>(board->app->mode);
    if (mode == 0) {
        MadeWords number;
        Level_FormatName(&number, board->level);
        const Translated level(TextAt(0x6EC870));
        MadeWords withBlank, whole;
        String_Concat(&withBlank, &level, TextAt(0x6EC86C));
        String_AssignPart(name, String_ConcatText(&whole, &withBlank, &number), 0, -1);
        return;
    }
    const char* const words = g_modeRows[mode].name;
    if (IsSurvival(board->app->mode) || board->app->mode == Mode::LastStand) {
        const int flags = Board_FlagsDone(board);
        if (flags <= 0) return Assign(name, words);
        MadeWords count, line;
        Text_FormatCount(&count, flags, TextAt(0x6EC5C8), TextAt(0x6EC5B8));
        {
            const Words pattern(TextAt(0x6EC878));
            Text_ReplaceName(&line, &pattern, TextAt(0x6EC5D4), &count);
        }
        return AssignNameWith(name, words, line);
    }
    if (mode == kVasesEndless || mode == kIZombieEndless) {
        const int streak = board->challenge->rounds + (board->nextRoundIn > 0);
        if (streak <= 0) return Assign(name, words);
        MadeWords line;
        {
            const Words pattern(TextAt(0x6EC8A0));
            Text_ReplaceNumber(&line, &pattern, TextAt(0x6EBD94), streak);
        }
        return AssignNameWith(name, words, line);
    }
    Assign(name, words);
}
}  // namespace

// The name of the level at the right, before the meter if there is one.
void Board_DrawLevelName(Board* board, Graphics* g) {
    constexpr int kRight = 780, kBeforeMeter = 593, kY = 595, kSinks = 50, kLessonTime = 50, kEased = 4;
    Words name;
    NameOf(&name, board);
    const int right = Board_HasMeter(board) ? kBeforeMeter : kRight;
    const Challenge& challenge = *board->challenge;
    const int y = challenge.state == kFlagLesson ? Curve_WholeNumber(kLessonTime, 0, challenge.stateTime, 0, kSinks, kEased) + kY : kY;
    MadeWords shown;
    Text_Lookup(&shown, &name);
    DrawWith(g_fontName, g, right - WidthOf(g_fontName, &shown), y, &shown, kGold);
}
REPLACE_VOID(0x41B3C0, 8, Board_DrawLevelName, s0, s1)

// The tools the player has bought, with how many times they can still be used. What the hand holds is not at its place.
void Board_DrawGardenTools(Board* board, Graphics* g) {
    enum { kCan = 6, kFertilizer = 7, kBugSpray = 8, kPhonograph = 9, kChocolate = 10, kGlove = 11, kMoneySign = 12, kWheelbarrow = 13, kTreeFood = 14, kNextGarden = 15 };
    constexpr int kHoldsTool = 3, kLessonTime = 50, kRises = -72, kEased = 4, kNextX = 566, kDark = 96, kHalf = 128, kCountFrom = 1000;
    enum Bought { kGoldenCan = 13, kFertilizerLeft = 14, kSprayLeft = 15, kChocolateLeft = 26, kTreeFoodLeft = 28 };
    const Challenge& challenge = *board->challenge;
    const int up = challenge.state == kFlagLesson ? Curve_WholeNumber(kLessonTime, 0, challenge.stateTime, 0, kRises, kEased) : 0;
    const Player& player = *board->app->player;
    const auto draw = [&](void* picture, int x, int y) { Graphics_DrawImage(g, picture, x, y); };
    const auto tint = [&](int light) { DrawTinted(g, {light, light, light, kFull}); };
    for (int tool = kCan; tool <= kNextGarden; ++tool) {
        if (!Board_ToolUnlocked(board, tool)) continue;
        Rect place;
        Board_HasShovel(board, &place);
        if (tool == kNextGarden) {
            if (!board->menuButton->hidden) draw(g_pictureNextGarden, kNextX, place.y + up);
            continue;
        }
        Board_FirstTool(&place, board, tool);
        const int x = place.x, y = place.y + up;
        const Holds holds = board->hand->holds;
        draw(g_pictureToolBank, x, y);
        if (holds == static_cast<Holds>(tool + kHoldsTool)) continue;
        const auto drawLeft = [&](int left) {
            MadeWords count;
            {
                const Translated pattern(TextAt(0x6EC8B4));
                Text_FormatNumber(&count, pattern.Letters(), left);
            }
            Text_DrawCentred(&count, g_fontName, x + 64, g, y + 65, 1, g_white.red, g_white.green, g_white.blue, g_white.alpha);
        };
        const auto drawCounted = [&](void* picture, int toRight, int down, int left) {
            draw(picture, x + toRight, y + down);
            Graphics_SetColorizeImages(g, false);
            drawLeft(left);
        };
        switch (tool) {
            case kCan: draw(player.bought[wares::kGoldenCan] != 0 ? g_pictureGoldCan : g_pictureCan, x - 2, y - 6); break;
            case kFertilizer: {
                const int left = player.bought[wares::kFertilizer] - kCountFrom;
                if (left == 0) tint(kDark);
                else if (board->lesson == Lesson::FeedIt) DrawFlashing(g, board->counter);
                drawCounted(g_pictureFertilizer, -6, -7, left);
                break;
            }
            case kBugSpray: {
                const int left = player.bought[wares::kBugSpray] - kCountFrom;
                if (left == 0) tint(kHalf);
                drawCounted(g_pictureBugSpray, 0, -1, left);
                break;
            }
            case kPhonograph: draw(g_picturePhonograph, x + 2, y + 2); break;
            case kChocolate: {
                const int left = player.bought[wares::kChocolate] - kCountFrom;
                if (left == 0) tint(kHalf);
                drawCounted(g_pictureChocolateTool, 6, 4, left);
                break;
            }
            case kGlove: if (holds != Holds::GardenPlant && holds != Holds::BarrowPlant) draw(g_pictureGlove, x - 6, y - 4); break;
            case kMoneySign: draw(g_pictureMoneySign, x - 5, y - 4); break;
            case kWheelbarrow: Board_DrawHeldGardenTool(board, g, up); break;
            case kTreeFood: {
                int left = player.bought[wares::kTreeFood] - kCountFrom;
                if (left <= 0) {
                    tint(kDark);
                    left = 0;
                }
                if (!TreeOfWisdom_CanFeed(board->challenge)) tint(kDark);
                drawCounted(g_pictureTreeFood, -6, -7, left);
                break;
            }
        }
    }
}
REPLACE_VOID(0x41BBB0, 8, Board_DrawGardenTools, s0, s1)
}  // namespace pvzre
