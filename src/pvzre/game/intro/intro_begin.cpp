// An introduction begins: what it consists of, by level and mode, and what the neighbour has to say (re/intro.md).
#include "game/intro/intro_shared.h"

namespace pvzre {
bool App_IsFinalBoss(App* app);
bool App_IsVasePuzzle(App* app);
bool Board_IsPlainNight(Board* board);
void Intro_AddLevelThings(Intro* intro);
void Intro_Finish(Intro* intro);
bool Intro_OffersSeventhSlot(Intro* intro);
bool Intro_OffersEighthSlot(Intro* intro);
bool Intro_SkipsStreet(Intro* intro);
bool Intro_StartsAtHouse(Intro* intro);
void Message_Show(Message* message, const Text* text, int style);
void Music_Play(Music* music, int tune, int place, int drumPlace);
void Music_PlayIfOther(Music* music, int tune);
void Music_Stop(Music* music);

namespace {
constexpr int kNoLine = -1, kHouse = 220, kChoiceBelow = 516, kMowerTime = 550, kBossTime = 4000, kNameStyle = 14, kFullTreeFood = 1000;
enum Part { kGrass = 0, kGraves = 1, kWords = 2, kFog = 3, kBoss = 4, kNeighbour = 5, kMowers = 6 };
enum Tune { kTuneAdvertEnd = 3, kTuneChoice = 6, kTuneNeighbour = 7, kTuneGarden = 8 };

bool IsLaterRound(const Intro* intro) { return IsSurvival(intro->app->mode) && intro->board->challenge->rounds > 0 && intro->app->state == AppState::Intro; }

bool HasStartingWords(const Intro* intro) {
    App* const app = intro->app;
    if (IsFirstAdventure(*app) && intro->board->level <= 2) return false;
    if (app->board && IsOneOf(app->mode, Mode::NutsOnly, Mode::HiddenAnimals)) return false;
    return !IsNutLevel(*app) && !IsOneOf(app->mode, Mode::Aquarium, Mode::LastStand, Mode::Tree) && !IsZombiePuzzle(*app) && !IsHammerLevel(*app) && !App_IsVasePuzzle(app);
}

// The first line of what he says, or none; with it some levels are made ready.
int LineOfNeighbour(Intro* intro) {
    App* const app = intro->app;
    Board* const board = intro->board;
    const int level = board->level;
    const bool lostBefore = board->levelBefore == 2 || board->levelBefore == 3, adventure = app->mode == Mode::Adventure, first = IsFirstAdventure(*app);
    if (first) {
        if (level == 11) return 201;
        if (level == 12) return 1401;
        if (level >= 13 && level <= 24 && !IsOneOf(level, 15, 20, 21) && Intro_OffersSeventhSlot(intro)) return 1501;
        if (level >= 16 && level <= 24 && !IsOneOf(level, 20, 21) && Intro_OffersEighthSlot(intro)) return 1551;
    }
    if (adventure && IsNutLevel(*app)) {
        if (!first) board->challenge->redLine = true;
        board->shovelShown = true;
        return first ? 2400 : 2411;
    }
    if (first && level == 21) return 501;
    if (adventure && IsHammerLevel(*app)) return 401;
    if (adventure && IsSmallZombieLevel(*app)) return 701;
    if (first && level == 31) return 801;
    if (adventure && IsVaseLevel(*app)) return 2500;
    if (adventure && IsStormLevel(*app)) return 1101;
    if (first && level == 41) return 1201;
    if (adventure && IsBungeeLevel(*app)) return first ? 1301 : 1304;
    if (!first && level == 1) return 1601;
    if (app->mode == Mode::ZombiePuzzleFirst) return 2200;
    if (app->mode == Mode::Advert) {
        intro->done = true;
        board->menuButton->hidden = false;
        return 3300;
    }
    if (app->mode == Mode::VaseFirst && (!app->player || app->player->best[static_cast<int>(Mode::VaseFirst)] <= 0)) return 3000;
    if (adventure && App_IsFinalBoss(app) && !lostBefore) return 2300;
    if (app->mode == Mode::Tree && app->player->treeFood < kFullTreeFood) {
        board->startButton->hidden = true;
        return 3200;
    }
    return kNoLine;
}

// Whose lawn it is, or the name of the game.
void ShowName(Intro* intro, OwnText& name) {
    App* const app = intro->app;
    const auto take = [&](const Text* from) { String_AssignPart(&name, from, 0, -1); };
    if (intro->extraTime <= 0 && app->mode != Mode::Credits) {
        if (app->mode != Mode::Adventure) {
            const char* const letters = g_modeRows[static_cast<int>(app->mode) - 1].name;
            int length = 0;
            while (letters[length]) ++length;
            String_AssignLetters(&name, letters, length);
        } else {
            const char* place = nullptr;
            const Scene scene = intro->board->scene;
            if (IsOneOf(scene, Scene::Day, Scene::Night)) place = g_textHouse;
            else if (IsOneOf(scene, Scene::Pool, Scene::Fog)) place = g_textBackyard;
            else if (IsOneOf(scene, Scene::Roof, Scene::RoofNight)) place = g_textRoof;
            if (place) {
                MadeText translated;
                take(Text_Translate(&translated, place));
            }
        }
    }
    {
        MadeText whole;
        take(Text_ReplaceName(&whole, &name, g_wordThePlayer, reinterpret_cast<const Text*>(app->player)));  // its name comes first
    }
    if (name.size == 0) return;
    Board* const board = intro->board;
    Message_Show(board->message, &name, kNameStyle);
    board->advice = -1;
}

void StartMusic(Intro* intro) {
    App* const app = intro->app;
    if (app->mode == Mode::Tree) Music_PlayIfOther(app->music, kTuneGarden);
    else if (app->mode == Mode::Advert) Music_Stop(app->music);
    else if (app->mode == Mode::Credits) Music_PlayIfOther(app->music, kTuneAdvertEnd);
    else if (intro->extraTime > 0) Music_PlayIfOther(app->music, kTuneNeighbour);
    else if (App_IsFinalBoss(app)) Music_Stop(app->music);
    else Music_PlayIfOther(app->music, kTuneChoice);
}
}  // namespace

void Intro_Start(Intro* intro) {
    App* const app = intro->app;
    Board* const board = intro->board;
    int* const lasting = intro->lasting;
    intro->time = 0;
    const int above = -Image_GetHeight(g_pictureBank);
    board->bank->place.x = g_bankStartX;
    board->bank->place.y = above;
    board->menuButton->hidden = true;
    app->seedChooser->works = false;
    MoveTo(app->seedChooser, 0, kChoiceBelow);
    app->seedChooser->menu->hidden = true;
    board->shovelShown = false;
    board->bank->brightness = 255;
    intro->streetFilled = intro->loaded = intro->thingsPlaced = false;
    GiveFocus(app, board);

    const bool newGrass = IsFirstAdventure(*app) && IsOneOf(board->level, 1, 2, 4);
    lasting[kGrass] = newGrass ? g_introSodsDone - g_introSods : 0;
    board->unused556c = newGrass ? 0 : 1000;
    lasting[kGraves] = 0;
    board->gravesRise = false;
    const bool hammerNight = app->mode == Mode::Adventure && app->board && app->player->level == 15;  // but not the game with the hammer
    if (Board_IsPlainNight(board) && !hammerNight && !IsLaterRound(intro)) lasting[kGraves] = g_introGravesDone - g_introGraves;
    lasting[kWords] = HasStartingWords(intro) ? g_introReadyDone - g_introReady : 0;
    lasting[kMowers] = IsLaterRound(intro) ? 0 : kMowerTime;
    const int line = LineOfNeighbour(intro);
    if (line != kNoLine) intro->talk = line;
    if (intro->talk != kNoLine) {
        intro->extraTime = g_introNeighbourDone - 1500;
        if (IsBossLevel(*app) && app->mode == Mode::Adventure) intro->extraTime += kBossTime;
    }
    const bool fogComes = !IsStormLevel(*board->app) && board->app->mode != Mode::StormyNight && board->scene == Scene::Fog;
    lasting[kFog] = fogComes ? g_introFog - lasting[kGrass] - lasting[kMowers] - g_introReady + 2000 : 0;
    lasting[kBoss] = IsBossLevel(*app) ? kBossTime : 0;
    if (Intro_StartsAtHouse(intro)) MoveTo(board, kHouse, 0);
    if (Intro_SkipsStreet(intro) && intro->extraTime == 0) {
        Intro_Finish(intro);
        return;
    }
    if (IsBossLevel(*app) || IsVaseLevel(*app) || IsNutLevel(*app)) {
        Intro_LoadStep(intro);
        Intro_AddLevelThings(intro);
    }
    OwnText name("");
    ShowName(intro, name);
    StartMusic(intro);
}
REPLACE_VOID(0x43EE90, 4, Intro_Start, s0)
}  // namespace pvzre
