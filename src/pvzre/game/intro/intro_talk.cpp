// Clicks and keys while a level is introduced: the neighbour's next line and what some of his lines set off (re/credits_and_board_details.md).
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "game/intro/intro_shared.h"

namespace pvzre {
bool App_SaveNow(App* app);
bool App_IsFinalBoss(App* app);
void App_CloseCredits(App* app);
void App_LeaveToMenu(App* app);
bool Board_PlantsAreChosen(Board* board);
void Tutorial_SetState(Board* board, Lesson state);
void Challenge_FillWithWallnuts(Challenge* challenge);
bool CrazyDave_NextLine(App* app);
void CrazyDave_Leave(App* app);
void CrazyDave_Say(App* app, int line);
void CrazyDave_StopSounds(App* app);
void Intro_Finish(Intro* intro);
void Intro_GraveEffects(Intro* intro);
bool Intro_SkipsStreet(Intro* intro);
void Music_Pause(Music* music, bool pause);
void Music_PlayIfOther(Music* music, int tune);
void SeedBank_Refresh(Bank* bank);

namespace {
constexpr int kNoLine = -1, kDaveFade = 50, kMostMoney = 99999, kSlot = 21, kYes = 1000, kNo = 1001;
constexpr int kLineShovel = 2406, kLineTreeFood = 3200, kLineNuts = 107, kLineNutsHere = 2407, kLineRedLine = 405, kLineRedLineLater = 2411, kLineGraves = 406;
constexpr int kLineSeventh = 1503, kLineEighth = 1553, kFullTreeFood = 1005, kTuneChoice = 6, kTuneGarden = 8, kAdvertAfter = 3316;
enum { kEnter = 13, kEscape = 27, kSpace = 32 };

bool NeighbourMayTalk(const Intro* intro) { return intro->extraTime > 0 && intro->time < intro->extraTime + g_introPause; }

// He has a further place in the bank to sell.
void OfferSlot(Intro* intro) {
    App* const app = intro->app;
    Board* const board = intro->board;
    const int price = PriceOfNextSlot();
    MadeText words, money;
    const int have = app->player->bought[wares::kSlot] + 6;
    {
        const OwnText pattern(g_askSlot);
        Text_ReplaceNumber(&words, &pattern, g_wordSlots, have + 1);
    }
    Text_FormatMoney(&money, price);
    void* dialog;
    {
        const OwnText nothing(g_textNothing);
        dialog = CallVirtual(app, &ProgramTable::ShowDialogText, 50, true, &money, &words, &nothing, 1);
    }
    static_cast<Widget*>(dialog)->place.x += 120;
    static_cast<Widget*>(dialog)->place.y += 130;
    board->moneyShown = 100;
    const bool taken = CallVirtual(dialog, &DialogTable::WaitForResult, true) == kYes;
    if (taken) {
        int& left = app->player->money;
        left -= price;
        if (left > kMostMoney) left = kMostMoney;
        else if (left < 0) left = 0;
        ++app->player->bought[wares::kSlot];
        App_SaveNow(app);
        SeedBank_Refresh(board->bank);
    } else ++app->player->slotRefusals;
    if (app->neighbourLine == kLineSeventh) CrazyDave_Say(app, taken ? 1510 : 1520);
    else if (app->neighbourLine == kLineEighth) CrazyDave_Say(app, taken ? 1560 : 1570);
}

// He has said everything.
void NeighbourGoes(Intro* intro, bool skipping) {
    App* const app = intro->app;
    CrazyDave_Leave(app);
    if (App_IsFinalBoss(app) && app->mode == Mode::Adventure) {
        Reanim_PlayAndStart(&app->effects->animations->block[app->neighbourAnimation & 0xFFFF], g_partDaveTaken, 3, 0, 18);
        FadeMusic(app, kDaveFade);
        if (!skipping) PlaySample(app, g_soundBossTakesNeighbour);
    } else if (app->mode == Mode::Tree) Music_PlayIfOther(app->music, kTuneGarden);
    else if (Board_PlantsAreChosen(intro->board)) Music_PlayIfOther(app->music, kTuneChoice);
    else if (Intro_SkipsStreet(intro)) FadeMusic(app, kDaveFade);
}
}  // namespace

// He goes on to his next line. When the introduction is skipped, nothing is asked or taught.
void Intro_Finished(Intro* intro, bool skipping) {
    App* const app = intro->app;
    Board* const board = intro->board;
    if (app->mode == Mode::Advert || app->neighbourLine == kNoLine) return;
    if (app->neighbourLine == kLineShovel && !skipping) {
        Tutorial_SetState(board, Lesson::TakeShovel);
        CrazyDave_Leave(app);
        return;
    }
    if (app->neighbourLine == kLineTreeFood) {
        app->player->treeFood = kFullTreeFood;
        board->menuButton->hidden = false;
        board->startButton->hidden = false;
    }
    if (!CrazyDave_NextLine(app)) {
        NeighbourGoes(intro, skipping);
        return;
    }
    const auto says = [&](int one, int other) { return app->neighbourLine == one || app->neighbourLine == other; };
    if (says(kLineNuts, kLineNutsHere)) Challenge_FillWithWallnuts(board->challenge);
    if (says(kLineRedLine, kLineRedLineLater)) board->challenge->redLine = true;
    if (says(kLineSeventh, kLineEighth) && !skipping) OfferSlot(intro);
    if (app->neighbourLine == kLineGraves) {
        board->gravesRise = true;
        Intro_GraveEffects(intro);
    }
}
REPLACE_VOID(0x440ED0, 8, Intro_Finished, s0, s1)

void Intro_MouseDown(Intro* intro) {
    App* const app = intro->app;
    if (app->developer && app->mode == Mode::Advert) {
        if (intro->number38 > 1) intro->number38 = 1;
    } else if (app->state == AppState::Intro && NeighbourMayTalk(intro)) Intro_Finished(intro, false);
    else if (app->developer) Intro_Finish(intro);
}
REPLACE_VOID(0x441370, 4, Intro_MouseDown, s0)

void Intro_KeyDown(Intro* intro, int key) {
    App* const app = intro->app;
    const bool goesOn = key == kSpace || key == kEnter;
    if (app->mode == Mode::Advert) {
        if (app->developer && key == kEscape) {
            intro->advertLine = kAdvertAfter;
            intro->number38 = 1;
            return;
        }
        if (!goesOn && key != kEscape) return;
        CrazyDave_StopSounds(app);
        PlaySample(app, g_soundPause);
        Music_Pause(app->music, true);
        if (App_AskDialog(app, 48, g_headingAdvertPaused, g_askAdvertPaused, g_textGoOn, g_textToMenu, 1) == kNo) {
            App_CloseCredits(app);
            App_LeaveToMenu(app);
        }
        Music_Pause(app->music, false);
    } else if (goesOn && NeighbourMayTalk(intro)) Intro_Finished(intro, false);
    else if (app->developer && (goesOn || key == kEscape)) Intro_Finish(intro);
}
REPLACE_VOID(0x4417F0, 8, Intro_KeyDown, s0, s1)
}  // namespace pvzre
