// The choice of plants: what may be chosen, the questions before the start, buttons and keys (re/seed_choice.md, re/intro.md).
#include "framework/tables/game_tables.h"
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "game/app/app_originals.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
int App_SeedsKnown(App* app);
bool App_IsFirstAdventure(App* app);
bool Board_NextPlant(Board* board, Plant** at);
bool Intro_IsNextRound(Intro* intro);
void SeedChooser_FillRandom(SeedChooser* chooser);
void SeedChooser_FillSeedBank(SeedChooser* chooser);
PlantKind SeedChooser_SeedAt(SeedChooser* chooser, int x, int y);

namespace {
constexpr int kYes = 1000, kLooksAtLawn = 1, kLawnShown = 100, kLawnEnds = 250;
enum Buttons { kStart = 100, kAlmanac = 103, kMenu = 104, kStore = 105 };
bool Usable(const Button* button) { return button->pointed && !button->disabled && !button->hidden; }
}  // namespace

bool Button_IsUsable(Button* button) { return Usable(button); }
REPLACE(0x44C810, 0, Button_IsUsable, eax)

// Not of use at the last stand: sun makers and what grows for nothing.
bool Seed_NotForNow(PlantKind plant) { return IsOneOf(plant, PlantKind::Sunflower, PlantKind::PuffShroom, PlantKind::SunShroom, PlantKind::SeaShroom, PlantKind::TwinSunflower); }
REPLACE(0x492D00, 0, Seed_NotForNow, eax)

bool SeedChooser_LockedInTrial(SeedChooser* chooser, PlantKind plant) { return App_IsTrial(chooser->app) && IsOneOf(plant, PlantKind::Squash, PlantKind::Threepeater); }
REPLACE(0x492D20, 0, SeedChooser_LockedInTrial, eax, edi)

// A row for the upgrades: after the adventure, or once one is bought. The spikerock is not asked for.
bool SeedChooser_ShowsUpgradeRow(SeedChooser* chooser) {
    App* const app = chooser->app;
    if (HasFinished(app->player) || app->player->bought[wares::kFirstPlant] > 0) return true;
    for (const PlantKind plant : {PlantKind::TwinSunflower, PlantKind::GloomShroom, PlantKind::Cattail, PlantKind::WinterMelon, PlantKind::GoldMagnet, PlantKind::CobCannon}) if (App_HasSeed(app, plant)) return true;
    return false;
}
REPLACE(0x492940, 0, SeedChooser_ShowsUpgradeRow, edi)

// The button of the copying plant: there when it is bought, off while it is chosen.
void SeedChooser_ImitaterButton(SeedChooser* chooser) {
    const bool there = App_HasSeed(chooser->app, PlantKind::Imitater);
    chooser->copying->hidden = !there;
    chooser->copying->disabled = !there || chooser->packets[static_cast<int>(PlantKind::Imitater)].state != static_cast<int>(PacketPlace::UnderButton);
}
REPLACE_VOID(0x494D40, 0, SeedChooser_ImitaterButton, edi)

// Is it in the bank, itself or copied?
bool SeedChooser_IsChosen(SeedChooser* chooser, PlantKind plant) {
    for (const SeedPacket& packet : chooser->packets)
        if (packet.state == static_cast<int>(PacketPlace::InBank) && (packet.type == plant || (packet.type == PlantKind::Imitater && packet.copied == plant))) return true;
    return false;
}
REPLACE(0x495330, 0, SeedChooser_IsChosen, ecx, edi)

// Why the plant does not suit the place, as bits; with the coffee bean chosen sleeping is no reason.
int SeedChooser_PlantFits(SeedChooser* chooser, PlantKind plant) {
    const int reasons = Board_PlantFitsScene(chooser->board, plant);
    return reasons & 1 && SeedChooser_IsChosen(chooser, PlantKind::CoffeeBean) ? reasons & ~1 : reasons;
}
REPLACE(0x492CC0, 4, SeedChooser_PlantFits, s0, esi)

