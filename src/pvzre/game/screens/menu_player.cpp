// The main menu for the present player: what is open, the trophy, and the achievements that follow from the record (re/screens_detail.md).
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_records.h"
#include "game/screens/menu_shared.h"

namespace pvzre {
bool App_KnowsGarden(App* app);
bool Achievements_Unlock(const int* which, App* app, const bool* show);
void Zombatar_ShowFirstPage(void* dialog);
void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group);
Text* Text_FormatCount(Text* result, int count, const char* one, const char* many);
void ToolTip_SetBody(ToolTip* tip, const Text* text);
void App_PreloadForPlayer(App* app);

namespace {
enum { kPictureColour = 5, kLeaves = 82, kLeavesOrder = 400000, kAlmanacLevel = 15, kStoreLevel = 25, kGardenLevel = 45 };
enum Achieved { kAdventure = 0, kAllTrophies = 1, kAllUpgrades = 6, kSecondAdventure = 10, kTallTree = 18 };
const Colour kDark = {128, 128, 128, 255};

void Open(PictureButton* button, bool open) {
    button->disabled = !open;
    button->visible = open;
}
void ShowStone(PictureButton* button, Picture* lit, bool locked) {
    button->pictureOver = button->pictureDown = lit;
    CallVirtual(button, &WidgetTable::SetColor, kPictureColour, locked ? &kDark : &g_white);
}
void ColourTrack(AnimationTrack& track, PictureButton* button) {
    const int* const colour = CallVirtual<const int*>(button, &WidgetTable::GetColorOr, kPictureColour);
    for (int part = 0; part < 4; ++part) track.colour[part] = colour[part];
}
void Slide(MainMenu* menu, int x, int y) {
    menu->slideTime = kMenuSlide;
    menu->slideFromX = menu->place.x;
    menu->slideFromY = menu->place.y;
    menu->slideToX = x;
    menu->slideToY = y;
}
void ToFront(MainMenu* menu, void* page) { CallVirtual(menu->manager, &ContainerTable::SetFocus, page); }
void Achieve(App* app, int which) {
    const bool show = true;
    Achievements_Unlock(&which, app, &show);
}
bool HasAllUpgrades(App* app) {
    bool all = true;
    for (int plant = static_cast<int>(PlantKind::GatlingPea); plant <= static_cast<int>(PlantKind::Imitater); ++plant)
        if (!(plant == static_cast<int>(PlantKind::GatlingPea) ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, static_cast<PlantKind>(plant)))) all = false;
    return all;
}
}  // namespace

void GameSelector_PlaceButtons(MainMenu* menu) {
    App* const app = menu->app;
    const Player* const player = app->player;
    const bool almanac = (player && (player->finished > 0 || player->level >= kAlmanacLevel)) || menu->showsAll;
    const bool store = (player && (player->finished > 0 || player->storeKnown || player->level >= kStoreLevel)) || menu->showsAll;
    const bool garden = App_KnowsGarden(app) || menu->showsAll;
    Open(menu->almanac, almanac);
    Open(menu->store, store);
    Open(menu->faces, true);
    Animation* const body = AnimationOf(menu, menu->animation);
    Reanim_SetGroupByPrefix(body, g_menuShadow, almanac || store ? 0 : -1);  // of the book, the key, or both
    if (almanac || store) TrackOf(body, g_menuShadow).picture = almanac && store ? nullptr : almanac ? g_menuAlmanacShadow : g_menuKeyShadow;
    Open(menu->garden, garden);
    ShowStone(menu->games, g_menuGamesLit, menu->gamesLocked);
    ShowStone(menu->puzzles, g_menuPuzzlesLit, menu->puzzlesLocked);
    ShowStone(menu->survival, g_menuSurvivalLit, menu->survivalLocked);
    ColourTrack(TrackOf(body, g_menuGames), menu->games);
    ColourTrack(TrackOf(body, g_menuPuzzles), menu->puzzles);
    ColourTrack(TrackOf(body, g_menuSurvival), menu->survival);
    Reanim_SetGroupByPrefix(body, menu->neverPlayed ? g_menuPrefixAdventure : g_menuPrefixStart, -1);
    menu->adventure->picture = menu->neverPlayed ? g_menuStartPicture : g_menuAdventurePicture;
    menu->adventure->pictureOver = menu->adventure->pictureDown = menu->neverPlayed ? g_menuStartLit : g_menuAdventureLit;
}
REPLACE_VOID(0x44E6F0, 0, GameSelector_PlaceButtons, esi)

void GameSelector_AddLeaves(MainMenu* menu) { menu->leaves = Effects_AddParticles(menu->app->effects->particles, 885, 380, kLeavesOrder, kLeaves)->id; }
REPLACE_VOID(0x44EB50, 0, GameSelector_AddLeaves, edi)

