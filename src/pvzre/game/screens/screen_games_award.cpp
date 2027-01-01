// The choice of survival, small games and puzzles, and the screen with an award (re/screens.md, re/screens_detail.md).
#include "framework/tables/widget_tables.h"
#include "game/app/app_originals.h"

namespace pvzre {
bool App_AdventureDone(App* app);
void App_CloseAwardScreen(App* app);
void App_CloseChallengeScreen(App* app);
int App_CountTrophies(App* app, int page);
bool App_IsPuzzle(App* app);
bool App_IsSpecialMode(App* app);
void App_LeaveToMenu(App* app);
void App_PlaySoundGroup(App* app, int kind);
bool App_ModeWon(App* app, Mode mode);
void StoreScreen_StartWithLine(StoreScreen* store, int line);

namespace {
enum Page { kSurvival = 0, kGames = 1, kHidden = 2, kPuzzles = 3 };
constexpr int kNotLocked = 0, kNextOne = 1, kLater = 2;  // 3 and more: so many are still to be won
constexpr int kGamesOnPage = 5, kOpenAtFirst = 3, kSurvivalForEndless = 10, kFirstGameButton = 200, kFirstPageButton = 300, kBackButton = 100;
constexpr Mode kFourthVases = static_cast<Mode>(54), kOffered = static_cast<Mode>(35);  // the one the advert offers
int Lock(bool is, bool next) { return !is ? kNotLocked : next ? kNextOne : kLater; }
bool IsVase(Mode mode) { return Between(mode, Mode::VaseFirst, Mode::VaseLast); }
bool IsZombiePuzzle(Mode mode) { return Between(mode, Mode::ZombiePuzzleFirst, Mode::ZombiePuzzleLast); }
// Puzzles come one after the other; from the fourth on only after the adventure.
int PuzzleLock(App* app, Mode mode, Mode first, bool (*belongs)(Mode)) {
    int won = 0;
    for (const ModeRow& row : g_modeRows) if (belongs(row.mode) && App_ModeWon(app, row.mode)) ++won;
    const int place = static_cast<int>(mode) - static_cast<int>(first);
    if (place >= kOpenAtFirst && !HasFinished(app->player) && won >= kOpenAtFirst) return place == kOpenAtFirst ? kNextOne : kLater;
    const int missing = place - won;
    return missing <= 0 ? kNotLocked : missing < 9 ? missing : 9;
}
bool Clicked(const Button* button) { return button->pointed && !button->disabled && !button->hidden; }
void HideButton(Button* button, bool hidden) { button->hidden = hidden; button->disabled = hidden; }
}  // namespace

// Why a game can not be played yet, 0 if it can.
int ChallengeScreen_LockReason(ChallengeScreen* screen, int row) {
    App* const app = screen->app;
    const ModeRow& game = g_modeRows[row];
    if (app->mode == Mode::Advert && app->state == AppState::Intro) return game.mode == kOffered;
    if (App_IsTrial(app)) {
        if (game.page == kPuzzles && game.mode >= kFourthVases) return Lock(true, game.mode == kFourthVases);
        if (game.page == kGames && game.mode >= Mode::Rain) return Lock(true, game.mode == Mode::Rain);
        if (game.page == kSurvival && static_cast<int>(game.mode) >= 4) return Lock(true, static_cast<int>(game.mode) == 4);
    }
    if (game.page == kPuzzles && IsVase(game.mode)) return PuzzleLock(app, game.mode, Mode::VaseFirst, IsVase);
    if (game.page == kPuzzles && IsZombiePuzzle(game.mode)) return PuzzleLock(app, game.mode, Mode::ZombiePuzzleFirst, IsZombiePuzzle);
    const int place = game.row * kGamesOnPage + game.column;
    if ((game.page == kGames || game.page == kSurvival) && !HasFinished(app->player)) return Lock(place >= kOpenAtFirst, place == kOpenAtFirst);
    const int won = App_CountTrophies(app, game.page);
    if (game.page == kHidden) return kNotLocked;
    if (Between(game.mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast)) return kSurvivalForEndless - won;
    return place < won + kOpenAtFirst ? kNotLocked : place - (won + kOpenAtFirst) + 1;
}
REPLACE(0x4321B0, 0, ChallengeScreen_LockReason, ecx, eax)

int ChallengeScreen_IsLocked(ChallengeScreen* screen, int row) {
    App* const app = screen->app;
    int reason = ChallengeScreen_LockReason(screen, row);
    if (Between(g_modeRows[row].mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast) && reason <= 3 && App_CountTrophies(app, 0) < kSurvivalForEndless && HasFinished(app->player) && !App_IsTrial(app)) reason = kNextOne;
    return screen->everything ? kNotLocked : reason;
}
REPLACE(0x4325E0, 0, ChallengeScreen_IsLocked, edi, eax)

// Finds the last open game of a page, which is shown while it is unlocked.
void ChallengeScreen_SelectPage(ChallengeScreen* screen, int page, bool zombies) {
    screen->unlocking = 1;
    screen->unlockTime = 100;
    screen->unlocked = 0;
    for (int row = 0; row < 72; ++row) {
        const ModeRow& game = g_modeRows[row];
        if (game.page != page || (page == kPuzzles && !(zombies ? IsZombiePuzzle(game.mode) : IsVase(game.mode)))) continue;
        if (ChallengeScreen_IsLocked(screen, row) <= 0) screen->unlocked = row;
    }
}
REPLACE_VOID(0x432140, 4, ChallengeScreen_SelectPage, eax, ebx, s0)

bool ChallengeScreen_PagesSwitchable(ChallengeScreen* screen) { return screen->app->developer && screen->page != kSurvival && screen->page != kPuzzles; }
REPLACE(0x432430, 0, ChallengeScreen_PagesSwitchable, eax)

void ChallengeScreen_ButtonPress(ChallengeButtons* buttons, int button) {
    static_cast<void>(button);
    PlaySample(reinterpret_cast<ChallengeScreen*>(reinterpret_cast<char*>(buttons) - offsetof(ChallengeScreen, buttonListener))->app, g_soundTap3);
}
REPLACE_VOID(0x4334D0, 4, ChallengeScreen_ButtonPress, ecx, s0)

void ChallengeScreen_ButtonReleased(ChallengeButtons* buttons, int button) {
    ChallengeScreen* const screen = reinterpret_cast<ChallengeScreen*>(reinterpret_cast<char*>(buttons) - offsetof(ChallengeScreen, buttonListener));
    App* const app = screen->app;
    if (button == kBackButton) {
        App_CloseChallengeScreen(app);
        App_LeaveToMenu(app);
    }
    const int game = button - kFirstGameButton, page = button - kFirstPageButton;
    if (game >= 0 && game < 72) {
        App_CloseChallengeScreen(app);
        App_StartMode(app, static_cast<Mode>(game + 1), true);
    }
    if (page >= 0 && page < 4) {
        screen->page = page;
        ChallengeScreen_LayOutButtons(screen);
    }
}
REPLACE_VOID(0x4334F0, 4, ChallengeScreen_ButtonReleased, ecx, s0)

// The game just unlocked trembles, then opens.
void ChallengeScreen_Update(ChallengeScreen* screen) {
    enum { kTrembles = 1, kOpens = 2 };
    Widget_Update(screen);
    ChallengeScreen_UpdateToolTip(screen);
    if (screen->unlockTime > 0) --screen->unlockTime;
    if (screen->unlocking == kTrembles) {
        if (screen->unlockTime == 0) {
            App_PlaySoundGroup(screen->app, 86);
            screen->shakeX = screen->shakeY = 0;
            screen->unlocking = kOpens;
            screen->unlockTime = 50;
        } else {
            screen->shakeX = RandomFloatBelow(4) - 2;
            screen->shakeY = RandomFloatBelow(4) - 2;
        }
    } else if (screen->unlocking == kOpens && screen->unlockTime == 0) {
        screen->unlocking = 0;
        screen->unlockTime = 0;
        screen->unlocked = -1;
    }
    CallVirtual(screen, &ContainerTable::MarkDirty);  // to be drawn
}
REPLACE_VOID(0x4332C0, 0, ChallengeScreen_Update, ecx)

void ChallengeScreen_Added(ChallengeScreen* screen, void* manager) {
    WidgetContainer_AddedToManager(AsWidget(screen), AsManager(manager));
    CallVirtual(screen, &ContainerTable::AddWidget, screen->back);
    for (void* const button : screen->games) CallVirtual(screen, &ContainerTable::AddWidget, button);
    for (ButtonWidget* const button : screen->pageButtons) CallVirtual(screen, &ContainerTable::AddWidget, button);
}
REPLACE_VOID(0x4333F0, 4, ChallengeScreen_Added, ecx, s0)

void ChallengeScreen_Removed(ChallengeScreen* screen, void* manager) {
    WidgetContainer_RemovedFromManager(AsWidget(screen), AsManager(manager));
    CallVirtual(screen, &ContainerTable::RemoveWidget, screen->back);
    for (void* const button : screen->games) CallVirtual(screen, &ContainerTable::RemoveWidget, button);
    for (ButtonWidget* const button : screen->pageButtons) CallVirtual(screen, &ContainerTable::RemoveWidget, button);
}
REPLACE_VOID(0x433460, 4, ChallengeScreen_Removed, ecx, s0)

bool AwardScreen_IsNote(AwardScreen* screen) {
    if (IsOneOf(screen->kind, 1, 2)) return true;
    return screen->app->mode == Mode::Adventure && IsOneOf(screen->app->player->level, 10, 20, 30, 40, 50);
}
REPLACE(0x408570, 0, AwardScreen_IsNote, ecx)

void AwardScreen_Resize(AwardScreen* screen, int x, int y, int width, int height) { Widget_Resize(AsWidget(screen), x, y, width, height); }
REPLACE_VOID(0x4085C0, 16, AwardScreen_Resize, ecx, s0, s1, s2, s3)

// To the screen that follows; after some levels first the almanac or the shop.
void AwardScreen_Leave(AwardScreen* screen) {
    App* const app = screen->app;
    enum { kStoreOpen = 4, kCredits = 1, kMenu = 2 };
    if (OpenDialog(app, kStoreOpen)) return;
    const auto toGames = [&](int page) { App_CloseAwardScreen(app); GameApp_ShowChallengeScreen(app, page); };
    const auto toMenu = [&] { App_CloseAwardScreen(app); GameApp_ShowMainMenu(app); };
    const auto shop = [&](int line) {
        StoreScreen* const store = GameApp_ShowStoreScreen(app);
        StoreScreen_StartWithLine(store, line);
        ShowDialog(store);
        return store;
    };
    if (screen->kind == kCredits) { App_CloseAwardScreen(app); GameApp_ShowCreditScreen(app); return; }
    if (screen->kind == kMenu) return toMenu();
    if (Between(app->mode, Mode::SurvivalFirst, Mode::SurvivalLast)) return toGames(kSurvival);
    if (App_IsPuzzle(app)) return toGames(kPuzzles);
    if (App_IsSpecialMode(app)) return toGames(kGames);
    switch (app->player->level) {
        case 1:
            if (!App_AdventureDone(app)) break;
            App_CloseAwardScreen(app);
            GameApp_ShowAwardScreen(app, kCredits, false);
            return;
        case 15: ShowDialog(GameApp_ShowAlmanacScreen(app, kNoZombie)); break;
        case 25:
            if (shop(301)->leaves) return toMenu();
            if (!App_IsTrial(app)) break;
            App_CloseAwardScreen(app);
            App_StartMode(app, Mode::Advert, false);
            if (app->player->storeKnown == 0) {
                app->board->menuButton->hidden = true;
                app->player->storeKnown = 1;
            }
            return;
        case 35: shop(601); break;
        case 42: shop(3100); break;
        case 45:
            App_CloseAwardScreen(app);
            App_StartMode(app, Mode::Garden, false);
            ZenGarden_StartLesson(app->garden);
            return;
        default: break;
    }
    App_CloseAwardScreen(app);
    App_StartMode(app, Mode::Adventure, false);
}
REPLACE_VOID(0x40A310, 4, AwardScreen_Leave, s0)

void AwardScreen_KeyChar(AwardScreen* screen, int letter) { if (IsOneOf(static_cast<char>(letter), ' ', '\r', '\x1B')) AwardScreen_Leave(screen); }
REPLACE_VOID(0x40A1C0, 4, AwardScreen_KeyChar, ecx, s0)

// From the achievements to the award itself.
void AwardScreen_NextPage(AwardScreen* screen) {
    App* const app = screen->app;
    if (screen->kind == 3) {  // there was only an achievement
        App_CloseAwardScreen(app);
        App_StartMode(app, Mode::Adventure, false);
        return;
    }
    CallVirtual(screen, &WidgetTable::Resize, 0, 0, app->width, app->height);
    HideButton(screen->start, !screen->hasStart);
    HideButton(screen->menu, !screen->hasMenu);
    HideButton(screen->next, true);
    screen->showsAchievements = false;
    if (app->mode == Mode::Adventure && app->player->level == 1 && HasFinished(app->player)) {
        App_CloseAwardScreen(app);
        GameApp_ShowAwardScreen(app, 1, false);
    }
}
REPLACE_VOID(0x40A1E0, 0, AwardScreen_NextPage, edi)

void AwardScreen_MouseDown(AwardScreen* screen, int x, int y, int clicks) {
    static_cast<void>(x);
    static_cast<void>(y);
    if (clicks != 1) return;
    for (Button* const button : {screen->start, screen->menu, screen->next}) Button_UpdateMouse(button);
    if (Clicked(screen->start)) PlaySample(screen->app, g_soundTap);
    if (Clicked(screen->menu)) PlaySample(screen->app, g_soundTap);
}
REPLACE_VOID(0x40A580, 12, AwardScreen_MouseDown, ecx, s0, s1, s2)

void AwardScreen_MouseUp(AwardScreen* screen, int x, int y, int clicks) {
    static_cast<void>(x);
    static_cast<void>(y);
    if (clicks != 1) return;
    if (Clicked(screen->start)) AwardScreen_Leave(screen);
    if (Clicked(screen->next)) AwardScreen_NextPage(screen);
    if (!Clicked(screen->menu)) return;
    App_CloseAwardScreen(screen->app);
    GameApp_ShowMainMenu(screen->app);
}
REPLACE_VOID(0x40A620, 12, AwardScreen_MouseUp, ecx, s0, s1, s2)
}  // namespace pvzre
