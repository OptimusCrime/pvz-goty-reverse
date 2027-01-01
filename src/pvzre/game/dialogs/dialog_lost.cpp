// The dialog of a lost level, and the pause (re/dialogs.md).
#include "layout.h"
#include "game_data.h"
#include "game/dialogs/dialog_shared.h"

namespace pvzre {
namespace {
struct GameOverDialog : BaseDialog { ButtonWidget* menu; };
static_assert(In32Bits(offsetof(GameOverDialog, menu) == 0x18C));
constexpr std::uint32_t kTable = 0x6F1F88, kListenerTable = 0x6F20C0;
constexpr int kLost = 17, kMenu = 1, kPause = 19;
struct ModeEntry { int unknown[5]; const char* name; };
constexpr GamePlace<const ModeEntry> g_modeEntries{0x72A358};
// The button for the menu stays where the one of the level is, wherever the dialog lies.
void PlaceMenuButton(GameOverDialog* dialog) { Put(dialog->menu, 635 - dialog->place.x, -10 - dialog->place.y, 163, 46); }
}  // namespace

void* GameOverDialog_Construct(void* place, const Text* words, bool namesMode) {
    GameOverDialog* const dialog = static_cast<GameOverDialog*>(place);
    {
        OwnText foot(GameText(0x6EB2E8)), heading(GameText(0x6F1D1C));
        BaseDialog_Construct(dialog, g_app, kLost, true, &heading, words, &foot, 4);
    }
    SetTables(dialog, kTable, kListenerTable);
    dialog->menu = nullptr;
    { OwnText again(GameText(0x6F1D28)); Button_SetText(dialog->left, &again); }
    if (namesMode) {
        TranslatedText mode(g_modeEntries[static_cast<int>(dialog->app->mode)].name);
        SetText(dialog->header, &mode);
    }
    if (!words->size) dialog->inside.top += 15;
    Dialog_LayOut(dialog, 0, 0, true);
    const int width = dialog->place.width, height = dialog->place.height;
    BaseDialog_Resize(dialog, (kScreenWidth - width) / 2, (kScreenHeight - height) / 2, width, height);
    dialog->cutsToSize = false;
    dialog->menu = NamedButton(dialog, kMenu, GameText(0x6EB7AC));
    PlaceMenuButton(dialog);
    g_app->board->shovelShown = false;
    reinterpret_cast<StoneButton*>(g_app->board->menuButton)->hidden = true;
    return dialog;
}
REPLACE(0x45DDF0, 12, GameOverDialog_Construct, s0, s1, s2)

void GameOverDialog_ButtonReleased(DialogListener* listenerPart, int button) {
    BaseDialog* const dialog = DialogOf(listenerPart);
    if (button == kMenu) {
        CloseDialog(dialog->app, kLost);
        App_RemoveBoard(dialog->app);
        App* const app = dialog->app;
        const int mode = static_cast<int>(app->mode);
        if (mode >= 1 && mode <= 15) GameApp_ShowChallengeScreen(app, 0);        // survival
        else if (mode >= 51 && mode <= 70) GameApp_ShowChallengeScreen(app, 3);  // vases and playing the zombies
        else if (mode == 0) GameApp_ShowMainMenu(app);
        else GameApp_ShowChallengeScreen(app, 1);
    } else if (button == kYes) {
        CloseDialog(dialog->app, kLost);
        App* const app = dialog->app;
        App_RemoveBoard(app);
        if (app->mode == Mode::Adventure) App_NewLevel(app);  // so it is started twice
        App_NewLevel(app);
    }
}
REPLACE_VOID(0x45E0A0, 4, GameOverDialog_ButtonReleased, ecx, s0)

void GameOverDialog_Added(GameOverDialog* dialog, WidgetManager* manager) {
    BaseDialog_Added(dialog, manager);
    if (dialog->menu) Add(dialog, dialog->menu);
}
REPLACE_VOID(0x45E170, 4, GameOverDialog_Added, ecx, s0)

void GameOverDialog_Removed(GameOverDialog* dialog, WidgetManager* manager) {
    BaseDialog_Removed(dialog, manager);
    if (dialog->menu) Remove(dialog, dialog->menu);
}
REPLACE_VOID(0x45E1A0, 4, GameOverDialog_Removed, ecx, s0)

void GameOverDialog_MouseDrag(GameOverDialog* dialog, int x, int y) {
    Dialog_MouseDrag(dialog, x, y);
    if (dialog->menu) PlaceMenuButton(dialog);
}
REPLACE_VOID(0x45E1D0, 8, GameOverDialog_MouseDrag, ecx, s0, s1)

void PauseDialog_Show(App* app) {
    Board_PauseSet(app->board, true);
    BaseDialog* dialog;
    {
        OwnText foot(GameText(0x6F1334)), words(GameText(0x6F1344)), heading(GameText(0x6F1358));
        dialog = AskWith(app, kPause, heading, words, foot, 4);
    }
    DialogCover_SetAnimation(dialog->cover, 5, 42);
    dialog->belowHeader = 155;
    Dialog_LayOut(dialog, 0, 10, dialog->place.width < 500);
    const int width = dialog->place.width, height = dialog->place.height;
    Put(dialog, (kScreenWidth - width) / 2, (kScreenHeight - height) / 2, width, height);
}
REPLACE_VOID(0x455330, 4, PauseDialog_Show, s0)
}  // namespace pvzre