bool SeedChooser_Warn(SeedChooser* chooser, const char* words) { return App_AskDialog(chooser->app, 28, g_textWarning, words, g_textYes, g_textChooseAgain, 1) == kYes; }
REPLACE(0x4939C0, 0, SeedChooser_Warn, ecx, eax)

bool SeedChooser_WavesHaveJack16(SeedChooser* chooser) {
    const Board* const board = chooser->board;
    for (int wave = 0; wave < board->waves; ++wave)
        for (const ZombieKind kind : board->plan[wave]) {
            if (kind == static_cast<ZombieKind>(-1)) break;
            if (kind == ZombieKind::Balloon) return true;
        }
    return false;
}
REPLACE(0x4939F0, 0, SeedChooser_WavesHaveJack16, eax)

bool SeedChooser_BoardHas43or26(SeedChooser* chooser) {
    for (Plant* plant = nullptr; Board_NextPlant(chooser->board, &plant);) if (IsOneOf(plant->type, PlantKind::Cattail, PlantKind::Cactus)) return true;
    return false;
}
REPLACE(0x493A40, 0, SeedChooser_BoardHas43or26, edi)

// Everything that could be missing, asked one after the other; the first "choose again" ends it, else the level starts.
void SeedChooser_CheckWarnings(SeedChooser* chooser) {
    App* const app = chooser->app;
    Board* const board = chooser->board;
    const auto has = [&](PlantKind plant) { return SeedChooser_IsChosen(chooser, plant); };
    const auto goesOn = [&](const char* words) { return SeedChooser_Warn(chooser, words); };
    if (app->mode == Mode::Picture && !has(PlantKind::Starfruit) && !goesOn(g_askPictureNeedsStar)) return;
    if (App_IsFirstAdventure(app) && board->level == 11 && !has(PlantKind::PuffShroom) && !goesOn(g_askNeedPuffShroom)) return;
    const auto nextRound = [&] { return Intro_IsNextRound(board->intro); };
    if (!has(PlantKind::Sunflower) && !has(PlantKind::TwinSunflower) && !has(PlantKind::SunShroom) && !nextRound() && app->mode != Mode::LastStand) {
        if (!goesOn(App_IsFirstAdventure(app) && board->level == 11 ? g_askNeedSunLevel11 : g_askNeedSun)) return;
    } else if (IsOneOf(board->scene, Scene::Pool, Scene::Fog) && !has(PlantKind::LilyPad) && !has(PlantKind::SeaShroom) && !has(PlantKind::TangleKelp) && !nextRound()) {
        if (!goesOn(App_IsFirstAdventure(app) && board->level == 21 ? g_askNeedLilyLevel21 : g_askNeedPoolPlant)) return;
    }
    if (IsOneOf(board->scene, Scene::Roof, Scene::RoofNight) && !has(PlantKind::FlowerPot) && !App_IsTrial(app) && App_SeedsKnown(app) > static_cast<int>(PlantKind::FlowerPot) && !goesOn(g_askNeedPot)) return;
    if (app->mode == Mode::Picture2 && !has(PlantKind::WallNut) && !goesOn(g_askPictureNeedsNut)) return;
    if (app->mode == Mode::Picture3 && !(has(PlantKind::Starfruit) && has(PlantKind::UmbrellaLeaf) && has(PlantKind::WallNut)) && !goesOn(g_askPictureNeedsThree)) return;
    if (SeedChooser_WavesHaveJack16(chooser) && !SeedChooser_BoardHas43or26(chooser) && !has(PlantKind::Cattail) && !has(PlantKind::Cactus) && !has(PlantKind::Blover) && !goesOn(g_askNeedAgainstFlying)) return;
    struct Pair { PlantKind on, upgrade; };
    for (const Pair pair : {Pair{PlantKind::Repeater, PlantKind::GatlingPea}, {PlantKind::MelonPult, PlantKind::WinterMelon}, {PlantKind::Sunflower, PlantKind::TwinSunflower}, {PlantKind::Spikeweed, PlantKind::Spikerock},
                            {PlantKind::KernelPult, PlantKind::CobCannon}, {PlantKind::MagnetShroom, PlantKind::GoldMagnet}, {PlantKind::FumeShroom, PlantKind::GloomShroom}, {PlantKind::LilyPad, PlantKind::Cattail}})
        if (!SeedChooser_UpgradeWarning(chooser, pair.upgrade, pair.on)) return;
    SeedChooser_FillSeedBank(chooser);
}
REPLACE_VOID(0x493C70, 0, SeedChooser_CheckWarnings, esi)