void GameSelector_SyncTrophies(MainMenu* menu) {
    App* const app = menu->app;
    const Player* const player = app->player;
    if (!player) return;
    if (player->finished > 0) Achieve(app, kAdventure);
    if (App_AllTrophies(app)) Achieve(app, kAllTrophies);
    if (player->finished >= 2 || (player->finished == 1 && player->level >= g_secondAdventureLevel)) Achieve(app, kSecondAdventure);
    if (player->best[static_cast<int>(Mode::Tree)] >= 100) Achieve(app, kTallTree);
    if (HasAllUpgrades(app)) Achieve(app, kAllUpgrades);
}
REPLACE_VOID(0x44EED0, 4, GameSelector_SyncTrophies, s0)

void GameSelector_SyncPlayer(void* screen, bool changed) {
    MainMenu* const menu = static_cast<MainMenu*>(screen);
    App* const app = menu->app;
    if (changed) {
        menu->loading = true;
        {
            const OwnText foot(g_textNothing), words(g_textNothing), heading(g_textLoading);
            CallVirtual(app, &ProgramTable::ShowDialogText, kMenuLoading, true, &heading, &words, &foot, 0);
        }
        CallVirtual(app, &ProgramTable::DrawDirtyStuff);
        App_PreloadForPlayer(app);
        CallVirtual(app, &ProgramTable::CloseDialog, kMenuLoading);
        menu->loading = false;
    }
    if (Particles* const leaves = app->effects->particles->systems.Find(menu->leaves)) {
        ParticleSystem_End(leaves);
        menu->leaves = 0;
    }
    const Player* const player = app->player;
    const bool finished = player && player->finished > 0;
    menu->level = player ? player->level : 1;
    menu->neverPlayed = !player || (menu->level < 2 && !finished);
    menu->gamesLocked = !player || (!finished && player->unlockedGames <= 0);
    menu->puzzlesLocked = !player || (!finished && player->unlockedPuzzles <= 0);
    menu->survivalLocked = !player || (!finished && player->unlockedSurvival <= 0);
    const bool trial = player && App_IsTrial(app);
    if (trial) menu->puzzlesLocked = menu->survivalLocked = true;
    menu->hasTrophy = finished && !trial;
    if (menu->hasTrophy && menu->sign != kSignOpens) GameSelector_AddLeaves(menu);
    GameSelector_PlaceButtons(menu);
    for (bool& met : g_zombiesMet) met = false;
    g_moreFlowersAsked = false;
    GameSelector_SyncTrophies(menu);
}
REPLACE_VOID(0x44EB90, 4, GameSelector_SyncPlayer, ecx, s0)

void GameSelector_ShowTrophyToolTip(MainMenu* menu) {
    App* const app = menu->app;
    if (!app->player || app->player->finished <= 0 || CallVirtual<void*>(app, &ProgramTable::GetDialog, kMenuLoading)) return;
    const auto show = [&](const Text& words, int x, int y) {
        ToolTip* const tip = menu->toolTip;
        ToolTip_SetBody(tip, &words);
        tip->x = x;
        tip->y = y;
    };
    const auto overTrophy = [&] {
        const int x = app->windows->mouseX, y = app->windows->mouseY;
        return x >= 50 && x < 135 && y >= 250 && y < 475;
    };
    if (menu->hasTrophy && overTrophy()) {
        if (App_AllTrophies(app)) {
            MadeText words;
            Text_FormatCount(&words, app->player->finished, g_tipGold, g_tipGoldMany);
            show(words, 32, 510);
        } else {
            const OwnText words(g_tipSilver);
            show(words, 20, 495);
        }
        menu->toolTip->shown = true;
        return;
    }
    menu->toolTip->shown = false;
    if (menu->toolTip->blinks > 0) --menu->toolTip->blinks;
}
REPLACE_VOID(0x44F780, 4, GameSelector_ShowTrophyToolTip, s0)

// The first time in the garden: a lesson.
bool GameSelector_NoGardenYet(MainMenu* menu) {
    const Player* const player = menu->app->player;
    return !(player && player->finished > 0) && player->level == kGardenLevel && player->potCount == 0;
}
REPLACE(0x450EB0, 0, GameSelector_NoGardenYet, eax)

void GameSelector_StartSlide(MainMenu* menu, int x, int y) { Slide(menu, x, y); }
REPLACE_VOID(0x451A60, 0, GameSelector_StartSlide, eax, ecx, edx)

void GameSelector_SlideZombatar(MainMenu* menu) {
    Zombatar_ShowFirstPage(menu->faceMaker);
    Slide(menu, -1600, 0);
    ToFront(menu, menu->faceMaker);
}
REPLACE_VOID(0x451A90, 0, GameSelector_SlideZombatar, esi)

void GameSelector_SlideRight(MainMenu* menu) {
    Slide(menu, -800, 0);
    ToFront(menu, menu);
}
REPLACE_VOID(0x451AE0, 0, GameSelector_SlideRight, eax)

// Down to the achievements.
void GameSelector_SlideBack(MainMenu* menu) {
    Slide(menu, -800, -menu->app->height);
    ToFront(menu, menu->achievementsPage);
}
REPLACE_VOID(0x451B20, 0, GameSelector_SlideBack, eax)
}  // namespace pvzre
