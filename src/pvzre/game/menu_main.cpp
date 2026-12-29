// The main menu lives: what moves by itself, keys, clicks and buttons (re/screens.md, re/screens_detail.md).
#include <cmath>
#include "game/menu_shared.h"

namespace pvzre {
bool Achievements_Unlock(const int* which, App* app, const bool* show);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
void App_CloseMainMenu(App* app);
bool App_HasSavedLevel(App* app);
void App_PlaySoundGroup(App* app, int kind);
bool App_SaveNow(App* app);
Text* App_SavedLevelName(Text* result, int player, Mode mode);
void App_StartMode(App* app, Mode mode, bool looksForSaved);
bool App_Tree100(App* app);
bool App_Tree500(App* app);
bool App_Tree1000(App* app);
void GameApp_ShowUserDialog(App* app);
void GameSelector_SlideBack(MainMenu* menu);
void GameSelector_SlideRight(MainMenu* menu);
void GameSelector_SlideZombatar(MainMenu* menu);
void GameSelector_StartSlide(MainMenu* menu, int x, int y);
bool Input_TypedMatches(TypedWord* word, char key);
void Music_Stop(Music* music);
void Music_PlayIfOther(Music* music, int tune);
void Reanim_SetTrackGroup(Animation* animation, const char* track, int group);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void StoreScreen_StartWithLine(StoreScreen* store, int line);
void ZenGarden_NewDay(Garden* garden);
void ZenGarden_StartLesson(Garden* garden);
ORIGINAL(0x525AF0, void, Particles_UpdateSystem, (Particles* system), STACK(0))
void WidgetManager_RefreshMouse(WidgetManager* manager);
ORIGINAL(0x455A80, void, App_ShowCreateUserDialog, (App* app), REG(edi, 0))
ORIGINAL(0x4511A0, void, Player_MakeReadyPlayers, (MainMenu* menu), REG(ecx, 0))
ORIGINAL(0x4583F0, void, App_AskQuit, (App* app), REG(ecx, 0))
ORIGINAL(0x454F70, void, GameApp_ShowAvatarTermsDialog, (App* app), REG(esi, 0))

namespace {
enum MenuButtonNumber { kStart = 100, kGames, kPuzzles, kOptions, kHelp, kQuit, kPlayer, kStore, kAlmanac, kGarden, kSurvival, kFaces, kFromFaces, kAchievements, kFromAchievements };
enum { kPictureColour = 5, kOkOnly = 4, kDialog = 48, kNewPlayerDialog = 30, kLaughAt = 125, kStartsAfter = 450, kHand = 110, kOnce = 3, kTuneChoice = 6, kTuneShop = 7, kKeepsSpot = 1001 };
constexpr float kSignRate = 30;
const Colour kDark = {128, 128, 128, 255};

bool HasFinished(const App* app) { return app->player && app->player->finished > 0; }
void Tell(App* app, const char* heading, const char* words) { App_AskDialog(app, kDialog, heading, words, g_askOk, g_textNothing, kOkOnly); }
void SwitchOver(bool& flag) { flag = !flag; }

// After the hand has come out of the grave: the level, or what comes before it.
void LeaveForAdventure(MainMenu* menu) {
    App* const app = menu->app;
    App_CloseMainMenu(app);
    if (app->mode == Mode::Adventure && !HasFinished(app) && menu->level == 1 && !App_HasSavedLevel(app)) App_StartMode(app, Mode::Credits, false);
    else if (app->player->storeOpensOnce && menu->level == 35) {
        StoreScreen* const store = GameApp_ShowStoreScreen(app);
        StoreScreen_StartWithLine(store, 601);
        ShowDialog(store);
        App_StartMode(app, Mode::Adventure, false);
    } else if (GameSelector_NoGardenYet(menu)) {
        App_StartMode(app, Mode::Garden, false);
        ZenGarden_StartLesson(app->garden);
    } else App_StartMode(app, Mode::Adventure, true);
}

void SignFalls(MainMenu* menu, Animation* body) {
    Reanim_PlayAndStart(body, g_partSignFalls, kOnce, 0, kSignRate);
    menu->sign = kSignFalls;
}

// The menu has opened: its buttons take over from the pictures.
void EndOpening(MainMenu* menu, Animation* body) {
    App* const app = menu->app;
    for (const char* const track : {g_menuAdventure, g_menuStart, g_menuGames, g_menuPuzzles, g_menuSurvival}) Reanim_SetTrackGroup(body, track, -1);
    for (MenuButton* const button : {menu->adventure, menu->games, menu->puzzles, menu->survival, menu->garden, menu->quit, menu->options, menu->help, menu->changePlayer, menu->achievements}) button->locked = false;
    for (MenuButton* const button : {menu->adventure, menu->games, menu->puzzles, menu->survival, menu->garden, menu->quit, menu->options, menu->help, menu->store, menu->almanac, menu->faces, menu->changePlayer, menu->achievements}) button->takesPointer = true;
    if (!app->player) {
        App_ShowCreateUserDialog(app);
        if (g_developer) Player_MakeReadyPlayers(menu);
        menu->sign = kSignWaits;
    } else SignFalls(menu, body);
    if (menu->hasTrophy) GameSelector_AddLeaves(menu);
    if (app->player && app->player->finishedOnce) {
        app->player->finishedOnce = 0;
        App_SaveNow(app);
        Tell(app, g_headingAdventureDone, g_textAdventureDone);
    }
}

void MoveClouds(MainMenu* menu) {
    for (int cloud = 0; cloud < 6; ++cloud) {
        Animation* const animation = AnimationOf(menu, menu->clouds[cloud]);
        int& pause = menu->cloudPauses[cloud];
        if (pause > 0) {
            if (--pause != 0) continue;
            animation->loops = 0;
            animation->at = 0;
            animation->rate = 0.5f;
        } else if (animation->loops > 0) pause = RandomBelow(2001) + 2000;
    }
}

AnimationFrame PlaceOf(Animation* body, const char* track) {
    AnimationFrame frame = {-10000, -10000, -10000, -10000, -10000, -10000, -10000, -10000, nullptr, nullptr, g_textNothing};
    Reanim_TrackState(body, Reanim_TrackNumber(body, track), &frame);
    return frame;
}
void MoveGrass(MainMenu* menu, Animation* body) {
    Animation* const grass = AnimationOf(menu, menu->grass);
    Reanim_Update(grass);
    const AnimationFrame ground = PlaceOf(body, g_menuRight);
    grass->moveX = static_cast<float>(menu->x + 800 + ground.x - 71.0);
    grass->moveY = static_cast<float>(ground.y - 41.0);
    if (--menu->grassPause != 0) return;
    const float rate = RandomFloatBelow(9) + 3.0f;
    Reanim_PlayAndStart(grass, g_partGrass, 0, 20, rate);
    menu->grassPause = RandomBelow(201) + 200;
}
}  // namespace

// Puts a button where a part of the movement is.
void MainMenu_TrackOffset(MainMenu* menu, MenuButton* button, const char* track, float x, float y) {
    const AnimationFrame frame = PlaceOf(AnimationOf(menu, menu->animation), track);
    button->x = static_cast<int>(frame.x + x);
    button->y = static_cast<int>(frame.y + y);
}
REPLACE_VOID(0x450360, 12, MainMenu_TrackOffset, eax, edi, s0, s1, s2)

void MainMenu_Update(MainMenu* menu) {
    Widget_Update(menu);
    CallVirtual<void>(menu, 0x44);  // to be drawn
    GameSelector_ShowTrophyToolTip(menu);
    if (menu->slideTime > 0) {
        const int y = Curve_WholeNumber(kMenuSlide, 0, menu->slideTime, menu->slideFromY, menu->slideToY, kSmoothCurve);
        MoveTo(menu, Curve_WholeNumber(kMenuSlide, 0, menu->slideTime, menu->slideFromX, menu->slideToX, kSmoothCurve), y);
        --menu->slideTime;
    }
    App* const app = menu->app;
    ZenGarden_NewDay(app->garden);
    if (Particles* const leaves = app->effects->particles->systems.Find(menu->leaves)) Particles_UpdateSystem(leaves);
    if (menu->starting) {
        if (++menu->startTime > kStartsAfter) return LeaveForAdventure(menu);
        CallVirtual<void>(menu->adventure, 0x88, kPictureColour, menu->startTime % 20 < 10 ? &kDark : &g_white);
        if (menu->startTime == kLaughAt) PlaySample(app, g_soundLaugh);
    }
    Animation* const body = AnimationOf(menu, menu->animation);
    if (menu->sign == kSignOpens) {
        if (menu->manager) WidgetManager_RefreshMouse(AsManager(menu->manager));
        if (body->loops > 0) EndOpening(menu, body);
    } else if (menu->sign == kSignWaits) {
        if (!CallVirtual<void*>(app, 0x124, kNewPlayerDialog)) SignFalls(menu, body);
    } else if (menu->sign == kSignFalls && body->loops > 0) menu->sign = kSignHangs;

    MoveClouds(menu);
    Reanim_Update(body);
    MoveGrass(menu, body);
    for (const std::uint32_t cloud : menu->clouds) Reanim_Update(AnimationOf(menu, cloud));
    if (Animation* const hand = app->effects ? app->effects->animations->Find(menu->hand) : nullptr) Reanim_Update(hand);

    const auto place = [&](MenuButton* button, const char* track, float x, float y) { MainMenu_TrackOffset(menu, button, track, x, y); };
    place(menu->adventure, menu->neverPlayed ? g_menuStart : g_menuAdventure, 800, 0);
    place(menu->games, g_menuGames, 800, 0);
    place(menu->survival, g_menuSurvival, 800, 0);
    place(menu->puzzles, g_menuPuzzles, 800, 0);
    place(menu->garden, g_menuRight, 900, 360);
    place(menu->options, g_menuRight, 1294, 434);
    place(menu->help, g_menuRight, 1444, 469);
    place(menu->quit, g_menuRight, 1376, 458);
    place(menu->almanac, g_menuRight, 1056, 387);
    place(menu->store, g_menuRight, 1134, 441);
    place(menu->faces, g_menuSignMaker, 824, 10);
    place(menu->changePlayer, g_menuSignPlayer, 800, 0);
    place(menu->achievements, g_menuLeft, 820, 480);
    const auto lit = [&](MenuButton* button, const char* track, void* picture) { TrackOf(body, track).picture = button->over || button->down ? picture : nullptr; };
    lit(menu->faces, g_menuSignMaker, g_menuSignMakerDown);
    lit(menu->changePlayer, g_menuSignPlayer, g_menuSignPlayerDown);
}
REPLACE_VOID(0x44F950, 0, MainMenu_Update, ecx)

void MainMenu_Added(MainMenu* menu, void* manager) {
    WidgetContainer_AddedToManager(AsWidget(menu), AsManager(manager));
    MoveTo(menu, -800, 0);
}
REPLACE_VOID(0x450400, 4, MainMenu_Added, ecx, s0)

// The hidden words: each switches a look on and off.
void MainMenu_KeyDown(MainMenu* menu, int key) {
    App* const app = menu->app;
    int word = 0;
    while (word < 10 && !Input_TypedMatches(app->typedWords[word], static_cast<char>(key))) ++word;
    const auto grown = [&](bool tall) {
        if (!tall) PlaySample(app, g_soundBuzzer);
        return tall;
    };
    switch (word) {
        case 0: PlayGroup(*app, 9); break;
        case 1:
        case 2: {
            PlayGroup(*app, 78);
            SwitchOver(app->moustaches);
            const int which = 19;
            const bool show = false;
            Achievements_Unlock(&which, app, &show);
            break;
        }
        case 3:
        case 4:
            PlayGroup(*app, 16);
            SwitchOver(app->trickedOut);
            break;
        case 5:
            PlaySample(app, g_soundBoing);
            SwitchOver(app->sunglasses);
            break;
        case 6:
            if (!grown(App_Tree1000(app))) break;
            App_PlaySoundGroup(app, 65);
            SwitchOver(app->sweets);
            break;
        case 7:
            if (!grown(App_Tree500(app))) break;
            App_PlaySoundGroup(app, 100);
            SwitchOver(app->dance);
            break;
        case 8:
            if (!grown(App_Tree100(app))) break;
            PlaySample(app, g_soundSprout);
            SwitchOver(app->flowers);
            break;
        case 9:
            PlaySample(app, g_soundTypedGroans);
            SwitchOver(app->otherGroans);
            break;
    }
}
REPLACE_VOID(0x450430, 4, MainMenu_KeyDown, ecx, s0)

// For the developers: everything open.
void MainMenu_KeyChar(MainMenu* menu, char letter) {
    App* const app = menu->app;
    if (menu->starting || !g_developer || letter != 'u' || !app->player) return;
    Player* const player = app->player;
    player->finished = 2;
    player->money += 50000;
    if (player->money > 99999) player->money = 99999;
    else if (player->money < 0) player->money = 0;
    player->rakeSwitch = player->unlockedGames = player->unlockedPuzzles = player->unlockedSurvival = 1;
    for (int mode = 1; mode <= 100; ++mode)  // one more than there are
        if (!IsOneOf(static_cast<Mode>(mode), Mode::Tree, Mode::VaseLast, Mode::ZombiePuzzleLast, static_cast<Mode>(13))) (&player->best[0])[mode] = 20;
    GameSelector_SyncPlayer(menu, true);
    MadeText file;
    App_SavedLevelName(&file, player->number, Mode::Adventure);
    App_EraseFile(app, &file);
}
REPLACE_VOID(0x450800, 4, MainMenu_KeyChar, ecx, s0)

void MainMenu_MouseDown(MainMenu* menu, int x, int y, int clicks) {
    static_cast<void>(clicks);
    App* const app = menu->app;
    for (int flower = 0; flower < 3; ++flower) {
        Animation* const animation = AnimationOf(menu, menu->flowers[flower]);
        if (animation->rate > 0) continue;
        const float fromX = static_cast<float>(x), fromY = static_cast<float>(y);
        const float square = (fromX - g_menuFlowers[flower].x) * (fromX - g_menuFlowers[flower].x) + (fromY - g_menuFlowers[flower].y) * (fromY - g_menuFlowers[flower].y);
        if (static_cast<float>(std::sqrt(static_cast<double>(square))) >= 20) continue;
        animation->rate = 24;
        PlayGroup(*app, 25);
    }
    if (app->developer && menu->starting && menu->startTime < kStartsAfter) menu->startTime = kStartsAfter;
}
REPLACE_VOID(0x450960, 12, MainMenu_MouseDown, ecx, s0, s1, s2)

// The buttons tell another part of the menu.
namespace {
constexpr int kListener = 0xA0;
MainMenu* MenuOf(void* listener) { return reinterpret_cast<MainMenu*>(static_cast<char*>(listener) - kListener); }
bool IsLocked(const MainMenu* menu, int button) {
    return (button == kGames && menu->gamesLocked) || (button == kPuzzles && menu->puzzlesLocked) || (button == kSurvival && menu->survivalLocked);
}
}  // namespace

void MainMenu_ButtonEnter(void* listener, int button) {
    const MainMenu* const menu = MenuOf(listener);
    if (!IsLocked(menu, button)) PlayGroup(*menu->app, 10);
}
REPLACE_VOID(0x450AC0, 4, MainMenu_ButtonEnter, ecx, s0)

void MainMenu_ButtonPressTwice(void* listener, int button, int clicks) {
    static_cast<void>(clicks);
    PlaySample(MenuOf(listener)->app, IsOneOf(button, kStart, kGames, kPuzzles, kSurvival, kFaces) ? g_soundGraveButton : g_soundTap);
}
REPLACE_VOID(0x450B40, 8, MainMenu_ButtonPressTwice, ecx, s0, s1)

void GameSelector_StartAdventure(MainMenu* menu) {
    App* const app = menu->app;
    if (App_IsTrial(app) && (menu->level >= 25 || HasFinished(app))) {  // the trial ends there and begins with its last level again
        if (App_AskDialog(app, kDialog, g_headingReplay, g_askReplay, g_textYes, g_textNo, 1) == kKeepsSpot) return;
        app->player->level = 24;
        app->player->finished = 0;
        MadeText file;
        App_SavedLevelName(&file, app->player->number, Mode::Adventure);
        App_EraseFile(app, &file);
    }
    Music_Stop(app->music);
    PlaySample(app, g_soundLost);
    menu->starting = true;
    for (MenuButton* const button : {menu->adventure, menu->games, menu->puzzles, menu->options, menu->help, menu->quit, menu->faces, menu->store, menu->almanac, menu->survival, menu->garden, menu->changePlayer, menu->achievements})
        CallVirtual<void>(button, 0x94, 1);  // does nothing any more
    Animation* const hand = App_AddReanim(app, -70, 10, 0, kHand);
    hand->loop = kOnce;
    menu->hand = hand->id;
    PlayGroup(*app, 80);
    struct NamedTrack { const char* name; void* frames; int count; };
    const NamedTrack* const tracks = static_cast<const NamedTrack*>(hand->data->tracks);
    for (int track = 0; track < hand->data->trackCount; ++track) {
        bool rock = true;
        for (int at = 0; at < 4 && rock; ++at) rock = (tracks[track].name[at] | ' ') == g_partRock[at];
        if (rock) hand->tracks[track].drawnAsWater = true;
    }
}
REPLACE_VOID(0x450B90, 4, GameSelector_StartAdventure, s0)

void MainMenu_ButtonReleased(void* listener, int button) {
    MainMenu* const menu = MenuOf(listener);
    App* const app = menu->app;
    if (menu->slideTime != 0) return;
    if (IsLocked(menu, button)) return Tell(app, g_headingLocked, button == kGames ? g_textGamesLocked : button == kPuzzles ? g_textPuzzlesLocked : g_textSurvivalLocked);
    const auto toGames = [&](int page) {
        App_CloseMainMenu(app);
        GameApp_ShowChallengeScreen(app, page);
    };
    switch (button) {
        case kStart: GameSelector_StartAdventure(menu); break;
        case kGames: toGames(1); break;
        case kPuzzles: toGames(3); break;
        case kSurvival: toGames(0); break;
        case kFaces:
            if (app->player->unused381) GameSelector_SlideZombatar(menu);
            else GameApp_ShowAvatarTermsDialog(app);
            break;
        case kFromFaces: GameSelector_StartSlide(menu, 0, 0); break;
        case kAchievements: GameSelector_SlideBack(menu); break;
        case kFromAchievements: GameSelector_SlideRight(menu); break;
        case kQuit: App_AskQuit(app); break;
        case kHelp:
            App_CloseMainMenu(app);
            GameApp_ShowAwardScreen(app, 2, false);
            break;
        case kOptions: GameApp_ShowOptionsDialog(app, true); break;
        case kPlayer: GameApp_ShowUserDialog(app); break;
        case kStore: {
            StoreScreen* const store = GameApp_ShowStoreScreen(app);
            ShowDialog(store);
            if (store->toTree) {
                App_CloseMainMenu(app);
                App_StartMode(app, Mode::Tree, false);
            } else Music_PlayIfOther(app->music, kTuneShop);
            break;
        }
        case kAlmanac:
            ShowDialog(GameApp_ShowAlmanacScreen(app, static_cast<ZombieKind>(-1)));
            Music_PlayIfOther(app->music, kTuneShop);
            break;
        case kGarden:
            App_CloseMainMenu(app);
            App_StartMode(app, Mode::Garden, false);
            if (GameSelector_NoGardenYet(menu)) ZenGarden_StartLesson(app->garden);
            break;
    }
}
REPLACE_VOID(0x450EE0, 4, MainMenu_ButtonReleased, ecx, s0)
}  // namespace pvzre
