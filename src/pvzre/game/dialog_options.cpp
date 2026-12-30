// The dialog with the volumes and the screen, and the ways out of a level (re/dialogs.md).
#include <cstring>

#include "game/dialog_shared.h"

namespace pvzre {
struct SliderListener; struct BoxListener;
bool App_LevelRuns(Board* board);
bool Intro_IsNextRound(Intro* intro);
bool App_ApplyOptions(App* app);
void App_CloseMainMenu(App* app);
void App_LeaveToMenu(App* app);
bool App_IsSpecialMode(App* app);
bool App_IsSurvival(App* app);
void Sound_UpdateVolumes(SoundVoices* sounds);
void Sound_StopAll(SoundVoices* sounds);
void Music_Stop(Music* music);
namespace {
struct OptionsDialog : Dialog {
    void *sliderListener, *boxListener;
    App* app;
    Slider *music, *sounds;
    Checkbox *wholeScreen, *byCard;
    ButtonWidget *almanac, *menu, *restart, *back;
    bool fromMenu;
    int unknown19C, lower[4];        // so much the labels lie lower when there are fewer buttons
};
static_assert(offsetof(OptionsDialog, music) == 0x178 && offsetof(OptionsDialog, back) == 0x194 && offsetof(OptionsDialog, lower) == 0x1A0);
constexpr std::uint32_t kTable = 0x6F2388, kListenerTable = 0x6F24B8, kSliderTable = 0x6F24D4, kBoxTable = 0x6F24D8;
constexpr int kAlmanac = 0, kMenu = 1, kRestart = 2, kMusic = 4, kSounds = 5, kWholeScreen = 6, kByCard = 7;
constexpr int kNoWindow = 10, kNoCard = 16, kAskRestart = 23;
constexpr double kLoudest = 0.65f;   // for sounds
VARIABLE(Picture*, g_optionsFrame, 0x72ED7C)
VARIABLE(void*, g_optionsFont, 0x72ED50)
ORIGINAL(0x454C40, void, App_AskLeaveGame, (App* app), REG(ecx, 0))
THIS_AND(0x5E0E20, bool, Program_CanUseCard, (App* app), )
THIS_AND(0x5E0E70, bool, Program_ShouldUseCard, (App* app), )

template <class Part> OptionsDialog* From(Part* part, int place) { return reinterpret_cast<OptionsDialog*>(reinterpret_cast<char*>(part) - place); }
OptionsDialog* From(DialogListener* part) { return From(part, offsetof(Dialog, buttonListener)); }
void Tell(App* app, int number, std::uint32_t heading, std::uint32_t words) {
    OwnText foot(Name(0x6EEB20)), lines(Name(words)), head(Name(heading));
    AskWith(app, number, head, lines, foot, 4);
}
void SetChecked(Checkbox* box, bool checked) { CallVirtual<void>(box, slot::SetValue, checked, false); }
// The label ends where its slider or box begins.
void WriteLabel(Graphics* g, std::uint32_t name, int end, int y) {
    const Colour colour{107, 109, 145, 255};
    OwnText letters(Name(name));
    void* const font = g_optionsFont;
    FoundText text(&letters);
    const int width = TextWidth(font, &text);
    constexpr int kDrawText = 0x28;
    CallVirtual<void>(font, kDrawText, g, end - width, y, static_cast<const Text*>(&text), &colour, reinterpret_cast<char*>(g) + 0x20);
}
}  // namespace

void OptionsDialog_Destruct(OptionsDialog* dialog) {
    SetTables(dialog, kTable, kListenerTable);
    SetTable(dialog, kSliderTable, offsetof(OptionsDialog, sliderListener));
    SetTable(dialog, kBoxTable, offsetof(OptionsDialog, boxListener));
    for (Widget* part : std::initializer_list<Widget*>{dialog->music, dialog->sounds, dialog->wholeScreen, dialog->byCard, dialog->almanac, dialog->restart, dialog->menu, dialog->back}) Delete(part);
    Dialog_Destruct(dialog);
}
REPLACE_VOID(0x462A60, 0, OptionsDialog_Destruct, ecx)

int OptionsDialog_GetPreferredHeight(OptionsDialog*, int) { return WidthOf(g_optionsFrame); }  // it gives the width
REPLACE(0x462B60, 4, OptionsDialog_GetPreferredHeight, ecx, s0)

void OptionsDialog_Added(OptionsDialog* dialog, WidgetManager* manager) {
    Dialog_AddedToManager(dialog, manager);
    for (Widget* part : std::initializer_list<Widget*>{dialog->almanac, dialog->restart, dialog->menu, dialog->music, dialog->sounds, dialog->byCard, dialog->wholeScreen, dialog->back}) Add(dialog, part);
}
REPLACE_VOID(0x462B70, 4, OptionsDialog_Added, ecx, s0)

void OptionsDialog_Removed(OptionsDialog* dialog, WidgetManager* manager) {
    Dialog_RemovedFromManager(dialog, manager);
    for (Widget* part : std::initializer_list<Widget*>{dialog->almanac, dialog->music, dialog->sounds, dialog->wholeScreen, dialog->byCard, dialog->menu, dialog->back, dialog->restart}) Remove(dialog, part);
}
REPLACE_VOID(0x462C10, 4, OptionsDialog_Removed, ecx, s0)

void OptionsDialog_Resize(OptionsDialog* dialog, int x, int y, int width, int height) {
    constexpr int kButtonWidth = 209, kButtonHeight = 46, kNextButton = 43;
    Dialog_Resize(dialog, x, y, width, height);
    Put(dialog->music, 199, 116, 135, 40);
    Put(dialog->sounds, 199, 143, 135, 40);
    Put(dialog->byCard, 283, 175, 46, 45);
    Put(dialog->wholeScreen, 284, 206, 46, 45);
    Put(dialog->almanac, 107, 241, kButtonWidth, kButtonHeight);
    Put(dialog->restart, dialog->almanac->place.x, dialog->almanac->place.y + kNextButton, kButtonWidth, kButtonHeight);
    Put(dialog->menu, dialog->restart->place.x, dialog->restart->place.y + kNextButton, kButtonWidth, kButtonHeight);
    Put(dialog->back, 30, 381, dialog->back->place.width, dialog->back->place.height);
    if (dialog->fromMenu) {
        dialog->music->place.y += 5;
        dialog->sounds->place.y += 10;
        dialog->byCard->place.y += 15;
        dialog->wholeScreen->place.y += 20;
    }
    constexpr Mode kGarden = static_cast<Mode>(43), kTree = static_cast<Mode>(50);  // nothing to restart there
    if (dialog->app->mode == kGarden || dialog->app->mode == kTree) dialog->almanac->place.y += kNextButton;
}
REPLACE_VOID(0x462CB0, 16, OptionsDialog_Resize, ecx, s0, s1, s2, s3)

void OptionsDialog_Draw(OptionsDialog* dialog, Graphics* g) {
    Paper_Picture(g, g_optionsFrame, 0, 0);
    int* const lower = dialog->lower;
    if (dialog->fromMenu)
        for (int i = 0; i < 4; ++i) lower[i] = 5 * (i + 1);
    constexpr int kSlider = 186, kBox = 274;
    WriteLabel(g, 0x6F21CC, kSlider, lower[0] + 140);
    WriteLabel(g, 0x6F21E4, kSlider, lower[1] + 167);
    WriteLabel(g, 0x6F21F8, kBox, lower[2] + 197);
    WriteLabel(g, 0x6F2214, kBox, lower[3] + 229);
}
REPLACE_VOID(0x462E30, 4, OptionsDialog_Draw, ecx, s0)

void OptionsDialog_SliderMoved(SliderListener* sliderPart, int slider, int lowWord, int highWord) {
    OptionsDialog* const dialog = From(sliderPart, offsetof(OptionsDialog, sliderListener));
    const int words[] = {lowWord, highWord};  // the two halves of a double on the stack
    double value;
    std::memcpy(&value, words, sizeof value);
    if (slider == kMusic) {
        CallVirtual<void>(dialog->app, app_slot::SetMusicVolume, value);
        Sound_UpdateVolumes(dialog->app->sounds);
    } else if (slider == kSounds) {
        CallVirtual<void>(dialog->app, app_slot::SetSoundVolume, value * kLoudest);
        Sound_UpdateVolumes(dialog->app->sounds);
        if (!dialog->sounds->pulled) PlaySample(dialog->app, g_soundButton);
    }
}
REPLACE_VOID(0x463240, 12, OptionsDialog_SliderMoved, ecx, s0, s1, s2)

void OptionsDialog_BoxChecked(BoxListener* boxPart, int box, bool checked) {
    OptionsDialog* const dialog = From(boxPart, offsetof(OptionsDialog, boxListener));
    PlaySample(dialog->app, g_soundButton);
    if (box == kWholeScreen) {
        if (checked || !FieldAt<bool>(dialog->app, 0x36A)) return;  // it must be the whole screen
        Tell(dialog->app, kNoWindow, 0x6F2244, 0x6F222C);
        SetChecked(dialog->wholeScreen, true);
    } else if (box == kByCard && checked) {
        if (!Program_CanUseCard(dialog->app)) {
            SetChecked(dialog->byCard, false);
            Tell(dialog->app, kNoCard, 0x6F2280, 0x6F2258);
        } else if (!Program_ShouldUseCard(dialog->app)) {
            Tell(dialog->app, kNoCard, 0x6F22A4, 0x6F2290);
        }
    }
}
REPLACE_VOID(0x4632E0, 8, OptionsDialog_BoxChecked, ecx, s0, s1)

void OptionsDialog_KeyDown(OptionsDialog* dialog, int key) {
    constexpr int kSpace = 0x20, kEnter = 0xD, kEscape = 0x1B;
    if (dialog->app->board) Board_TypedCheat(dialog->app->board, key);
    DialogListener* const listener = static_cast<DialogListener*>(ListenerOf(dialog));
    if (key == kSpace || key == kEnter) Dialog_ButtonDepress(listener, kYes);
    else if (key == kEscape) Dialog_ButtonDepress(listener, kNo);
}
REPLACE_VOID(0x4635A0, 4, OptionsDialog_KeyDown, ecx, s0)

void OptionsDialog_ButtonPress(DialogListener* listenerPart, int) { PlaySample(From(listenerPart)->app, g_soundGrave); }
REPLACE_VOID(0x463600, 4, OptionsDialog_ButtonPress, ecx, s0)

namespace {
void LeaveLevel(OptionsDialog* dialog) {
    if (dialog->fromMenu) {  // there the same button shows the credits
        App_ApplyOptions(dialog->app);
        App_CloseMainMenu(dialog->app);
        return GameApp_ShowAwardScreen(dialog->app, 1, false);
    }
    App* const app = dialog->app;
    Board* const board = app->board;
    if (board && (App_LevelRuns(board) || (board->intro && Intro_IsNextRound(board->intro)))) return App_AskLeaveGame(app);
    constexpr int kLeft = 4;
    app->levelEnded = kLeft;
    App_LeaveToMenu(dialog->app);
}
void RestartLevel(OptionsDialog* dialog) {
    App* app = dialog->app;
    if (!app->board) return;
    std::uint32_t heading = 0x6EDD2C, words = 0x6F2354;
    if (App_IsPuzzle(app)) heading = 0x6F22B8, words = 0x6F22D0;
    else if (App_IsSpecialMode(app)) heading = 0x6F22E8, words = 0x6F2304;
    else if (App_IsSurvival(app)) heading = 0x6F2320, words = 0x6F233C;
    OwnText head(Name(heading)), lines(Name(words));
    BaseDialog* asked;
    { OwnText foot(Name(0x6EB2E8)); asked = AskWith(dialog->app, kAskRestart, head, lines, foot, 1); }
    Rename(asked->left, Name(0x6F236C));
    Rename(asked->right, Name(0x6EDC94));
    if (CallVirtual<int>(asked, 0x12C, 1) != kYes) return;
    Music_Stop(dialog->app->music);
    Sound_StopAll(dialog->app->sounds);
    App_ApplyOptions(dialog->app);
    constexpr int kRestarted = 3;
    dialog->app->levelEnded = kRestarted;
    app = dialog->app;
    app->yetiMet = app->board->yetiSeen;
    App_StartMode(dialog->app, dialog->app->mode, false);
}
}  // namespace

void OptionsDialog_ButtonReleased(DialogListener* listenerPart, int button) {
    OptionsDialog* const dialog = From(listenerPart);
    Dialog_ButtonDepress(listenerPart, button);
    if (button == kAlmanac) CallVirtual<int>(GameApp_ShowAlmanacScreen(dialog->app, kNoZombie), 0x12C, 1);
    else if (button == kMenu) LeaveLevel(dialog);
    else if (button == kRestart) RestartLevel(dialog);
}
REPLACE_VOID(0x463620, 4, OptionsDialog_ButtonReleased, ecx, s0)

OptionsDialog* OptionsDialog_Delete(OptionsDialog* object, int how) { return EndAndFree(object, how, OptionsDialog_Destruct); }
REPLACE(0x462A40, 4, OptionsDialog_Delete, ecx, s0)
}  // namespace pvzre
