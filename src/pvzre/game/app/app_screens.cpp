// The program's screens: closing them, leaving a level, starting the next (re/app_life.md, re/screens.md, re/dialogs.md).
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "game/app/app_originals.h"
#include "game/screens/menu_shared.h"

namespace pvzre {
void Music_Stop(Music* music);
void Sound_StopAll(SoundVoices* sounds);

namespace {
// Takes a screen out of the window and lets it be deleted at the end of the update.
template <class T> void CloseScreen(App* app, T*& screen) {
    if (!screen) return;
    TakeFromWindow(app, screen);
    DeleteLater(app, screen);
    screen = nullptr;
}
enum Dialogs { kOptions = 2, kAlmanac = 3, kNewName = 30, kRenamed = 32, kNameTaken = 33, kDeleteFace = 54, kFacesNotice = 55 };
}  // namespace

void App_CloseMainMenu(App* app) { CloseScreen(app, app->mainMenu); }
REPLACE_VOID(0x454720, 0, App_CloseMainMenu, esi)
void App_CloseAwardScreen(App* app) { CloseScreen(app, app->awardScreen); }
REPLACE_VOID(0x454830, 0, App_CloseAwardScreen, esi)
void App_CloseCredits(App* app) { CloseScreen(app, app->credits); }
REPLACE_VOID(0x454930, 0, App_CloseCredits, esi)
void App_CloseChallengeScreen(App* app) { CloseScreen(app, app->challengeScreen); }
REPLACE_VOID(0x454A40, 0, App_CloseChallengeScreen, esi)
void App_CloseSeedChooser(App* app) { CloseScreen(app, app->seedChooser); }
REPLACE_VOID(0x454BB0, 0, App_CloseSeedChooser, esi)

void App_StartPlaying(App* app) {
    App_CloseSeedChooser(app);
    Board_BeginPlay(app->board);
    app->state = AppState::Playing;
}
REPLACE_VOID(0x454320, 0, App_StartPlaying, esi)

void App_RemoveBoard(App* app) {
    App_CloseSeedChooser(app);
    if (app->board) { Board_LeaveCleanUp(app->board); CloseScreen(app, app->board); }
    App_SetCursor(app, 0);
}
REPLACE_VOID(0x453FF0, 0, App_RemoveBoard, edi)

void App_NewLevel(App* app) {
    app->fromSavedLevel = false;
    GameApp_ShowBoard(app);
    Board_StartLevel(app->board);
    app->levelEnded = 0;
    app->state = AppState::Intro;
    GameApp_ShowSeedChooser(app);
    Intro_Start(app->board->intro);
}
REPLACE_VOID(0x4545E0, 0, App_NewLevel, eax)

bool App_SaveNow(App* app) {
    if (app->player) Player_Save(app->player);
    return true;
}
REPLACE(0x4541B0, 0, App_SaveNow, eax)

// The two boxes of the options: whole screen, and drawing by the graphics card.
bool App_ApplyOptions(App* app) {
    void* const options = OpenDialog(app, kOptions);
    if (!options) return false;
    const bool wholeScreen = CallVirtual(static_cast<OptionsDialog*>(options)->wholeScreen, &CheckboxTable::IsChecked), in3D = CallVirtual(static_cast<OptionsDialog*>(options)->byCard, &CheckboxTable::IsChecked);
    CallVirtual(app, &ProgramTable::SwitchWindowMode, static_cast<int>(!wholeScreen), static_cast<int>(in3D), false);
    CloseDialog(app, kOptions);
    App_ForgetLateTime(app, 0);
    return true;
}
REPLACE(0x456700, 0, App_ApplyOptions, esi)

void App_LeaveToMenu(App* app) {
    Music_Stop(app->music);
    Sound_StopAll(app->sounds);
    App_SaveNow(app);
    App_ApplyOptions(app);
    App_RemoveBoard(app);
    GameApp_ShowMainMenu(app);
}
REPLACE_VOID(0x454BF0, 0, App_LeaveToMenu, eax)

bool App_CloseAlmanac(App* app) {
    if (!OpenDialog(app, kAlmanac)) return false;
    CloseDialog(app, kAlmanac);
    App_ForgetLateTime(app, 0);
    return true;
}
REPLACE(0x456790, 0, App_CloseAlmanac, esi)

void App_FacesNoticeRead(App* app) {
    if (app->player && !app->player->facesNoticeRead) { app->player->facesNoticeRead = true; Player_Save(app->player); }
    CloseDialog(app, kFacesNotice);
}
REPLACE_VOID(0x455120, 0, App_FacesNoticeRead, esi)

void App_DeleteFaceConfirmed(App* app) {
    ZombatarDialog* const maker = app->mainMenu ? app->mainMenu->faceMaker : nullptr;
    void* const faces = maker ? maker->screen : nullptr;
    if (faces) Zombatar_DeleteShown(faces);
    CloseDialog(app, kDeleteFace);
}
REPLACE_VOID(0x4550E0, 0, App_DeleteFaceConfirmed, esi)

// After a complaint about a name: that one closes, and the field for the name can be typed in again.
void App_BackToNameField(App* app, int complaint) {
    CloseDialog(app, complaint);
    void* const naming = OpenDialog(app, complaint == kNameTaken ? kNewName : kRenamed);
    if (naming) GiveFocus(app, static_cast<NameDialog*>(naming)->edit);
}
REPLACE_VOID(0x456560, 0, App_BackToNameField, esi, edi)

// Can the game be halted by itself, when its window is left?
bool App_CanPause(App* app) {
    const bool choosing = app->seedChooser && app->seedChooser->takesMouse;
    if (!app->board || choosing || app->board->fadeOut >= 0 || app->neighbour || IsOneOf(app->mode, Mode::Garden, Mode::Tree)) return false;
    return CallVirtual(app, &ProgramTable::GetDialogCount) <= 0;  // dialogs open
}
REPLACE(0x454080, 0, App_CanPause, ecx)

void GameApp_PauseOnFocusLoss(App* app) { if (!app->developer && App_CanPause(app)) PauseDialog_Show(app); }
REPLACE_VOID(0x4540D0, 0, GameApp_PauseOnFocusLoss, ecx)

// One turn of the program's loop; false when it is over.
bool GameApp_LoopStep(App* app) {
    if (!app->closing) return App_UpdateOnce(app);
    CallVirtual(app, &ProgramTable::Shutdown);  // shut down
    return false;
}
REPLACE(0x4592A0, 0, GameApp_LoopStep, ecx)

bool GameApp_CloseAsked(App* app) {
    TextList_Clear(&app->messages);
    app->leavesLoop = app->closing = true;
    return true;
}
REPLACE(0x4592C0, 0, GameApp_CloseAsked, ecx)

void GameApp_Start(App* app) { if (!app->endsSoon) App_RunLoop(app); }
REPLACE_VOID(0x457380, 0, GameApp_Start, ecx)

bool GameApp_DebugKey(App* app, int key) { return App_FrameworkDebugKey(app, key); }
REPLACE(0x457390, 4, GameApp_DebugKey, ecx, s0)

bool GameApp_Slot52(App* app, int unused) { static_cast<void>(app), static_cast<void>(unused); return false; }
REPLACE(0x457370, 4, GameApp_Slot52, ecx, s0)

// Between window and whole screen; the box of the options follows if they are open.
void GameApp_SwitchWindowMode(App* app, bool window, bool in3D, bool force) {
    App_SwitchScreenMode(app, window, in3D, force);
    if (void* const options = OpenDialog(app, kOptions)) CallVirtual(static_cast<OptionsDialog*>(options)->wholeScreen, &CheckboxTable::SetChecked, static_cast<int>(!app->windowed), true);
}
REPLACE_VOID(0x45BBB0, 12, GameApp_SwitchWindowMode, ecx, s0, s1, s2)

// The animations and particles of the level, by number and place.
Animation* App_AddReanim(App* app, float x, float y, int order, int kind) {
    Pool<Animation>* const pool = app->effects->animations;
    Animation* const animation = Effects_AddReanim(pool);
    animation->pool = pool;
    animation->drawOrder = order;
    Reanim_EnsureLoaded(kind, 0);
    animation->kind = kind;
    Reanim_Initialise(animation, &g_animationData[kind], x, y);
    return animation;
}
REPLACE(0x459460, 12, App_AddReanim, eax, s0, s1, s2, ebx)

Particles* App_AddParticles(App* app, float x, float y, int order, int kind) { return Effects_AddParticles(app->effects->particles, x, y, order, kind); }
REPLACE(0x4594B0, 8, App_AddParticles, edx, s0, s1, ecx, eax)

Animation* App_GetReanim(App* app, std::uint32_t id) { return app->effects ? app->effects->animations->Find(id) : nullptr; }
REPLACE(0x4594E0, 0, App_GetReanim, eax, edx)

void App_FreeReanim(App* app, std::uint32_t id) { if (Animation* const animation = App_GetReanim(app, id)) Reanim_Free(animation); }
REPLACE_VOID(0x459520, 0, App_FreeReanim, eax, esi)
}  // namespace pvzre
