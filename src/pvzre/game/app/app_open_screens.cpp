// Opening the program's screens and dialogs, and what follows a level (re/app_life.md, re/screens.md, re/dialogs.md).
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/app/app_originals.h"
#include "game/screens/menu_shared.h"
#include "game/screens/credits_shared.h"

namespace pvzre {
bool App_AdventureDone(App* app);
int App_CountTrophies(App* app, int page);
bool App_IsPuzzle(App* app);
bool App_IsVasePuzzle(App* app);
bool App_ModeWon(App* app, Mode mode);
void App_CloseMainMenu(App* app);
void App_CloseSeedChooser(App* app);
void App_NewLevel(App* app);
void App_RemoveBoard(App* app);
void Music_Pause(Music* music, bool pause);
void Sound_PauseAll(SoundVoices* sounds, bool pause);

namespace {
constexpr int kWindowWidth = 800, kWindowHeight = 600, kMenuWidth = 2400, kMenuHeight = 3000;
constexpr Mode kThirdVases = static_cast<Mode>(53), kThirdZombiePuzzle = static_cast<Mode>(63);
enum Dialogs { kOptions = 2, kAlmanac = 3, kStore = 4, kUser = 29, kContinue = 37, kRestart = 39 };

void PlaceWidget(void* widget, int x, int y, int width, int height) { CallVirtual(widget, &WidgetTable::Resize, x, y, width, height); }
void PutBehind(App* app, void* widget) { CallVirtual(app->windows, &ContainerTable::BringToBack, widget); }
void FillWindow(App* app, void* screen) { PlaceWidget(screen, 0, 0, app->width, app->height); }
void AddDialog(App* app, int number, void* dialog) { CallVirtual(app, &ProgramTable::AddDialogWithId, number, dialog); }
void PlaceInMiddle(void* dialog, int width, int height) { PlaceWidget(dialog, (kWindowWidth - width) / 2, (kWindowHeight - height) / 2, width, height); }
void PlaceInMiddle(void* dialog) { const Rect& place = static_cast<Widget*>(dialog)->place; PlaceInMiddle(dialog, place.width, place.height); }
void CloseTitle(App* app) {
    TakeFromWindow(app, app->title);
    DeleteLater(app, app->title);
    app->title = nullptr;
}
// The level from its beginning: what is saved of it goes.
void StartFromBeginning(App* app) {
    MadeText name;
    App_EraseFile(app, App_SavedLevelName(&name, app->player->number, app->mode));
    App_NewLevel(app);
}
}  // namespace

void GameApp_ShowMainMenu(App* app) {
    App_RemoveBoard(app);
    if (app->mainMenu) {
        TakeFromWindow(app, app->mainMenu);
        DeleteLater(app, app->mainMenu);
    }
    app->state = AppState::Menu;
    app->mainMenu = static_cast<MainMenu*>(MainMenu_Construct(Library_New(sizeof(MainMenu)), app));
    PlaceWidget(app->mainMenu, 0, 0, kMenuWidth, kMenuHeight);
    AddToWindow(app, app->mainMenu);
    PutBehind(app, app->mainMenu);
    GiveFocus(app, app->mainMenu);
}
REPLACE_VOID(0x454630, 0, GameApp_ShowMainMenu, ecx)

void GameApp_ShowBoard(App* app) {
    App_RemoveBoard(app);
    app->board = Board_Construct(Library_New(sizeof(Board)), app);
    FillWindow(app, app->board);
    AddToWindow(app, app->board);
    PutBehind(app, app->board);
    GiveFocus(app, app->board);
}
REPLACE_VOID(0x454260, 0, GameApp_ShowBoard, ecx)

void GameApp_ShowSeedChooser(App* app) {
    app->seedChooser = SeedChooser_Construct(Library_New(sizeof(SeedChooser)));
    FillWindow(app, app->seedChooser);
    AddToWindow(app, app->seedChooser);
    PutBehind(app, app->seedChooser);
}
REPLACE_VOID(0x454B00, 0, GameApp_ShowSeedChooser, esi)

void GameApp_ShowAwardScreen(App* app, int kind, bool achievements) {
    app->state = AppState::Award;
    app->awardScreen = static_cast<AwardScreen*>(AwardScreen_Construct(Library_New(sizeof(AwardScreen)), app, kind, achievements));
    FillWindow(app, app->awardScreen);
    AddToWindow(app, app->awardScreen);
    PutBehind(app, app->awardScreen);
    GiveFocus(app, app->awardScreen);
}
REPLACE_VOID(0x454760, 8, GameApp_ShowAwardScreen, esi, s0, s1)

void GameApp_ShowCreditScreen(App* app) {
    app->state = AppState::Credits;
    app->credits = static_cast<CreditScreen*>(CreditScreen_Construct(Library_New(sizeof(CreditScreen)), app));
    FillWindow(app, app->credits);
    AddToWindow(app, app->credits);
    PutBehind(app, app->credits);
    GiveFocus(app, app->credits);
}
REPLACE_VOID(0x454870, 0, GameApp_ShowCreditScreen, esi)

void GameApp_ShowChallengeScreen(App* app, int page) {
    app->state = AppState::GameChoice;
    app->challengeScreen = static_cast<ChallengeScreen*>(ChallengeScreen_Construct(Library_New(sizeof(ChallengeScreen)), app, page));
    FillWindow(app, app->challengeScreen);
    AddToWindow(app, app->challengeScreen);
    PutBehind(app, app->challengeScreen);
    GiveFocus(app, app->challengeScreen);
}
REPLACE_VOID(0x454970, 4, GameApp_ShowChallengeScreen, esi, s0)

// Opened at a zombie's card, or with none (-1) at the first page.
AlmanacScreen* GameApp_ShowAlmanacScreen(App* app, ZombieKind zombie) {
    AlmanacScreen* const almanac = AlmanacScreen_Construct(Library_New(sizeof(AlmanacScreen)), app);
    AddDialog(app, kAlmanac, almanac);
    GiveFocus(app, almanac);
    if (zombie != kNoZombie) {
        almanac->zombie = zombie;
        Almanac_MakePictures(almanac, 2);
    }
    return almanac;
}
REPLACE(0x454EC0, 0, GameApp_ShowAlmanacScreen, edi, ebx)

StoreScreen* GameApp_ShowStoreScreen(App* app) {
    StoreScreen* const store = StoreScreen_Construct(Library_New(sizeof(StoreScreen)), app);
    AddDialog(app, kStore, store);
    GiveFocus(app, store);
    return store;
}
REPLACE(0x454A80, 0, GameApp_ShowStoreScreen, edi)

void GameApp_ShowOptionsDialog(App* app, bool fromMenu) {
    void* const options = OptionsDialog_Construct(Library_New(sizeof(OptionsDialog)), app, fromMenu);
    PlaceInMiddle(options, WidthOf(static_cast<Picture*>(g_optionsPicture)), HeightOf(static_cast<Picture*>(g_optionsPicture)));
    AddDialog(app, kOptions, options);
    GiveFocus(app, options);
}
REPLACE_VOID(0x454E10, 4, GameApp_ShowOptionsDialog, edi, s0)

void GameApp_ShowContinueDialog(App* app) {
    void* const dialog = ContinueDialog_Construct(Library_New(sizeof(ContinueDialog)), app);
    PlaceInMiddle(dialog);
    AddDialog(app, kContinue, dialog);
}
REPLACE_VOID(0x455040, 0, GameApp_ShowContinueDialog, ebx)

void GameApp_ShowUserDialog(App* app) {
    CloseDialog(app, kUser);
    void* const dialog = UserDialog_Construct(Library_New(sizeof(UserDialog)), app);
    PlaceInMiddle(dialog);
    AddDialog(app, kUser, dialog);
    GiveFocus(app, dialog);
}
REPLACE_VOID(0x4558F0, 0, GameApp_ShowUserDialog, edi)

void* GameApp_NewDialog(App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) {
    void* const dialog = BaseDialog_Construct(Library_New(sizeof(BaseDialog)), app, number, modal, heading, words, foot, buttons);
    PlaceInMiddle(dialog);
    return dialog;
}
REPLACE(0x456650, 24, GameApp_NewDialog, ecx, s0, s1, s2, s3, s4, s5)

// Whether a dialog stops the game under it. Not a few single ones, nor any in the garden and at the tree.
bool App_DialogHoldsBoard(App* app) {
    if (app->dialogRing.count == 0) return false;
    if (app->dialogRing.count == 1 && IsOneOf(app->dialogRing.end->next->value->id, 28, 50, 49)) return false;
    return !app->board || !IsOneOf(app->mode, Mode::Garden, Mode::Tree);
}
REPLACE(0x4567C0, 0, App_DialogHoldsBoard, ebx)

void GameApp_DialogAdded(App* app) {
    Board* const board = app->board;
    if (!board || !App_DialogHoldsBoard(app) || board->paused) return;
    App* const program = board->app;
    board->paused = true;
    if (program->player->money > 0) board->moneyShown = 1000;
    if (program->state == AppState::Intro) return;
    Sound_PauseAll(program->sounds, true);
    Music_Pause(board->app->music, true);
}
REPLACE_VOID(0x456850, 0, GameApp_DialogAdded, ecx)

bool GameApp_CloseDialog(App* app, int number) {
    if (!App_FrameworkCloseDialog(app, number)) return false;
    if (static_cast<int>(app->dialogs.count) == 0) {  // no other one waits for an answer
        if (app->board) GiveFocus(app, app->board);
        else if (app->mainMenu) GiveFocus(app, app->mainMenu);
    }
    if (app->board && !App_DialogHoldsBoard(app)) Board_PauseSet(app->board, false);
    return true;
}
REPLACE(0x4568D0, 4, GameApp_CloseDialog, ecx, s0)

Text* App_SavedLevelName(Text* result, int player, Mode mode) {
    MadeText file, folder;
    Text_Format(&file, g_nameOfLevelFile, player, static_cast<int>(mode));
    AppData_GetFolder(&folder);
    String_ConcatText(result, &folder, &file);
    return result;
}
REPLACE(0x45C970, 0, App_SavedLevelName, edx, ecx, s0)

bool App_HasSavedLevel(App* app) {
    MadeText name;
    return App_FileExists(app, App_SavedLevelName(&name, app->player->number, Mode::Adventure));
}
REPLACE(0x454370, 0, App_HasSavedLevel, esi)

void App_StartMode(App* app, Mode mode, bool looksForSaved) {
    app->mode = mode;
    if (looksForSaved && App_StartLevelOrLoad(app)) return;
    StartFromBeginning(app);
}
REPLACE_VOID(0x4541D0, 8, App_StartMode, esi, s0, s1)

void App_RestartLevel(App* app) {
    app->yetiMet = app->board->yetiSeen;
    CloseDialog(app, kContinue);
    CloseDialog(app, kRestart);
    App_RemoveBoard(app);
    StartFromBeginning(app);
}
REPLACE_VOID(0x4565A0, 0, App_RestartLevel, ecx)

void App_LeaveTitle(App* app) {
    CloseTitle(app);
    {
        const OwnText name(g_titlePicture);
        Resources_DeletePicture(app->resources, &name);
    }
    GameApp_ShowMainMenu(app);
}
REPLACE_VOID(0x457F20, 0, App_LeaveTitle, ecx)

void App_LeaveTitleToMode(App* app, Mode mode) {
    if (app->ended) return;
    CloseTitle(app);
    App_StartMode(app, mode, false);
}
REPLACE_VOID(0x457ED0, 4, App_LeaveTitleToMode, eax, s0)

void GameApp_CommandLineArgument(App* app, Text* name, Text* value) { App_FrameworkArgument(app, name, value); }
REPLACE_VOID(0x4573B0, 8, GameApp_CommandLineArgument, ecx, s0, s1)

// Notes a finished level or game in the player's record. True if this one was won for the first time.
bool App_AfterLevelDone(App* app) {
    const Mode mode = app->mode;
    Player* const player = app->player;
    int& best = player->best[static_cast<int>(mode)];
    bool first = false;
    if (mode == Mode::Adventure) {
        const int level = app->board->level;
        if (level == 50) {
            player->level = 1;
            if (++player->finished == 1) player->finishedOnce = 1;
        } else player->level = level + 1;
        if (!HasFinished(player) && level == 34) player->storeOpensOnce = 1;
    } else if (Between(mode, Mode::SurvivalFirst, Mode::SurvivalLast)) {
        if (Board_SurvivalGoalReached(app->board)) {
            first = !App_ModeWon(app, mode);
            Survival_SaveRecord(app->board);
            if (first && HasFinished(player) && !IsOneOf(App_CountTrophies(app, 0), 8, 9)) player->newSurvival = 1;
        }
    } else if (Between(mode, Mode::VaseFirst, Mode::VaseLast) || Between(mode, Mode::ZombiePuzzleFirst, Mode::ZombiePuzzleLast)) {
        first = !App_ModeWon(app, mode);
        ++best;
        if (!HasFinished(player) && (mode == kThirdVases || mode == kThirdZombiePuzzle)) first = false;  // the next ones stay locked
        else if (first) (App_IsVasePuzzle(app) ? player->newVases : player->newZombiePuzzles) = 1;
    } else {
        first = !App_ModeWon(app, mode);
        ++best;
        if (first && HasFinished(player) && App_CountTrophies(app, 1) <= 17) player->newGame = 1;
    }
    if (app->player) Player_Save(app->player);
    return first;
}
REPLACE(0x4573E0, 0, App_AfterLevelDone, eax)

// Goes from a finished level to the next screen: an award, the list of games, the next round or the next level.
void App_CheckLevelDone(App* app) {
    Board* const board = app->board;
    if (!board || !board->finished) return;
    const bool achievement = Board_CheckAchievements(board), first = App_AfterLevelDone(app);
    enum { kWon = 0, kCredits = 1, kOnlyAchievement = 3 };
    if (app->mode == Mode::Adventure) {
        const int level = app->board->level;
        App_RemoveBoard(app);
        if ((app->mode == Mode::Adventure && !HasFinished(app->player) && level < 50)) GameApp_ShowAwardScreen(app, kWon, achievement);
        else if (level == 50) GameApp_ShowAwardScreen(app, app->player->finished == 1 ? kWon : kCredits, achievement);
        else if (IsOneOf(level, 9, 19, 29, 39, 49)) GameApp_ShowAwardScreen(app, kWon, achievement);
        else if (achievement) GameApp_ShowAwardScreen(app, kOnlyAchievement, true);
        else App_StartMode(app, Mode::Adventure, false);
        return;
    }
    if (Between(app->mode, Mode::SurvivalFirst, Mode::SurvivalLast)) {
        if (!Board_SurvivalGoalReached(app->board)) {
            ++app->board->challenge->rounds;
            App_CloseSeedChooser(app);
            Board_NextRound(app->board);
            return;
        }
        App_RemoveBoard(app);
        if (first && App_AdventureDone(app)) GameApp_ShowAwardScreen(app, kWon, achievement);
        else GameApp_ShowChallengeScreen(app, 0);
        return;
    }
    if (App_IsPuzzle(app)) {
        App_RemoveBoard(app);
        if (first) GameApp_ShowAwardScreen(app, kWon, achievement);
        else GameApp_ShowChallengeScreen(app, 3);
        return;
    }
    App_RemoveBoard(app);
    if (first && App_AdventureDone(app)) GameApp_ShowAwardScreen(app, kWon, achievement);
    else if (achievement) GameApp_ShowAwardScreen(app, kOnlyAchievement, achievement);
    else GameApp_ShowChallengeScreen(app, 1);
}
REPLACE_VOID(0x4575C0, 0, App_CheckLevelDone, eax)
}  // namespace pvzre
