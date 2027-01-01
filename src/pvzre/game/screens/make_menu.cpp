// The main menu: its stones, signs and pots as buttons, its animations and the two pages beside it (re/screens.md, re/screens_detail.md).
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/screens/make_shared.h"
#include "game/screens/menu_shared.h"

namespace pvzre {
void* AchievementsScreen_Construct(void* place, App* app);
void WidgetContainer_AddWidget(Widget* container, Widget* widget);
Animation* Reanim_AddToPool(Pool<Animation>* pool, int kind, float x, float y, int drawOrder);
struct ZombatarDialog;
ZombatarDialog* ZombatarDialog_Construct(ZombatarDialog* dialog, App* app);
namespace {
VARIABLE(Picture*, g_adventureStone, 0x72F814)
VARIABLE(Picture*, g_adventureStoneLit, 0x72F744)
VARIABLE(Picture*, g_gamesStone, 0x72F018)
VARIABLE(Picture*, g_gamesStoneLit, 0x72F284)
VARIABLE(Picture*, g_puzzlesStone, 0x72F848)
VARIABLE(Picture*, g_puzzlesStoneLit, 0x72EBE0)
VARIABLE(Picture*, g_survivalStone, 0x72F654)
VARIABLE(Picture*, g_survivalStoneLit, 0x72ED90)
VARIABLE(Picture*, g_facesSign, 0x72EFCC)
VARIABLE(Picture*, g_pedestal, 0x72EE04)
VARIABLE(Picture*, g_pedestalDown, 0x72F50C)
VARIABLE(Picture*, g_garden, 0x72EEEC)
VARIABLE(Picture*, g_gardenLit, 0x72F06C)
VARIABLE(Picture*, g_optionsPot, 0x72F0E4)
VARIABLE(Picture*, g_optionsPotLit, 0x72F18C)
VARIABLE(Picture*, g_helpPot, 0x72F1B4)
VARIABLE(Picture*, g_helpPotLit, 0x72F6D0)
VARIABLE(Picture*, g_quitPot, 0x72F030)
VARIABLE(Picture*, g_quitPotLit, 0x72EC5C)
VARIABLE(Picture*, g_storeKey, 0x72ECF8)
VARIABLE(Picture*, g_storeKeyLit, 0x72F4A8)
VARIABLE(Picture*, g_almanacBook, 0x72F490)
VARIABLE(Picture*, g_almanacBookLit, 0x72ECA4)
VARIABLE(Picture*, g_pageBack, 0x72F8BC)
VARIABLE(Picture*, g_pageBackLit, 0x72EED0)
VARIABLE(int, g_soundRollIn, 0x72ED70)
enum MenuButtonNumber { kStart = 100, kGames, kPuzzles, kOptions, kHelp, kQuit, kPlayer, kStore, kAlmanac, kGarden, kSurvival, kFaces, kFromFaces, kAchievements, kFromAchievements };
constexpr int kSelectorScreen = 0x65;  // the animation of the whole menu; clouds, flowers and grass are parts of it
constexpr int kRepeat = 0, kHold = 3, kBesideX = kScreenWidth;  // the menu waits beside the window and slides in

MenuButton* AsMenuButton(PictureButton* button) { return reinterpret_cast<MenuButton*>(button); }

PictureButton* NewButton(MainMenu* menu, int id, Picture* picture, Picture* lit) {
    OwnText noText(g_textNothing);
    PictureButton* const button = PictureButton_Make(id, &FieldAt<char>(menu, table::kButtonPart), &noText, nullptr, lit, picture, lit);
    return button;
}
// Until the menu has opened no button hears of the mouse.
PictureButton* Asleep(PictureButton* button) {
    button->takesMouse = false;
    return button;
}
MenuButton* NewStone(MainMenu* menu, int id, Picture* picture, Picture* lit, int height, const Spot (&corners)[4]) {
    PictureButton* const button = Asleep(NewButton(menu, id, picture, lit));
    Put(button, kBesideX, 0, WidthOf(picture), height);
    button->cutsToSize = false;
    for (int i = 0; i < 4; ++i) button->corners[i] = corners[i];
    button->hasCorners = true;
    return AsMenuButton(button);
}
MenuButton* NewPot(MainMenu* menu, int id, Picture* picture, Picture* lit, int widerBy, int higherBy, int pictureX, int pictureY) {
    PictureButton* const button = Asleep(NewButton(menu, id, picture, lit));
    Put(button, kBesideX, 0, WidthOf(picture) + widerBy, HeightOf(picture) + higherBy);
    button->hidden = true;
    button->pictureX = pictureX;
    button->pictureY = pictureY;
    return AsMenuButton(button);
}
MenuButton* NewThing(MainMenu* menu, int id, Picture* picture, Picture* lit, int x, int y) {
    PictureButton* const button = Asleep(NewButton(menu, id, picture, lit));
    Put(button, x, y, WidthOf(picture), HeightOf(picture));
    return AsMenuButton(button);
}
MenuButton* NewPedestal(MainMenu* menu) {
    PictureButton* const button = Asleep(NewButton(menu, kAchievements, g_pedestal, g_pedestalDown));
    Put(button, 820, menu->app->height - Image_GetHeight(g_pedestal) - 35, Image_GetWidth(g_pedestal), Image_GetHeight(g_pedestal));
    button->cutsToSize = false;
    button->hidden = false;
    return AsMenuButton(button);
}
void MakeButtons(MainMenu* menu) {
    menu->adventure = NewStone(menu, kStart, g_adventureStone, g_adventureStoneLit, 125, {{7, 1}, {328, 30}, {314, 125}, {1, 78}});
    menu->adventure->locked = true;
    menu->games = NewStone(menu, kGames, g_gamesStone, g_gamesStoneLit, 130, {{4, 2}, {312, 51}, {296, 130}, {7, 77}});
    menu->puzzles = NewStone(menu, kPuzzles, g_puzzlesStone, g_puzzlesStoneLit, 121, {{2, 0}, {281, 55}, {268, 121}, {3, 60}});
    menu->survival = NewStone(menu, kSurvival, g_survivalStone, g_survivalStoneLit, 124, {{7, 1}, {267, 62}, {257, 124}, {7, 57}});
    PictureButton* const faces = Asleep(NewButton(menu, kFaces, g_blank, g_blank));
    Put(faces, 0, 0, Image_GetWidth(g_facesSign), Image_GetHeight(g_facesSign));
    faces->cutsToSize = false;
    faces->hidden = true;
    menu->faces = AsMenuButton(faces);
    menu->achievements = NewPedestal(menu);
    PictureButton* const garden = Asleep(NewButton(menu, kGarden, g_garden, g_gardenLit));
    Put(garden, kBesideX, 0, 130, 130);
    garden->cutsToSize = false;
    menu->garden = AsMenuButton(garden);
    menu->options = NewPot(menu, kOptions, g_optionsPot, g_optionsPotLit, 0, 23, 0, 15);
    menu->help = NewPot(menu, kHelp, g_helpPot, g_helpPotLit, 0, 33, 0, 30);
    menu->quit = NewPot(menu, kQuit, g_quitPot, g_quitPotLit, 10, 10, 5, 5);
    PictureButton* const player = Asleep(NewButton(menu, kPlayer, g_blank, g_blank));
    Put(player, kBesideX, 0, 250, 30);
    player->hidden = true;
    menu->changePlayer = AsMenuButton(player);
    menu->overlay = NewOverlay(menu);
    Put(menu->overlay, kBesideX, 0, kScreenWidth, kScreenHeight);
    menu->store = NewThing(menu, kStore, g_storeKey, g_storeKeyLit, 1205, 484);
    menu->almanac = NewThing(menu, kAlmanac, g_almanacBook, g_almanacBookLit, 1127, 428);
    PictureButton* const back = NewButton(menu, kFromAchievements, g_pageBack, g_pageBackLit);
    Put(back, menu->app->width - 150, 455, WidthOf(g_pageBack), HeightOf(g_pageBack));
    menu->fromAchievements = AsMenuButton(back);
}

// The same animation again and again, each time another part of it.
Animation* NewPart(MainMenu* menu) { return Reanim_AddToPool(menu->app->effects->animations, kSelectorScreen, 0.5f, 0.5f, 0); }
struct NumberedName : MadeText { NumberedName(const char* pattern, int number) { Text_Format(this, pattern, number); } };
Animation* MakeGround(MainMenu* menu) {
    Animation* const body = NewPart(menu);
    Reanim_PlayAndStart(body, GameText(0x6EE8E0), kHold, 0, 30);
    Reanim_SetGroupByPrefix(body, GameText(0x6EE8EC), -1);
    Reanim_SetGroupByPrefix(body, GameText(0x6ED300), -1);
    Reanim_SetTrackGroup(body, GameText(0x6EE8F4), 1);
    menu->animation = body->id;
    menu->sign = kSignOpens;
    int first, count;  // what hangs on it follows the last picture of the falling sign
    Reanim_SetTrackRange(body, g_partSignFalls, &first, &count);
    body->baseFrame = first + count - 1;
    return body;
}
// Some are on their way already, the others wait.
void MakeCloud(MainMenu* menu, int number) {
    constexpr int kTogether = 8001, kMoving = 6000;
    Animation* const cloud = NewPart(menu);
    NumberedName name(GameText(0x6EE914), number < 2 ? number + 1 : number + 2);  // there is no third one
    Reanim_PlayAndStart(cloud, Letters(&name), kHold, 0, 0);
    menu->clouds[number] = cloud->id;
    int& pause = menu->cloudPauses[number];
    pause = RandomBelow(kTogether) - kMoving;
    cloud->rate = 0;
    if (pause >= 0) return;
    cloud->at = static_cast<float>(-pause / static_cast<double>(kMoving));
    cloud->rate = 0.5f;
    pause = 0;
}
void MakeFlower(MainMenu* menu, int number, Animation* ground) {
    Animation* const flower = NewPart(menu);
    NumberedName name(GameText(0x6EE924), number + 1);
    Reanim_PlayAndStart(flower, Letters(&name), kHold, 0, 0);
    flower->rate = 0;
    Reanim_AttachTo(flower, ground, g_menuRight);
    flower->hanging = false;  // the menu updates it itself
    menu->flowers[number] = flower->id;
}
void MakeGrass(MainMenu* menu) {
    Animation* const grass = NewPart(menu);
    Reanim_PlayAndStart(grass, g_partGrass, kRepeat, 0, 6);
    grass->rate = 0;
    menu->grass = grass->id;
    menu->grassPause = 50;
}
}  // namespace

void* MainMenu_Construct(void* place, App* app) {
    MainMenu* const menu = static_cast<MainMenu*>(place);
    Widget_Construct(AsWidget(menu));
    SetScreenTables(menu, table::kMenu, table::kMenuButtons);
    LoadPictures(GameText(0x6EE8CC));
    menu->app = app;
    menu->level = 1;
    menu->loading = menu->hasTrophy = false;
    menu->toolTip = NewToolTip();
    MakeButtons(menu);
    PlayUnlessOn(app->music, Tune::Menu);
    menu->starting = menu->gamesLocked = menu->puzzlesLocked = menu->survivalLocked = menu->showsAll = menu->neverPlayed = false;
    menu->startTime = 0;
    menu->leaves = 0;

    Animation* const ground = MakeGround(menu);
    for (int i = 0; i < 6; ++i) MakeCloud(menu, i);
    for (int i = 0; i < 3; ++i) MakeFlower(menu, i, ground);
    MakeGrass(menu);
    GameSelector_SyncPlayer(menu, false);
    PlaySample(app, g_soundRollIn);
    menu->slideTime = menu->slideFromX = menu->slideFromY = menu->slideToX = menu->slideToY = 0;

    const int height = app->height;
    constexpr std::size_t kFacesSize = 0x1A0, kAchievementsSize = 0xD0;
    Widget* const faces = reinterpret_cast<Widget*>(ZombatarDialog_Construct(static_cast<ZombatarDialog*>(Library_New(kFacesSize)), app));
    menu->faceMaker = faces;
    Put(faces, 2 * kScreenWidth, 0, app->width, height);
    Widget* const achievements = static_cast<Widget*>(AchievementsScreen_Construct(Library_New(kAchievementsSize), app));
    menu->achievementsPage = achievements;
    CallVirtual<void>(achievements, slot::Move, kScreenWidth, height);
    for (void* part : std::initializer_list<void*>{menu->adventure, menu->games, menu->puzzles, menu->options, menu->quit, menu->help, menu->store, menu->almanac, menu->survival,
            menu->garden, menu->changePlayer, menu->faces, faces, menu->achievements, achievements, menu->fromAchievements, menu->overlay})
        WidgetContainer_AddWidget(AsWidget(menu), static_cast<Widget*>(part));
    return menu;
}
REPLACE(0x44D1F0, 8, MainMenu_Construct, s0, s1)

void MainMenu_Destruct(MainMenu* menu) {
    SetScreenTables(menu, table::kMenu, table::kMenuButtons);
    WidgetContainer_RemoveAll(AsWidget(menu), true, true);
    Widget_Destruct(AsWidget(menu));
}
REPLACE_VOID(0x44E690, 0, MainMenu_Destruct, ecx)

MainMenu* MainMenu_Delete(MainMenu* menu, int how) { return EndAndFree(menu, how, MainMenu_Destruct); }
REPLACE(0x44E670, 4, MainMenu_Delete, ecx, s0)
}  // namespace pvzre
