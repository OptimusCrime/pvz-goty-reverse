// The choice of small games, puzzles and survival: made and ended (re/screens.md).
#include "framework/tables/widget_tables.h"
#include "framework/library.h"
#include "game/screens/make_shared.h"
#include "game/tables/our_screen_tables.h"

namespace pvzre {
int ChallengeScreen_LockReason(ChallengeScreen* screen, int row);
void ChallengeScreen_SelectPage(ChallengeScreen* screen, int page, bool zombies);
bool ChallengeScreen_PagesSwitchable(ChallengeScreen* screen);
namespace {
enum Page { kSurvival, kSmallGames, kHidden, kPuzzles, kPages };
constexpr int kBack = 100, kFirstGame = 200, kFirstPage = 300, kGames = 72;

void* ButtonPart(ChallengeScreen* screen) { return &screen->buttonListener; }
ToolTip*& TipOf(ChallengeScreen* screen) { return screen->toolTip; }
ButtonWidget* NewButton(ChallengeScreen* screen, int id) {
    ButtonWidget* const button = ButtonWidget_Construct(static_cast<ButtonWidget*>(Library_New(sizeof(ButtonWidget))), id, ButtonPart(screen));
    button->hand = true;
    return button;
}
PictureButton* NewBack(ChallengeScreen* screen) {
    OwnText name(GameText(0x6ED890));
    PictureButton* const button = PictureButton_Make(kBack, ButtonPart(screen), &name, nullptr, g_smallButtonGlow, g_smallButton, g_smallButtonGlow);
    button->textDownX = button->textDownY = 1;
    SetTextColours(button, kSlate, kSlate);
    Put(button, 18, 568, 111, 26);
    return button;
}
void NamePage(ButtonWidget* button, int page) {
    if (page == kHidden) return Rename(button, GameText(0x6ED8A0));
    OwnText pattern(GameText(0x6ED8BC));
    MadeText name;
    SetText(button->label, Text_ReplaceNumber(&name, &pattern, GameText(0x6ED8B4), page));
}
void MakePageButton(ChallengeScreen* screen, int page) {
    ButtonWidget* const button = NewButton(screen, kFirstPage + page);
    screen->pageButtons[page] = button;
    NamePage(button, page);
    Dress(button, {g_blank, g_blank, g_blank});
    CallVirtual(button, &ButtonTable::SetFont, g_fontSmall);
    SetTextColours(button, kYellow, Rgb(220, 220, 0));
    Put(button, 100 * (page + 2), 540, 100, 75);
    if (!ChallengeScreen_PagesSwitchable(screen) || page == kSurvival || page == kPuzzles) button->visible = false;
}
// The games stand in rows of five; those of survival are further apart.
void MakeGameButton(ChallengeScreen* screen, int row) {
    ButtonWidget* const button = NewButton(screen, kFirstGame + row);
    screen->games[row] = button;
    button->noFrame = true;
    const ModeRow& game = g_modeRows[row];
    const bool close = IsOneOf(game.page, static_cast<int>(kSmallGames), static_cast<int>(kHidden), static_cast<int>(kPuzzles));
    Put(button, 38 + 155 * game.column, close ? 93 + 119 * game.row : 125 + 145 * game.row, 104, 115);
    if (ChallengeScreen_LockReason(screen, row) == 0) return;
    button->hand = false;
    button->disabled = true;
}
// Something was unlocked since this page was last seen: it is shown.
void ShowUnlocked(ChallengeScreen* screen) {
    Player* const player = screen->app->player;
    const auto show = [&](int& news, bool zombies) {
        ChallengeScreen_SelectPage(screen, screen->page, zombies);
        news = 0;
    };
    if (screen->page == kSurvival && player->newSurvival) show(player->newSurvival, false);
    else if (screen->page == kSmallGames && player->newGame) show(player->newGame, false);
    else if (screen->page == kPuzzles && player->newVases) show(player->newVases, false);
    else if (screen->page == kPuzzles && player->newZombiePuzzles) show(player->newZombiePuzzles, true);
}
}  // namespace

void* ChallengeScreen_Construct(void* place, App* app, int page) {
    ChallengeScreen* const screen = static_cast<ChallengeScreen*>(place);
    Widget_Construct(AsWidget(screen));
    SetScreenTables(screen, kChallengeTable, kChallengeButtonsTable);
    screen->shakeX = screen->shakeY = 0;
    screen->page = page;
    screen->app = app;
    AsWidget(screen)->cutsToSize = false;
    screen->everything = false;
    screen->unlocking = screen->unlockTime = 0;
    screen->unlocked = -1;
    LoadPictures(GameText(0x6EB640));
    screen->back = NewBack(screen);
    for (int i = 0; i < kPages; ++i) MakePageButton(screen, i);
    for (int row = 0; row < kGames; ++row) MakeGameButton(screen, row);
    ToolTip* const tip = TipOf(screen) = NewToolTip();
    tip->centredOnX = true;
    tip->shown = false;
    ChallengeScreen_LayOutButtons(screen);
    if (app->mode != Mode::Advert || app->state != AppState::Intro) PlayUnlessOn(app->music, Tune::Choosing);
    ShowUnlocked(screen);
    return screen;
}
REPLACE(0x431870, 12, ChallengeScreen_Construct, s0, s1, s2)

void ChallengeScreen_Destruct(ChallengeScreen* screen) {
    SetScreenTables(screen, kChallengeTable, kChallengeButtonsTable);
    Delete(screen->back);
    for (void* game : screen->games) Delete(game);
    for (ButtonWidget* page : screen->pageButtons) Delete(page);
    DeleteToolTip(TipOf(screen));
    Widget_Destruct(AsWidget(screen));
}
REPLACE_VOID(0x432020, 0, ChallengeScreen_Destruct, ecx)

ChallengeScreen* ChallengeScreen_Delete(ChallengeScreen* screen, int how) { return EndAndFree(screen, how, ChallengeScreen_Destruct); }
REPLACE(0x432000, 4, ChallengeScreen_Delete, ecx, s0)
}  // namespace pvzre
