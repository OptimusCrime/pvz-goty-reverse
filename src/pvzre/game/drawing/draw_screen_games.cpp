// The choice of mini-games, puzzles and survival levels (re/screens_detail.md).
#include "game_data.h"
#include "framework/misc/text_print.h"
#include "game/drawing/draw_screens.h"
#include "game/screens/menu_shared.h"
#include <cstring>

namespace pvzre {
bool App_AdventureDone(App* app);
bool App_ModeWon(App* app, Mode mode);
int App_CountTrophies(App* app, int page);
int ChallengeScreen_IsLocked(ChallengeScreen* screen, int row);
int ChallengeScreen_LockReason(ChallengeScreen* screen, int row);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
void ToolTip_SetBody(ToolTip* tip, const Text* text);
Text* Text_FormatCount(Text* result, int count, const char* one, const char* many);

namespace {
enum Page { kSurvival = 0, kMiniGames = 1, kPuzzles = 3 };
enum Unlocking { kStillLocked = 1, kOpening = 2 };
constexpr Colour kWhite{kFull, kFull, kFull, kFull};
constexpr int kRows = 72, kDark = 92, kEven = 1;
constexpr GameTextAt g_unknownName{0x6ED8C8}, g_needsAdventure{0x6ED940};
void* const& g_lockPicture = GameVariable<void* const>(0x72F374), * const& g_openLockPicture = GameVariable<void* const>(0x72EF98);

MenuButton* ButtonOf(ChallengeScreen* screen, int row) { return static_cast<MenuButton*>(screen->games[row]); }
ToolTip* TipOf(ChallengeScreen* screen) { return FieldAt<ToolTip*>(screen, 0x1DC); }
bool& IsShown(ToolTip* tip) { return FieldAt<bool>(tip, 0x64); }

void DrawGamePicture(ChallengeScreen* screen, Graphics* g, int row, bool disabled, int x, int y) {
    const auto shade = [&](int light) {
        const Colour grey{light, light, light, kFull};
        Graphics_SetColor(g, &grey);
    };
    if (disabled) {
        shade(kDark);
        Graphics_SetColorizeImages(g, true);
    }
    if (row == screen->unlocked) {
        if (screen->unlocking == kStillLocked) shade(kDark);
        else if (screen->unlocking == kOpening) shade(Curve_WholeNumber(50, 25, screen->unlockTime, kDark, kFull, static_cast<CurveKind>(kEven)));
        Graphics_SetColorizeImages(g, true);
    }
    Graphics_DrawImageCelAt(g, PictureAt(screen->page == kSurvival ? 0x72F49C : 0x72F1A4), x + 13, y + 4, g_modeRows[row].picture, 0);
    Graphics_SetColorizeImages(g, false);
}

// A long name is broken at a blank near its middle.
void DrawName(ChallengeScreen* screen, Graphics* g, const Text& name, bool disabled, int x, int y, const Colour& colour) {
    constexpr int kLong = 13;
    const auto line = [&](const Text& text, int at) { DrawAbout(g, &text, PictureAt(0x72F440), x + 52, y + at, colour); };
    const int length = static_cast<int>(name.size);
    if (length < kLong) return line(name, 96);
    const int middle = screen->page == kSurvival && !disabled ? 7 : length / 2 - 1;
    const char* blank = std::strchr(Letters(&name) + middle, ' ');
    if (!blank) blank = std::strchr(Letters(&name), ' ');
    const int first = blank ? static_cast<int>(blank - Letters(&name)) : length, second = blank ? length - first - 1 : 0;
    MadeText upper;
    line(*String_Part(&upper, &name, 0, first), 88);
    if (second <= 0) return;
    MadeText lower;
    line(*String_Part(&lower, &name, first + 1, second), 102);
}

void DrawLock(Graphics* g, void* picture, double x, double y) {
    constexpr float kSize = 0.7f;
    Image_DrawScaled(picture, g, static_cast<float>(x), static_cast<float>(y), kSize, kSize);
}
void DrawOpeningLock(ChallengeScreen* screen, Graphics* g, int x, int y) {
    void* picture = g_lockPicture;
    if (screen->unlocking == kOpening) {
        const Colour fading{kFull, kFull, kFull, Curve_WholeNumber(25, 0, screen->unlockTime, kFull, 0, static_cast<CurveKind>(kEven))};
        Graphics_SetColor(g, &fading);
        Graphics_SetColorizeImages(g, true);
        picture = g_openLockPicture;
    }
    DrawLock(g, picture, x + 24.0 + screen->shakeX, y + 9.0 + screen->shakeY);
    Graphics_SetColorizeImages(g, false);
}

// How far the player came: a trophy, the longest run of an endless puzzle or the flags of a survival level.
void DrawRecord(ChallengeScreen* screen, Graphics* g, int row, int record, int x, int y) {
    const Mode mode = g_modeRows[row].mode;
    const Colour red{kFull, 0, 0, kFull};
    if (App_ModeWon(screen->app, mode)) {
        Graphics_DrawImage(g, PictureAt(0x72F4C8), x - 6, y - 2);
    } else if (IsOneOf(mode, Mode::VaseLast, Mode::ZombiePuzzleLast)) {
        MadeText run;
        {
            const OwnText pattern(GameText(0x6ED8E4));
            Text_ReplaceNumber(&run, &pattern, GameText(0x6EBD94), record);
        }
        const Rect frame{x, y + 15, 96, 200};
        Text_DrawWrapped(&run, &frame, &kWhite, g, PictureAt(0x72F314), kTextAbout, false);
        Text_DrawWrapped(&run, &frame, &red, g, PictureAt(0x72EDE4), kTextAbout, false);
    } else if (Between(mode, Mode::SurvivalFirst, Mode::SurvivalLast)) {
        MadeText flags;
        Text_FormatCount(&flags, record, GameText(0x6EC5C8), GameText(0x6EC5B8));
        DrawAbout(g, Letters(&flags), PictureAt(0x72F314), x + 48, y + 48, kWhite);
        DrawAbout(g, Letters(&flags), PictureAt(0x72EDE4), x + 48, y + 48, red);
    }
}
const char* HintFor(ChallengeScreen* screen, Mode mode) {
    App* const app = screen->app;
    if (screen->page == kPuzzles && Between(mode, Mode::VaseFirst, Mode::VaseLast)) return !App_AdventureDone(app) && mode == static_cast<Mode>(54) ? g_needsAdventure : GameText(0x6ED95C);
    if (screen->page == kPuzzles && Between(mode, Mode::ZombiePuzzleFirst, Mode::ZombiePuzzleLast)) return !App_AdventureDone(app) && mode == static_cast<Mode>(64) ? g_needsAdventure : GameText(0x6ED97C);
    if (!App_AdventureDone(app) || App_IsTrial(app)) return g_needsAdventure;
    if (Between(mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast)) return GameText(0x6ED998);
    return screen->page == kSurvival ? GameText(0x6ED9B0) : screen->page == kMiniGames ? GameText(0x6ED9CC) : nullptr;
}
}  // namespace

void ChallengeScreen_LayOutButtons(ChallengeScreen* screen) {
    constexpr Colour kChosen{64, 64, 64, kFull}, kOther{kFull, 240, 0, kFull};
    constexpr int kFirstColour = 0x78;  // of the button's list of colours
    for (int row = 0; row < kRows; ++row) ButtonOf(screen, row)->visible = g_modeRows[row].page == screen->page;
    for (int page = 0; page < 4; ++page) {
        const bool chosen = page == screen->page;
        *FieldAt<Colour*>(screen->pageButtons[page], kFirstColour) = chosen ? kChosen : kOther;
        static_cast<MenuButton*>(screen->pageButtons[page])->disabled = chosen;
    }
}
REPLACE_VOID(0x432460, 4, ChallengeScreen_LayOutButtons, s0)

void ChallengeScreen_DrawButton(ChallengeScreen* screen, Graphics* g, int row) {
    MenuButton* const button = ButtonOf(screen, row);
    if (!button->visible) return;
    const int x = button->x + button->down, y = button->y + button->down;
    if (ChallengeScreen_IsLocked(screen, row) > 1) return Graphics_DrawImage(g, PictureAt(0x72F31C), x, y);
    DrawGamePicture(screen, g, row, button->disabled, x, y);
    const bool pointed = button->over && row != screen->unlocked;
    Graphics_DrawImage(g, PictureAt(pointed ? 0x72F108 : 0x72ECDC), x - 6, y - 2);
    MadeText name;
    Text_Translate(&name, g_modeRows[row].name);
    if ((row == screen->unlocked && screen->unlocking == kStillLocked) || button->disabled) String_AssignLetters(&name, g_unknownName, 27);
    DrawName(screen, g, name, button->disabled, x, y, pointed ? Colour{250, 40, 40, kFull} : Colour{42, 42, 90, kFull});
    const int record = screen->app->player->best[row + 1];
    if (row == screen->unlocked) DrawOpeningLock(screen, g, x, y);
    else if (record > 0) DrawRecord(screen, g, row, record, x, y);
    else if (button->disabled) DrawLock(g, g_lockPicture, x + 24.0, y + 9.0);
}
REPLACE_VOID(0x432650, 12, ChallengeScreen_DrawButton, s0, s1, s2)

void ChallengeScreen_Draw(ChallengeScreen* screen, Graphics* g) {
    Graphics_SetLinearBlend(g, true);
    Graphics_DrawImage(g, PictureAt(0x72F454), 0, 0);
    DrawAbout(g, GameText(screen->page == kSurvival ? 0x6ED8F8 : screen->page == kPuzzles ? 0x6ED904 : 0x6ED914), PictureAt(0x72F2EC), 400, 58, {220, 220, 220, kFull});
    const int page = screen->page, won = App_CountTrophies(screen->app, page), most = page == kSurvival ? 10 : page == kMiniGames ? 20 : page == kPuzzles ? 18 : 0;
    if (most) {
        MadeText trophies;
        {
            MadeText pattern;
            Text_Translate(&pattern, GameText(0x6ED928));
            Text_Format(&trophies, Letters(&pattern), won, most);
        }
        DrawAbout(g, &trophies, PictureAt(0x72ED08), 739, 73, {kFull, 240, 0, kFull});
    }
    Image_DrawScaled(PictureAt(0x72EB78), g, 718, 26, 0.5f, 0.5f);
    for (int row = 0; row < kRows; ++row) ChallengeScreen_DrawButton(screen, g, row);
    ToolTip_Draw(TipOf(screen), g);
}
REPLACE_VOID(0x432EA0, 4, ChallengeScreen_Draw, ecx, s0)

// Why the game under the pointer can not be played yet.
void ChallengeScreen_UpdateToolTip(ChallengeScreen* screen) {
    constexpr int kPointerInside = 0x104, kWindowActive = 0x53E;
    if (FieldAt<bool>(screen->app->keys, kPointerInside) && FieldAt<bool>(screen->app, kWindowActive)) {
        for (int row = 0; row < kRows; ++row) {
            MenuButton* const button = ButtonOf(screen, row);
            const int width = FieldAt<int>(button, 0x48), height = FieldAt<int>(button, 0x4C), x = screen->app->keys->pointerX, y = screen->app->keys->pointerY;
            if (!button->visible || !button->disabled || x < button->x || x > button->x + width || y < button->y || y > button->y + height) continue;
            if (ChallengeScreen_IsLocked(screen, row) > 1) continue;
            TipOf(screen)->x = button->x + width / 2;
            TipOf(screen)->y = button->y;
            if (ChallengeScreen_LockReason(screen, row) <= 0) continue;
            const char* const hint = HintFor(screen, g_modeRows[row].mode);
            if (!hint) continue;
            const OwnText words(hint);
            ToolTip_SetBody(TipOf(screen), &words);
            IsShown(TipOf(screen)) = true;
            return;
        }
    }
    IsShown(TipOf(screen)) = false;
}
REPLACE_VOID(0x433590, 0, ChallengeScreen_UpdateToolTip, ecx)
}  // namespace pvzre
