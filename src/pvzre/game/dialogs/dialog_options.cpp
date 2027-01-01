// The dialog with the volumes and the screen, and the ways out of a level (re/dialogs.md).
#include <cstring>

#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"
#include "game/object_calls.h"

namespace pvzre {  // written elsewhere
struct Program; double SexyAppBase_GetDouble(Program* program, const Text* name, double otherwise);
}  // namespace pvzre

namespace pvzre {
struct SliderListener; struct BoxListener;
Checkbox* Checkbox_Make(int id, void* listener, bool checked);
Slider* Slider_Construct(Slider* slider, Picture* track, Picture* thumb, int id, void* listener);
PictureButton* PictureButton_Make(int id, void* listener, const Text* text, void* font, Picture* over, Picture* picture, Picture* down);
inline double App_GetNumber(App* app, const Text* name, double otherwise) { return SexyAppBase_GetDouble(reinterpret_cast<Program*>(app), name, otherwise); }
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
void App_AskLeaveGame(App* app);
struct Program; bool SexyAppBase_Is3DAccelerationSupported(Program* program);
struct Program; bool SexyAppBase_Is3DAccelerationRecommended(Program* program);
namespace {
struct OptionsDialog : Dialog {
    void *sliderListener, *boxListener;
    App* app;
    Slider *music, *sounds;
    Checkbox *wholeScreen, *byCard;
    ButtonWidget *almanac, *menu, *restart, *back;
    bool fromMenu;
    void* labelFont; int lower[4];       // so much the labels lie lower when there are fewer buttons
};
static_assert(In32Bits(offsetof(OptionsDialog, music) == 0x178 && offsetof(OptionsDialog, back) == 0x194 && offsetof(OptionsDialog, lower) == 0x1A0));
constexpr std::uint32_t kTable = 0x6F2388, kListenerTable = 0x6F24B8, kSliderTable = 0x6F24D4, kBoxTable = 0x6F24D8;
constexpr int kAlmanac = 0, kMenu = 1, kRestart = 2, kMusic = 4, kSounds = 5, kWholeScreen = 6, kByCard = 7;
constexpr int kNoWindow = 10, kNoCard = 16, kAskRestart = 23;
constexpr double kLoudest = 0.65f;   // for sounds
VARIABLE(Picture*, g_optionsFrame, 0x72ED7C)
VARIABLE(void*, g_optionsFont, 0x72ED50)
VARIABLE(Picture*, g_sliderSlot, 0x72F4C4)
VARIABLE(Picture*, g_sliderKnob, 0x72F7B0)
VARIABLE(Picture*, g_backPicture, 0x72F144)
VARIABLE(Picture*, g_backDown, 0x72F4F8)
VARIABLE(void*, g_backFont, 0x72F3F0)
VARIABLE(void*, g_backFontLit, 0x72F150)
const Colour& g_plainWhite = GameVariable<const Colour>(0x7AACA8);
inline bool Program_CanUseCard(App* app) { return Same<bool>(SexyAppBase_Is3DAccelerationSupported, app); }
inline bool Program_ShouldUseCard(App* app) { return Same<bool>(SexyAppBase_Is3DAccelerationRecommended, app); }

template <class Part> OptionsDialog* From(Part* part, int place) { return reinterpret_cast<OptionsDialog*>(reinterpret_cast<char*>(part) - place); }
OptionsDialog* From(DialogListener* part) { return From(part, offsetof(Dialog, buttonListener)); }
void Tell(App* app, int number, std::uint32_t heading, std::uint32_t words) {
    OwnText foot(GameText(0x6EEB20)), lines(GameText(words)), head(GameText(heading));
    AskWith(app, number, head, lines, foot, 4);
}
void SetChecked(Checkbox* box, bool checked) { CallVirtual<void>(box, slot::SetValue, checked, false); }
// The label ends where its slider or box begins.
void WriteLabel(Graphics* g, std::uint32_t name, int end, int y) {
    const Colour colour{107, 109, 145, 255};
    OwnText letters(GameText(name));
    void* const font = g_optionsFont;
    FoundText text(&letters);
    const int width = TextWidth(font, &text);
    constexpr int kDrawText = 0x28;
    CallVirtual<void>(font, kDrawText, g, end - width, y, static_cast<const Text*>(&text), &colour, reinterpret_cast<char*>(g) + 0x20);
}
void SetOptionsTables(OptionsDialog* dialog) {
    SetTables(dialog, kTable, kListenerTable);
    SetTable(dialog, kSliderTable, offsetof(OptionsDialog, sliderListener));
    SetTable(dialog, kBoxTable, offsetof(OptionsDialog, boxListener));
}
Slider* NewSlider(OptionsDialog* dialog, int id) {
    return Slider_Construct(static_cast<Slider*>(Library_New(sizeof(Slider))), g_sliderSlot, g_sliderKnob, id, &dialog->sliderListener);
}
// The large one at the foot, back to the game.
PictureButton* NewBack(OptionsDialog* dialog) {
    OwnText name(GameText(0x6F2194));
    PictureButton* const back = PictureButton_Make(kYes, ListenerOf(dialog), &name, nullptr, g_backPicture, g_backPicture, g_backDown);
    back->pushedX = back->pushedY = 0;
    back->textX = -2;
    back->textY = -5;
    back->textDownX = 0;
    back->textDownY = 1;
    CallVirtual<void>(back, slot::SetFont, g_backFont);
    CallVirtual<void>(back, slot::SetColour, 0, &g_plainWhite);
    CallVirtual<void>(back, slot::SetColour, 1, &g_plainWhite);
    back->fontOver = g_backFontLit;
    return back;
}
void Hide(Widget* widget) { CallVirtual<void>(widget, slot::SetVisible, false); }
void SetName(ButtonWidget* button, std::uint32_t name) {
    OwnText text(GameText(name));
    Button_SetText(button, &text);
}
// Which of the ways out there are here.
void ChooseButtons(OptionsDialog* dialog) {
    constexpr int kAlmanacLevel = 15;
    App* const app = dialog->app;
    const Player* const player = app->player;
    if (dialog->fromMenu) {
        Hide(dialog->restart);
        SetName(dialog->back, 0x6EEB20);
        if (HasFinished(player) && !App_IsTrial(app)) SetName(dialog->menu, 0x6F21A4);  // to the credits
        else Hide(dialog->menu);
    }
    const bool gardens = IsOneOf(app->mode, Mode::Garden, Mode::Tree);
    if (gardens || app->mode == Mode::Unfinished) Hide(dialog->restart);
    const bool choosing = app->state == AppState::Intro;
    if (choosing && !Intro_IsNextRound(app->board->intro)) Hide(dialog->restart);
    const bool hasAlmanac = player && (player->finished > 0 || player->level >= kAlmanacLevel);
    if (!hasAlmanac || choosing || gardens || dialog->fromMenu) Hide(dialog->almanac);
}
}  // namespace

void* OptionsDialog_Construct(void* place, App* app, bool fromMenu) {
    OptionsDialog* const dialog = static_cast<OptionsDialog*>(place);
    constexpr int kNumber = 2, kButtonText = 3, kMusicVolume = 0xE0, kSoundVolume = 0xE4, kSetScale = 0x40;
    {
        OwnText foot(g_textNothing), words(g_textNothing), heading(GameText(0x6F218C));
        Dialog_Construct(dialog, nullptr, nullptr, kNumber, true, &heading, &words, &foot, 0);
    }
    dialog->fromMenu = fromMenu;
    SetOptionsTables(dialog);
    dialog->app = app;
    constexpr Colour kYellow{255, 255, 100, 255};
    Dialog_SetColor(dialog, kButtonText, &kYellow);
    dialog->almanac = NamedButton(dialog, kAlmanac, GameText(0x6EB7D4));
    dialog->restart = NamedButton(dialog, kRestart, GameText(0x6EDCE0));
    dialog->menu = NamedButton(dialog, kMenu, GameText(0x6EB7AC));
    dialog->back = NewBack(dialog);
    dialog->music = NewSlider(dialog, kMusic);
    const float volume = static_cast<float>(CallVirtual<double>(app, kMusicVolume));
    CallVirtual<void>(dialog->music, slot::SetValue, static_cast<double>(volume > 1 ? 1 : volume < 0 ? 0 : volume));
    dialog->sounds = NewSlider(dialog, kSounds);
    CallVirtual<void>(dialog->sounds, slot::SetValue, CallVirtual<double>(app, kSoundVolume) / kLoudest);
    dialog->wholeScreen = Checkbox_Make(kWholeScreen, &dialog->boxListener, !app->windowed);
    dialog->byCard = Checkbox_Make(kByCard, &dialog->boxListener, Program_DrawsByCard(app));
    ChooseButtons(dialog);
    for (int& lower : dialog->lower) lower = 0;
    dialog->labelFont = g_optionsFont;
    OwnText scale(GameText(0x6F21B0));
    CallVirtual<void>(dialog->labelFont, kSetScale, App_GetNumber(g_program, &scale, 1.0));
    return dialog;
}
REPLACE(0x462290, 12, OptionsDialog_Construct, s0, s1, s2)

void OptionsDialog_Destruct(OptionsDialog* dialog) {
    SetOptionsTables(dialog);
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
    Graphics_DrawImage(g, g_optionsFrame, 0, 0);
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
    OwnText head(GameText(heading)), lines(GameText(words));
    BaseDialog* asked;
    { OwnText foot(GameText(0x6EB2E8)); asked = AskWith(dialog->app, kAskRestart, head, lines, foot, 1); }
    Rename(asked->left, GameText(0x6F236C));
    Rename(asked->right, GameText(0x6EDC94));
    if (CallVirtual<int>(asked, kDialogWait, 1) != kYes) return;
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
    if (button == kAlmanac) CallVirtual<int>(GameApp_ShowAlmanacScreen(dialog->app, kNoZombie), kDialogWait, 1);
    else if (button == kMenu) LeaveLevel(dialog);
    else if (button == kRestart) RestartLevel(dialog);
}
REPLACE_VOID(0x463620, 4, OptionsDialog_ButtonReleased, ecx, s0)

OptionsDialog* OptionsDialog_Delete(OptionsDialog* object, int how) { return EndAndFree(object, how, OptionsDialog_Destruct); }
REPLACE(0x462A40, 4, OptionsDialog_Delete, ecx, s0)
}  // namespace pvzre
