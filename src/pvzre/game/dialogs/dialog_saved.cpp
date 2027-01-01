// A level was left before its end: go on with it or start anew (re/dialogs.md).
#include "layout.h"
#include "game/dialogs/dialog_shared.h"
#include "game/intro/intro_shared.h"

namespace pvzre {
bool App_IsVasePuzzle(App* app);
void Zombie_StartLoop(Zombie* zombie);
namespace {
struct ContinueDialog : BaseDialog { ButtonWidget *goOn, *startAnew; };
static_assert(In32Bits(sizeof(ContinueDialog) == 0x194));
constexpr std::uint32_t kTable = 0x6EDD78, kListenerTable = 0x6EDEB0;
constexpr int kContinue = 37, kAskAnew = 39, kGoOn = 0, kStartAnew = 1;
constexpr int kDancerLevel = 40, kDancerTune = 49;
constexpr Mode kWithSound = static_cast<Mode>(19), kAlsoWithSound = static_cast<Mode>(47);
}  // namespace

void* ContinueDialog_Construct(void* place, App* app) {
    ContinueDialog* const dialog = static_cast<ContinueDialog*>(place);
    {
        OwnText foot(GameText(0x6EDC94)), words(GameText(0x6EB2E8)), heading(GameText(0x6EDCAC));
        BaseDialog_Construct(dialog, app, kContinue, true, &heading, &words, &foot, 4);
    }
    SetTables(dialog, kTable, kListenerTable);
    const bool adventure = app->mode == Mode::Adventure;
    {
        TranslatedText words(GameText(adventure ? 0x6EDCC4 : 0x6EDCF8));
        SetText(dialog->lines, &words);
    }
    dialog->goOn = NamedButton(dialog, kGoOn, GameText(0x6EB7C0));
    dialog->startAnew = NamedButton(dialog, kStartAnew, GameText(adventure ? 0x6EDCE0 : 0x6EDD08));
    dialog->tall = true;
    Dialog_LayOut(dialog, 10, 60, true);
    return dialog;
}
REPLACE(0x436E40, 4, ContinueDialog_Construct, s0, ecx)

void ContinueDialog_Destruct(ContinueDialog* dialog) {
    SetTables(dialog, kTable, kListenerTable);
    Delete(dialog->goOn);
    Delete(dialog->startAnew);
    BaseDialog_Destruct(dialog);
}
REPLACE_VOID(0x4371E0, 0, ContinueDialog_Destruct, ecx)

// The two buttons lie side by side above the one of every dialog.
void ContinueDialog_Resize(ContinueDialog* dialog, int x, int y, int width, int height) {
    BaseDialog_Resize(dialog, x, y, width, height);
    constexpr int kOver = 20;
    const Rect& back = dialog->left->place;
    const int half = back.width / 2 + kOver / 2, tall = back.height;
    Put(dialog->goOn, back.x - kOver, back.y - tall, half, tall);
    const Rect& now = dialog->left->place;
    Put(dialog->startAnew, now.width + now.x - half + kOver, dialog->goOn->place.y, half, tall);
}
REPLACE_VOID(0x437260, 16, ContinueDialog_Resize, ecx, s0, s1, s2, s3)

void ContinueDialog_Added(ContinueDialog* dialog, WidgetManager* manager) {
    BaseDialog_Added(dialog, manager);
    Add(dialog, dialog->goOn);
    Add(dialog, dialog->startAnew);
}
REPLACE_VOID(0x4372F0, 4, ContinueDialog_Added, ecx, s0)

void ContinueDialog_Removed(ContinueDialog* dialog, WidgetManager* manager) {
    BaseDialog_Removed(dialog, manager);
    Remove(dialog, dialog->goOn);
    Remove(dialog, dialog->startAnew);
}
REPLACE_VOID(0x437330, 4, ContinueDialog_Removed, ecx, s0)

// Sounds that went on and on when the level was left.
void ContinueDialog_RestartSounds(ContinueDialog* dialog) {
    const App* const app = dialog->app;
    if (app->mode == kWithSound || (app->board && (app->mode == kAlsoWithSound || (app->mode == Mode::Adventure && app->player->level == kDancerLevel)))) PlayGroup(*app, kDancerTune);
    Zombie* zombie = nullptr;
    while (Board_NextZombie(dialog->app->board, &zombie)) {
        if (!zombie->loopSound) continue;
        zombie->loopSound = false;
        Zombie_StartLoop(zombie);
    }
}
REPLACE_VOID(0x437370, 0, ContinueDialog_RestartSounds, edi)

void ContinueDialog_ButtonReleased(DialogListener* listenerPart, int button) {
    ContinueDialog* const dialog = static_cast<ContinueDialog*>(DialogOf(listenerPart));
    if (button == kGoOn) {
        constexpr int kLastRound = 1, kJustOver = 100, kLater = 500;
        if (dialog->app->board->nextRoundIn != kLastRound) {
            if (dialog->app->mode == Mode::Adventure && App_IsVasePuzzle(dialog->app) && dialog->app->board->challenge->rounds == 1 && dialog->app->board->nextRoundIn == kJustOver) {
                dialog->app->board->challenge->rounds = 0;
                dialog->app->board->nextRoundIn = kLater;
            }
            MadeText file;
            App_EraseFile(dialog->app, App_SavedLevelName(&file, dialog->app->player->number, dialog->app->mode));
        }
        ContinueDialog_RestartSounds(dialog);
        CloseDialog(dialog->app, dialog->id);
    } else if (button == kStartAnew) {
        if (dialog->app->mode == Mode::Adventure) {
            BaseDialog* asked;
            { OwnText foot(GameText(0x6EB2E8)), words(GameText(0x6EDD1C)), heading(GameText(0x6EDD2C)); asked = AskWith(dialog->app, kAskAnew, heading, words, foot, 2); }
            Rename(asked->left, GameText(0x6EDD44));
        } else {
            BaseDialog* asked;
            { OwnText foot(GameText(0x6EB2E8)), words(GameText(0x6EDD58)), heading(GameText(0x6EDD64)); asked = AskWith(dialog->app, kAskAnew, heading, words, foot, 2); }
            Rename(asked->left, GameText(0x6EDD08));
        }
    } else {
        CloseDialog(dialog->app, dialog->id);
        App* const app = dialog->app;
        if (app->mode == Mode::Adventure) return GameApp_ShowMainMenu(app);
        constexpr Mode kFirstSurvival = static_cast<Mode>(1), kLastSurvival = static_cast<Mode>(15);
        const int page = Between(app->mode, kFirstSurvival, kLastSurvival) ? 0 : App_IsPuzzle(app) ? 3 : 1;
        App_RemoveBoard(app);
        GameApp_ShowChallengeScreen(dialog->app, page);
    }
}
REPLACE_VOID(0x437460, 4, ContinueDialog_ButtonReleased, ecx, s0)

ContinueDialog* ContinueDialog_Delete(ContinueDialog* object, int how) { return EndAndFree(object, how, ContinueDialog_Destruct); }
REPLACE(0x4371C0, 4, ContinueDialog_Delete, ecx, s0)
}  // namespace pvzre
