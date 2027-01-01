// The credits: made with all names in them, and ended (re/screens_detail.md).
#include "framework/tables/program_table.h"
#include "framework/misc/text_print.h"
#include "game/screens/credits_shared.h"
#include "game/screens/make_shared.h"
#include "game/tables/our_screen_tables.h"

namespace pvzre {
int Credits_MeasureScroll(CreditScreen* screen);
void Effects_FreeAll(Effects* effects);
struct Stopwatch; Stopwatch* PerfTimer_Construct(Stopwatch* watch);
namespace {
inline void PerfTimer_Construct(void* timer) { return Same<void>(static_cast<Stopwatch* (*)(Stopwatch*)>(pvzre::PerfTimer_Construct), timer); }
VARIABLE(Picture*, g_creditsPlay, 0x72ED80)
enum CreditsButton { kAgain = 0, kToMenu = 1 };
constexpr int kFirstBlink = 700;
constexpr double kQuiet = 0.1, kSongVolume = 0.85;

void* ButtonPart(CreditScreen* screen) { return &screen->buttonListener; }

DialogButton* NewToMenu(CreditScreen* screen) {
    OwnText name(GameText(0x6EDECC));
    return DialogButton_Construct(kToMenu, ButtonPart(screen), &name);
}
PictureButton* NewAgain(CreditScreen* screen) {
    OwnText name(GameText(0x6EDEE8));
    PictureButton* const button = PictureButton_Make(kAgain, ButtonPart(screen), &name, g_fontHouse16, nullptr, g_creditsPlay, nullptr);
    button->textDownX = button->textDownY = 1;
    SetTextColours(button, kWhite, kGold);
    return button;
}
// A line of the credits; a single hyphen in the table stands for an empty one.
void TakeLine(Text& line, const Text* name) {
    {
        FoundText found(name);
        SetText(line, &found);
    }
    if (line.size == 1 && *Letters(&line) == '-') String_AssignLetters(&line, GameText(0x6EC86C), 1);
}
// The table of texts has them under running numbers.
void TakeNames(CreditScreen* screen) {
    struct RolesName : MadeText { explicit RolesName(int number) { Text_Format(this, GameText(0x6EDF00), number); } };
    struct NamesName : MadeText { explicit NamesName(int number) { Text_Format(this, GameText(0x6EDF18), number); } };
    for (screen->names = 0;; ++screen->names) {
        RolesName key(screen->names + 1);
        if (!Text_Exists(&key)) return;
        TakeLine(screen->whats[screen->names], &key);
        {
            NamesName names(screen->names + 1);
            SetText(key, &names);
        }
        TakeLine(screen->whos[screen->names], &key);
    }
}
}  // namespace

void* CreditScreen_Construct(void* place, App* app) {
    CreditScreen* const screen = static_cast<CreditScreen*>(place);
    Widget_Construct(AsWidget(screen));
    SetScreenTables(screen, kCreditsTable, kCreditsButtonsTable);
    PerfTimer_Construct(screen->timer);
    for (Text& what : screen->whats) MakeEmpty(what);
    for (Text& who : screen->whos) MakeEmpty(who);
    screen->app = app;
    AsWidget(screen)->cutsToSize = false;
    screen->animation = 0;
    screen->underBrain = 0;
    screen->updates = screen->loaded = screen->loadedBefore = 0;
    screen->blinkIn = kFirstBlink;
    screen->everyUpdate = screen->halted = false;
    screen->loadingBegun = false;
    Effects_FreeAll(app->effects);
    Music_Stop(app->music);
    LoadPictures(GameText(0x6EB6A4));
    screen->brainX = screen->brainY = 0;
    screen->scene = screen->sceneTime = 0;
    screen->brainShown = false;

    DialogButton* const toMenu = NewToMenu(screen);
    screen->toMenu = toMenu;
    PictureButton* const again = NewAgain(screen);
    screen->again = again;
    Put(toMenu, 298, 554, 209, 46);
    Put(again, 10, 530, 125, 65);
    SetVisible(again, false);
    again->textX = 33;
    SetVisible(toMenu, false);
    SetVisible(again, false);
    again->textY = -5;
    ScreenOverlay* const overlay = NewOverlay(screen);
    screen->parts[2] = overlay;
    Put(overlay, 0, 0, kScreenWidth, kScreenHeight);

    screen->volumeBefore = app->musicVolume;
    if (app->musicVolume < kQuiet) CallVirtual(app, &ProgramTable::SetMusicVolume, kSongVolume);  // the song is to be heard in any case
    TakeNames(screen);
    screen->length = Credits_MeasureScroll(screen);
    screen->scroll = static_cast<float>(toMenu->place.y - 50);
    return screen;
}
REPLACE(0x4378B0, 4, CreditScreen_Construct, s0, ecx)

void CreditScreen_Destruct(CreditScreen* screen) {
    SetScreenTables(screen, kCreditsTable, kCreditsButtonsTable);
    Delete(screen->again);
    Delete(screen->toMenu);
    Delete(screen->parts[2]);
    for (int i = kMostNames - 1; i >= 0; --i) EndText(screen->whos[i]);  // the last one first
    for (int i = kMostNames - 1; i >= 0; --i) EndText(screen->whats[i]);
    Widget_Destruct(AsWidget(screen));
}
REPLACE_VOID(0x437F60, 0, CreditScreen_Destruct, ecx)

CreditScreen* CreditScreen_Delete(CreditScreen* screen, int how) { return EndAndFree(screen, how, CreditScreen_Destruct); }
REPLACE(0x437F40, 4, CreditScreen_Delete, ecx, s0)
}  // namespace pvzre
