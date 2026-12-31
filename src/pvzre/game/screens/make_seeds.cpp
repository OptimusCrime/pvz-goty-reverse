// The choice of plants before a level: made and ended (re/seed_choice.md).
#include <cstring>

#include "game/screens/make_shared.h"

namespace pvzre {
int Board_SeedSlotX(Board* board, int slot);
bool Intro_IsNextRound(Intro* intro);
void SeedChooser_DaveChooses(SeedChooser* chooser);
void SeedChooser_ImitaterButton(SeedChooser* chooser);
void SeedChooser_PlaceInChoice(SeedChooser* chooser, PlantKind plant, int* x, int* y);
namespace {
VARIABLE(Picture*, g_copyingSeed, 0x72EDE0)
VARIABLE(Picture*, g_copyingSeedOff, 0x72EB94)
enum ChoiceButton { kStart = 100, kRandom, kShowLawn, kAlmanac, kMenu, kStore, kCopying };
constexpr int kAlmanacLevel = 15, kStoreLevel = 25, kPlants = 49;

template <class T> T* As(void* thing) { return reinterpret_cast<T*>(thing); }
Button* Finished(SeedChooser* chooser, StoneButton* button) {
    button->parent = AsWidget(chooser);
    return As<Button>(button);
}
Button* NewSmall(SeedChooser* chooser, int id, const char* name, int x, int y) {
    StoneButton* const button = NewStoneButton(id);
    SetLabel(button, name);
    DressAsSmall(button);
    Put(button, x, y, 111, 26);
    button->textY = 1;
    return Finished(chooser, button);
}
Button* NewStart() {
    StoneButton* const button = NewStoneButton(kStart);
    SetLabel(button, GameText(0x6F8EE4));
    DressAsStart(button, g_fontStoneYellow, Rgb(64, 64, 64), g_plainWhite);
    Put(button, 154, 545, 156, 42);
    button->textY = -1;
    button->disabled = true;
    return As<Button>(button);
}
Button* NewMenuButton() {
    StoneButton* const button = NewStoneButton(kMenu);
    SetLabel(button, GameText(0x6EBC88));
    Put(button, 681, -10, 117, 46);
    button->ofStone = true;
    return As<Button>(button);
}
Button* NewRandomButton(const App* app) {
    StoneButton* const button = NewStoneButton(kRandom);
    SetLabel(button, GameText(0x6F8EF8));
    Dress(button, {g_blank, g_blank, g_blank}, g_fontSmall, kYellow, kPale);
    Put(button, 332, 546, 100, 30);
    if (!app->developer) Hide(button);
    return As<Button>(button);
}
Button* NewCopyingButton(SeedChooser* chooser) {
    StoneButton* const button = NewStoneButton(kCopying);
    button->picture = button->pictureOver = button->pictureDown = g_copyingSeed;
    button->pictureDisabled = g_copyingSeedOff;
    Put(button, 464, 515, WidthOf(g_copyingSeed), HeightOf(g_copyingSeed));
    return Finished(chooser, button);
}
void Hide(Button* button) { Hide(As<StoneButton>(button)); }

void PlacePackets(SeedChooser* chooser) {
    std::memset(chooser->packets, 0, sizeof chooser->packets);
    for (int kind = 0; kind < kPlants; ++kind) {
        SeedPacket& packet = chooser->packets[kind];
        packet.type = static_cast<PlantKind>(kind);
        SeedChooser_PlaceInChoice(chooser, packet.type, &packet.x, &packet.y);
        packet.fromX = packet.toX = packet.x;
        packet.fromY = packet.toY = packet.y;
        packet.state = static_cast<int>(packet.type == PlantKind::Imitater ? PacketPlace::UnderButton : PacketPlace::InChoice);
        packet.copied = PlantKind::None;
    }
}
// In a later round of a survival those that were still loading go on with it.
void TakeOverLoading(SeedChooser* chooser) {
    Bank* const bank = chooser->board->bank;
    for (int slot = 0; slot < bank->count; ++slot) {
        const Packet& before = bank->packets[slot];
        SeedPacket& packet = chooser->packets[static_cast<int>(before.type)];
        packet.recharging = before.waiting;
        packet.recharged = before.waited;
    }
    bank->count = 0;
}
// Has the player seen as much of the adventure as the almanac and the shop need?
bool HasCome(const Player* player, int level) { return player && (player->finished > 0 || player->level >= level); }
}  // namespace

SeedChooser* SeedChooser_Construct(void* place) {
    SeedChooser* const chooser = static_cast<SeedChooser*>(place);
    Widget_Construct(AsWidget(chooser));
    SetTable(chooser, table::kSeedChooser);
    App* const app = g_newRecordsApp;
    chooser->app = app;
    chooser->board = app->board;
    AsWidget(chooser)->cutsToSize = false;
    chooser->inFlight = chooser->chosen = 0;
    chooser->pointerX = chooser->pointerY = -1;
    chooser->state = chooser->stateTime = 0;
    chooser->toolTip = NewToolTip();
    chooser->pointed = PlantKind::None;

    chooser->start = NewStart();
    chooser->menu = NewMenuButton();
    chooser->random = NewRandomButton(app);
    chooser->showLawn = NewSmall(chooser, kShowLawn, GameText(0x6F8F08), 22, 561);
    if (!Intro_IsNextRound(chooser->board->intro)) Hide(chooser->showLawn);
    chooser->store = NewSmall(chooser, kStore, GameText(0x6F8F14), 680, 572);
    chooser->almanac = NewSmall(chooser, kAlmanac, GameText(0x6F8F24), 560, 572);
    chooser->copying = NewCopyingButton(chooser);
    if (!HasCome(app->player, kAlmanacLevel)) Hide(chooser->almanac);
    if (!HasCome(app->player, kStoreLevel) && !(app->player && app->player->storeKnown)) Hide(chooser->store);

    PlacePackets(chooser);
    if (Intro_IsNextRound(chooser->board->intro)) TakeOverLoading(chooser);
    if (app->mode == Mode::Picture) {  // the starfruit is chosen already
        SeedPacket& star = chooser->packets[static_cast<int>(PlantKind::Starfruit)];
        star.x = star.fromX = star.toX = Board_SeedSlotX(chooser->board, 0);
        star.y = star.fromY = star.toY = 8;
        star.state = static_cast<int>(PacketPlace::InBank);
        star.slot = 0;
        ++chooser->chosen;
    }
    if (app->mode == Mode::Adventure && HasFinished(app->player)) SeedChooser_DaveChooses(chooser);
    SeedChooser_ImitaterButton(chooser);
    return chooser;
}
REPLACE(0x491B50, 4, SeedChooser_Construct, s0)

void SeedChooser_Destruct(SeedChooser* chooser) {
    SetTable(chooser, table::kSeedChooser);
    for (Button* button : {chooser->start, chooser->random, chooser->showLawn, chooser->almanac, chooser->copying, chooser->store}) Delete(button);
    DeleteToolTip(chooser->toolTip);
    Delete(chooser->menu);
    Widget_Destruct(AsWidget(chooser));
}
REPLACE_VOID(0x492BE0, 0, SeedChooser_Destruct, ecx)

SeedChooser* SeedChooser_Delete(SeedChooser* chooser, int how) { return EndAndFree(chooser, how, SeedChooser_Destruct); }
REPLACE(0x492670, 4, SeedChooser_Delete, ecx, s0)
}  // namespace pvzre