void SeedChooser_EndLawnView(SeedChooser* chooser) {
    if (chooser->state == kLooksAtLawn && chooser->stateTime > kLawnShown && chooser->stateTime <= kLawnEnds) chooser->stateTime = kLawnEnds + 1;
}
REPLACE_VOID(0x494C60, 0, SeedChooser_EndLawnView, ecx)

void SeedChooser_KeyDown(SeedChooser* chooser, int key) { Board_TypedCheat(chooser->board, key); }
REPLACE_VOID(0x4954E0, 4, SeedChooser_KeyDown, ecx, s0)

void SeedChooser_KeyChar(SeedChooser* chooser, int letter) {
    const char typed = static_cast<char>(letter);
    if (chooser->state == kLooksAtLawn && IsOneOf(typed, ' ', '\r', '\x1B')) SeedChooser_EndLawnView(chooser);
    else if (chooser->app->developer && typed == '\x1B') SeedChooser_FillRandom(chooser);
    else CallVirtual(chooser->board, &WidgetTable::KeyChar, letter);  // the board knows the typed words
}
REPLACE_VOID(0x495500, 4, SeedChooser_KeyChar, ecx, s0)

void SeedChooser_MouseUp(SeedChooser* chooser, int x, int y, int clicks) {
    static_cast<void>(x), static_cast<void>(y);
    if (clicks != 1) return;
    const auto press = [&](int number) { CallVirtual(chooser, &SeedChooserTable::ButtonReleased, number); };
    if (Usable(chooser->menu)) press(kMenu);
    else if (Usable(chooser->start)) press(kStart);
    else if (Usable(chooser->almanac)) press(kAlmanac);
    else if (Usable(chooser->store)) press(kStore);
}
REPLACE_VOID(0x494C90, 12, SeedChooser_MouseUp, ecx, s0, s1, s2)

// A hand over what can be clicked, else the arrow; left alone while a dialog is open or the shovel is explained.
void SeedChooser_UpdatePointer(SeedChooser* chooser) {
    App* const app = chooser->app;
    if (CallVirtual(app, &ProgramTable::GetDialogCount) || IsOneOf(chooser->board->intro->board->lesson, Lesson::TakeShovel, Lesson::ShovelTaken, Lesson::DigOn) || app->mode == Mode::Advert) return;
    PlantKind plant = SeedChooser_SeedAt(chooser, chooser->pointerX, chooser->pointerY);
    if (plant != PlantKind::None) {
        const SeedPacket& packet = chooser->packets[static_cast<int>(plant)];
        if (packet.state == static_cast<int>(PacketPlace::InBank) && packet.davesChoice) plant = PlantKind::None;
    }
    bool hand = false;
    if (chooser->takesMouse && chooser->state != kLooksAtLawn) {
        if (plant != PlantKind::None) hand = app->mode != Mode::LastStand || !Seed_NotForNow(plant);
        else for (const Button* const button : {chooser->random, chooser->showLawn, chooser->almanac, chooser->copying, chooser->store, chooser->menu, chooser->start}) hand = hand || Usable(button);
    }
    App_SetCursor(app, hand ? 1 : 0);
}
REPLACE_VOID(0x4936E0, 0, SeedChooser_UpdatePointer, eax)
}  // namespace pvzre
