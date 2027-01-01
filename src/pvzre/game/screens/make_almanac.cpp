// The almanac: made and ended (re/almanac.md).
#include <array>

#include "framework/tables/widget_tables.h"
#include "framework/library.h"
#include "game/screens/make_shared.h"
#include "framework/tables/our_widget_tables.h"
#include "game/tables/our_dialog_tables.h"
#include "game/tables/our_screen_tables.h"

namespace pvzre {
Scrollbar* ScrollbarWidget_Construct(Scrollbar* bar, int id, void* listener);
void ScrollbarWidget_Destruct(Scrollbar* bar);
namespace {
VARIABLE(Picture*, g_almanacClose, 0x72F204)
VARIABLE(Picture*, g_almanacCloseLit, 0x72F100)
VARIABLE(Picture*, g_almanacIndex, 0x72EE84)
VARIABLE(Picture*, g_almanacIndexLit, 0x72EE7C)
enum AlmanacButton { kClose = 0, kPlants = 1, kZombies = 2, kIndex = 3, kSlider = 4 };
constexpr int kNumber = 3, kCardTexts = 6;
constexpr double kPagesOfSlider = 100, kSeenAtOnce = 50, kLineOfWheel = 5;

BaseDialog* AsDialog(AlmanacScreen* almanac) { return reinterpret_cast<BaseDialog*>(almanac); }
std::array<Text*, kCardTexts> CardTexts(AlmanacScreen* almanac) {
    AlmanacCardWords& card = almanac->card;
    return {&card.name, &card.heading, &card.describedAs, &card.description, &card.cost, &card.recharge};
}
void*& SliderPart(AlmanacScreen* almanac) { return almanac->sliderListener; }  // hears of the slider
void SetAlmanacTables(AlmanacScreen* almanac) {
    SetScreenTables(almanac, kAlmanacTable, kGameDialogButtonsTable);
    SetTable(almanac, kAlmanacScrollTable, 0x18C);
}
Button* Finished(AlmanacScreen* almanac, Button* button) {
    button->parent = AsDialog(almanac);
    return button;
}
Button* NewSmall(AlmanacScreen* almanac, int id, const char* name, const ButtonLook& look, int x, int width, int textX) {
    Button* const button = NewStoneButton(id);
    SetLabel(button, name);
    Dress(button, look, g_fontSmall, kSlate, kSlate);
    Put(button, x, 567, width, 26);
    button->textX = textX;
    button->textY = 1;
    return Finished(almanac, button);
}
Button* NewPlantsButton(AlmanacScreen* almanac) {
    Button* const button = NewStoneButton(kPlants);
    SetLabel(button, GameText(0x6EB334));
    DressAsStart(button, g_fontStoneYellow, g_plainWhite, g_plainWhite);
    Put(button, 130, 345, 156, 42);
    button->textY = -1;
    return Finished(almanac, button);
}
Button* NewZombiesButton(AlmanacScreen* almanac) {
    Button* const button = NewStoneButton(kZombies);
    SetLabel(button, GameText(0x6EB344));
    Put(button, 487, 345, 210, 48);
    button->ofStone = true;
    return Finished(almanac, button);
}
void DropEnd(Scrollbar* slider, ButtonWidget*& end) {
    if (!end) return;
    Remove(slider, end);
    Delete(end);
    end = nullptr;
}
// Without buttons at its ends, and out of sight until a card needs it.
void MakeSlider(AlmanacScreen* almanac) {
    Scrollbar* const slider = ScrollbarWidget_Construct(static_cast<Scrollbar*>(Library_New(sizeof(Scrollbar))), kSlider, &SliderPart(almanac));
    SetScreenTables(slider, kAlmanacSliderTable, kAlmanacSliderButtonsTable);
    almanac->slider = reinterpret_cast<AlmanacSlider*>(slider);
    CallVirtual(slider, &ScrollbarTable::ResizeWithButtons, 10, 10, 6, 100);
    CallVirtual(slider, &ScrollbarTable::SetInvisIfNoScroll, false);
    CallVirtual(slider, &ScrollbarTable::SetMaxValue, kPagesOfSlider);
    CallVirtual(slider, &ScrollbarTable::SetPageSize, kSeenAtOnce);
    CallVirtual(slider, &ScrollbarTable::SetValue, 0.0);
    CallVirtual(slider, &ScrollbarTable::SetThumbPosition, 0);
    DropEnd(slider, slider->first);
    DropEnd(slider, slider->second);
    SetVisible(slider, false);
    CallVirtual(slider, &ScrollbarTable::SetValue, 0.0);
}
}  // namespace

AlmanacScreen* AlmanacScreen_Construct(void* place, App* app) {
    AlmanacScreen* const almanac = static_cast<AlmanacScreen*>(place);
    {
        OwnText foot(g_textNothing), words(g_textNothing), heading(GameText(0x6EB2EC));
        BaseDialog_Construct(almanac, app, kNumber, true, &heading, &words, &foot, 0);
    }
    SetAlmanacTables(almanac);
    AlmanacCardWords& card = almanac->card;
    card.headingPlace = card.words = card.costPlace = card.rechargePlace = {0, 0, 0, 0};
    for (Text* const text : CardTexts(almanac)) MakeEmpty(*text);
    almanac->ownApp = g_newRecordsApp;
    almanac->page = 0;
    almanac->plant = PlantKind::Peashooter;
    almanac->zombie = ZombieKind::Ordinary;
    almanac->shownZombie = nullptr;
    almanac->shownPlant = nullptr;
    AsDialog(almanac)->draws = false;
    LoadPictures(GameText(0x6EB300));
    for (Zombie*& zombie : almanac->moreZombies) zombie = nullptr;
    BaseDialog_Resize(AsDialog(almanac), 0, 0, kScreenWidth, kScreenHeight);

    almanac->close = NewSmall(almanac, kClose, GameText(0x6EB314), {g_almanacClose, g_almanacCloseLit, nullptr}, 676, 89, -8);
    almanac->index = NewSmall(almanac, kIndex, GameText(0x6EB324), {g_almanacIndex, g_almanacIndexLit, nullptr}, 32, 164, 8);
    almanac->plants = NewPlantsButton(almanac);
    almanac->zombies = NewZombiesButton(almanac);
    MakeSlider(almanac);
    almanac->card.scroll = 0;
    Almanac_MakePictures(almanac, 0);
    const App* const program = almanac->ownApp;
    if (!program->board || !program->board->paused) PlayUnlessOn(program->music, Tune::Choosing);
    for (Text* const text : CardTexts(almanac)) String_AssignLetters(text, g_textNothing, 0);
    almanac->linesOfWheel = kLineOfWheel;
    almanac->card.placed = false;
    return almanac;
}
REPLACE(0x401B20, 8, AlmanacScreen_Construct, s0, s1)

void AlmanacScreen_Destruct(AlmanacScreen* almanac) {
    SetAlmanacTables(almanac);
    for (Button* button : {almanac->close, almanac->index, almanac->plants, almanac->zombies}) Delete(button);
    Delete(almanac->slider);
    Almanac_FreePictures(almanac);
    for (int i = kCardTexts - 1; i >= 0; --i) EndText(*CardTexts(almanac)[i]);  // the last one first
    BaseDialog_Destruct(AsDialog(almanac));
}
REPLACE_VOID(0x402510, 0, AlmanacScreen_Destruct, ecx)

AlmanacScreen* AlmanacScreen_Delete(AlmanacScreen* almanac, int how) { return EndAndFree(almanac, how, AlmanacScreen_Destruct); }
REPLACE(0x4024E0, 4, AlmanacScreen_Delete, ecx, s0)

void* AlmanacSlider_Delete(Scrollbar* slider, int how) {
    SetScreenTables(slider, kAlmanacSliderTable, kAlmanacSliderButtonsTable);
    return EndAndFree(slider, how, ScrollbarWidget_Destruct);
}
REPLACE(0x43D3C0, 4, AlmanacSlider_Delete, ecx, s0)

// The parts of a screen that hear of a slider or of buttons, before the screen puts in its own functions.
void ScrollListener_Construct(void* part) { SetTable(part, kScrollListenerTable); }
REPLACE_VOID(0x402500, 0, ScrollListener_Construct, eax)
void ButtonListener_Construct(void* part) { SetTable(part, kButtonListenerTable); }
REPLACE_VOID(0x40BAF0, 0, ButtonListener_Construct, eax)
// A second click counts like the first.
void ButtonListener_ButtonPressTwice(void* part, int button, int) { CallVirtual(part, &ButtonListenerTable::Press, button); }
REPLACE_VOID(0x401B10, 8, ButtonListener_ButtonPressTwice, ecx, s0, s1)
}  // namespace pvzre
