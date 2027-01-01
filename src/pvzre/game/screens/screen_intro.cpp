// The introduction of a level: which parts it has, who stands in the street, and its course (re/intro.md).
#include "game/app/app_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool App_IsVasePuzzle(App* app);
bool App_IsFirstAdventure(App* app);
bool App_KnowsAlmanac(App* app);
bool App_KnowsStore(App* app);
void App_NewLevel(App* app);
void App_RemoveBoard(App* app);
void App_StartPlaying(App* app);
bool Board_HasFog(Board* board);
bool Board_HasPool(Board* board);
void CrazyDave_Update(App* app);
void Music_Stop(Music* music);

namespace {
constexpr int kStreet = 5, kZombieKinds = 34, kStep = 10;
using Taken = bool[kStreet][kStreet];  // column and row of the street
bool IsBig(ZombieKind kind) { return IsOneOf(kind, ZombieKind::Giant, ZombieKind::RedEyedGiant); }
bool GoesOnInSurvival(const Intro* intro) { return IsSurvival(intro->app->mode) && intro->board->challenge->rounds > 0; }
bool OffersSlot(const App* app, int have) { return app->player->bought[wares::kSlot] == have && app->player->money >= PriceOfNextSlot() && app->player->slotRefusals < 2; }
}  // namespace

void Intro_Construct(Intro* intro) {
    intro->app = g_newRecordsApp;
    intro->board = intro->app->board;
    intro->time = 0;
    for (int& part : intro->lasting) part = 0;
    intro->talk = -1;
    intro->choosing = false;
    intro->lostAnimation = 0;
    intro->loaded = intro->streetFilled = intro->thingsPlaced = false;
    intro->number38 = 0;
    intro->advertLine = -1;
    intro->done = false;
    intro->unusedNumber = 0;
    intro->stopped = false;
}
REPLACE_VOID(0x43D630, 0, Intro_Construct, eax)

// A later round of survival: the same lawn again.
bool Intro_IsNextRound(Intro* intro) { return GoesOnInSurvival(intro) && intro->app->state == AppState::Intro; }
REPLACE(0x43ECC0, 0, Intro_IsNextRound, edx)

bool Intro_SkipsStreet(Intro* intro) {
    App* const app = intro->app;
    return IsOneOf(app->mode, Mode::Unfinished, Mode::Advert, Mode::Garden, Mode::Tree, Mode::Aquarium) || App_IsVasePuzzle(app) || IsZombiePuzzle(*app) || IsHammerLevel(*app)
        || (app->board && IsOneOf(app->mode, Mode::NutsOnly, Mode::HiddenAnimals)) || IsNutLevel(*app);
}
REPLACE(0x43ECF0, 0, Intro_SkipsStreet, eax)

bool Intro_StartsAtHouse(Intro* intro) { return !GoesOnInSurvival(intro) && !Intro_SkipsStreet(intro); }
REPLACE(0x43ED60, 0, Intro_StartsAtHouse, edx)

bool Intro_OffersSeventhSlot(Intro* intro) { return OffersSlot(intro->app, 0); }
REPLACE(0x43EDD0, 0, Intro_OffersSeventhSlot, ecx)

bool Intro_OffersEighthSlot(Intro* intro) { return OffersSlot(intro->app, 1); }
REPLACE(0x43EE30, 0, Intro_OffersEighthSlot, ecx)

// The introduction runs, and not everything is loaded yet.
bool Intro_ChoosingSeeds(Intro* intro) { return intro->app->state == AppState::Intro && !intro->loaded; }
REPLACE(0x43F930, 0, Intro_ChoosingSeeds, eax)

void Intro_GraveEffects(Intro* intro) {
    for (GridItem& item : Each<GridItem>(intro->board)) if (item.type == ItemKind::Grave) GridItem_GraveEffects(&item);
}
REPLACE_VOID(0x43FC30, 0, Intro_GraveEffects, ebx)

// Pots stand on a roof from the beginning, in as many columns as the level gives.
void Intro_PlacePresetPlants(Intro* intro) {
    Board* const board = intro->board;
    int columns = 0;
    if (board->level == 41) columns = 5;
    else if (board->level == 42) columns = 4;
    else if (board->level >= 43 && board->level <= 50) columns = 3;
    else if (intro->app->mode == Mode::Columns) columns = 8;
    else if (IsOneOf(board->scene, Scene::Roof, Scene::RoofNight)) columns = 3;
    for (int column = 0; column < columns; ++column)
        for (int row = 0; row < 6; ++row) {
            if (Board_CanPlantAt(board, column, row, PlantKind::FlowerPot) != 0) continue;
            Plant* const pot = PlantPool_Allocate(&board->plants);
            pot->onBoard = true;
            Plant_Initialise(pot, column, row, PlantKind::FlowerPot, PlantKind::None);
        }
}
REPLACE_VOID(0x43FC80, 4, Intro_PlacePresetPlants, s0)

void Intro_AddLevelThings(Intro* intro) {
    if (intro->thingsPlaced) return;
    intro->thingsPlaced = true;
    if (!Intro_IsNextRound(intro)) {
        Board_PlaceLawnMowers(intro->board);
        Intro_PlacePresetPlants(intro);
    }
    if (!Intro_IsNextRound(intro)) Board_PlaceRake(intro->board);
}
REPLACE_VOID(0x43EC40, 0, Intro_AddLevelThings, esi)

void Intro_GiveShovel(Intro* intro) {
    App* const app = intro->app;
    if (IsHammerLevel(*app) || IsNutLevel(*app) || IsOneOf(app->mode, Mode::Beghouled, Mode::BeghouledTwist, Mode::Garden, Mode::Tree, Mode::Aquarium) || IsZombiePuzzle(*app)) return;
    if (!App_IsFirstAdventure(app) || intro->board->level > 4) intro->board->shovelShown = true;
}
REPLACE_VOID(0x4406C0, 0, Intro_GiveShovel, edx)

// May a zombie of this kind stand here? Free, and not where the house, the wall or the fog is in the way; the big ones need room before and above them.
bool Intro_StreetZombieAllowed(Intro* intro, ZombieKind kind, int column, int row, const bool* taken) {
    const bool* const place = taken + kStreet * column + row;
    if (*place) return false;
    if (IsBig(kind) && (column == 0 || row == 0 || place[-5] || place[-1] || place[-6])) return false;
    if (column == 4 ? row == 0 : kind == ZombieKind::IceMachine) return false;
    const Scene scene = intro->board->scene;
    if (column == 0 && IsOneOf(scene, Scene::Pool, Scene::Fog)) return false;
    if (IsOneOf(scene, Scene::Roof, Scene::RoofNight) && column == 0 && row == 0) return false;
    if (column == 4 && Board_HasFog(intro->board) && kind == ZombieKind::Balloon) return false;
    if (IsBig(kind) || IsOneOf(kind, ZombieKind::IceMachine, ZombieKind::BobsledTeam, ZombieKind::PoleVaulter)) {
        if (column == 0) return false;
        if (column == 1 && (Board_HasPool(intro->board) || row == 0)) return false;
    }
    return true;
}
REPLACE(0x43D910, 4, Intro_StreetZombieAllowed, ecx, edi, esi, ebx, s0)

// One of the places where this kind may stand, each as likely; the third of the third when there is none.
void Intro_StreetZombieKinds(Intro* intro, ZombieKind kind, const bool* taken, int* column, int* row) {
    *column = *row = 0;
    if (kind == ZombieKind::Bungee) return;
    WeightedSquare places[kStreet * kStreet];
    int count = 0;
    for (int c = 0; c < kStreet; ++c)
        for (int r = 0; r < kStreet; ++r) if (Intro_StreetZombieAllowed(intro, kind, c, r, taken)) places[count++] = {c, r, 1};
    *column = *row = 2;
    if (count == 0) return;
    const WeightedSquare* const drawn = WeightedPick_Grid(places, count);
    *column = drawn->column;
    *row = drawn->row;
}
REPLACE_VOID(0x43D9E0, 16, Intro_StreetZombieKinds, s0, eax, s1, s2, s3)

void Intro_AddStreetZombie(Intro* intro, ZombieKind kind, int column, int row) {
    App* const app = intro->app;
    bool ducky = false;
    ZombieKind shown = kind;
    if (kind == ZombieKind::DuckyTube && app->mode == Mode::PlantHeads2) { shown = ZombieKind::PeaHead; ducky = true; }
    Zombie* const zombie = Board_AddZombie(intro->board, shown, 0, -2);
    zombie->x = static_cast<float>(56 * column + 830);
    const float line = static_cast<float>(90 * row + 70);
    zombie->y = line;
    const int odd = column % 2;
    if (odd == 1) zombie->y = static_cast<float>(line + 30.0);
    if (ducky) Reanim_SetGroupByPrefix(&app->effects->animations->block[zombie->animation & 0xFFFF], g_groupOfRing, 0);
    if (IsOneOf(intro->board->scene, Scene::Roof, Scene::RoofNight)) {
        zombie->y = static_cast<float>(static_cast<double>(zombie->y) - (2 * row + 30 - 7 * column));
        zombie->x = static_cast<float>(zombie->x - 5.0);
    }
    if (shown == ZombieKind::IceMachine) {
        zombie->y = static_cast<float>(zombie->y - 10.0);
        zombie->x = static_cast<float>(zombie->x - 30.0);
    } else if (IsSmallZombieLevel(*app)) {
        zombie->y = static_cast<float>(static_cast<double>(zombie->y) + (RandomBelow(50) - 25));
        zombie->x = static_cast<float>(static_cast<double>(zombie->x) + (RandomBelow(50) - 25));
    } else if (IsBig(shown)) {
        zombie->x = static_cast<float>(static_cast<double>(zombie->x) + (RandomBelow(15) - 20));
    } else {
        // At the lower edge the buttons are to stay free, once there are any.
        if (row != 4 || !(App_KnowsAlmanac(app) || App_KnowsStore(app))) zombie->y = static_cast<float>(static_cast<double>(zombie->y) + RandomBelow(15));
        zombie->x = static_cast<float>(static_cast<double>(zombie->x) + RandomBelow(15));
    }
    zombie->drawOrder = 2 * (odd + 2 * row + 150000);
    if (shown == ZombieKind::Bungee) {
        zombie->drawOrder = 200000;
        zombie->row = 0;
        zombie->x = static_cast<float>(column * 50.0 + 950.0);
        zombie->y = 50.0f;
    } else if (shown == ZombieKind::BobsledTeam) {
        zombie->x = 1105.0f;
        zombie->drawOrder = 301000;
        zombie->row = 0;
        zombie->y = 480.0f;
    }
}
REPLACE_VOID(0x43D690, 16, Intro_AddStreetZombie, s0, s1, s2, s3)

// One more into the street; in the levels of the bungees there are three.
void Intro_StreetPlace(Intro* intro, ZombieKind kind, bool* taken) {
    int column, row;
    Intro_StreetZombieKinds(intro, kind, taken, &column, &row);
    bool* const place = taken + kStreet * column + row;
    if (kind != ZombieKind::Bungee) *place = true;
    if (IsBig(kind)) place[-5] = place[-1] = place[-6] = true;
    Intro_AddStreetZombie(intro, kind, column, row);
    if (kind == ZombieKind::Bungee && IsBungeeLevel(*intro->app)) for (int more = 1; more <= 2; ++more) Intro_AddStreetZombie(intro, kind, more, row);
}
REPLACE_VOID(0x43DAD0, 4, Intro_StreetPlace, ebx, esi, s0)

// Everybody who will come, by how often; about ten, more where many come.
void Intro_PlaceStreetZombies(Intro* intro) {
    if (intro->streetFilled) return;
    intro->streetFilled = true;
    App* const app = intro->app;
    Board* const board = intro->board;
    if (IsBossLevel(*app)) return;
    int counts[kZombieKinds] = {}, total = 0;
    for (int wave = 0; wave < board->waves; ++wave)
        for (const ZombieKind kind : board->plan[wave]) {
            if (kind == static_cast<ZombieKind>(-1)) break;
            if (IsOneOf(kind, ZombieKind::Flag, ZombieKind::OwnFace) || (kind == ZombieKind::Yeti && !IsStormLevel(*app)) || (kind == ZombieKind::BobsledTeam && app->mode != Mode::IceAge)) continue;
            int& count = counts[static_cast<int>(kind)];
            ++count;
            ++total;
            if (IsOneOf(kind, ZombieKind::Bungee, ZombieKind::BobsledTeam)) count = 1;
        }
    if (app->mode == Mode::LastStand)
        for (int kind = 0; kind < kZombieKinds; ++kind) if (kind != static_cast<int>(ZombieKind::Yeti) && board->allowed[kind] && counts[kind] < 1) counts[kind] = 1;
    if (IsOneOf(board->scene, Scene::Pool, Scene::Fog)) counts[static_cast<int>(ZombieKind::DuckyTube)] = 1;
    int goal = 10;
    if (IsSmallZombieLevel(*app)) goal = 15;
    else if (app->board && app->mode == Mode::Adventure && IsOneOf(app->player->level, 10, 20, 30, 40)) goal = 18;
    Taken taken = {};
    const auto needsRoom = [](ZombieKind kind) { return IsBig(kind) || kind == ZombieKind::IceMachine; };
    for (int kind = 0; kind < kZombieKinds; ++kind) if (counts[kind] != 0 && needsRoom(static_cast<ZombieKind>(kind))) Intro_StreetPlace(intro, static_cast<ZombieKind>(kind), &taken[0][0]);
    for (int kind = 0; kind < kZombieKinds; ++kind) {
        if (counts[kind] == 0 || needsRoom(static_cast<ZombieKind>(kind))) continue;
        int shown = counts[kind] * goal / total;
        if (shown <= 1) shown = 1;
        else if (shown > counts[kind]) shown = counts[kind];
        for (; shown > 0; --shown) Intro_StreetPlace(intro, static_cast<ZombieKind>(kind), &taken[0][0]);
    }
}
REPLACE_VOID(0x43E690, 4, Intro_PlaceStreetZombies, s0)

void Intro_StartLosing(Intro* intro) {
    intro->time = 0;
    intro->board->menuButton->hidden = true;
    intro->board->shovelShown = false;
    Music_Stop(intro->app->music);
    Board_ReleaseZombies(intro->board);
    PlaySample(intro->app, g_soundLost);
}
REPLACE_VOID(0x440940, 0, Intro_StartLosing, ebx)

void Intro_AfterLost(Intro* intro) {
    App* const app = intro->app;
    if (intro->time < g_introLostEnd && !app->developer) return;
    App_RemoveBoard(app);
    if (app->mode == Mode::Adventure) App_NewLevel(app);
    App_NewLevel(app);
}
REPLACE_VOID(0x440E90, 0, Intro_AfterLost, eax)

// One update: ten thousandths of a second, unless the player is to choose, the neighbour talks or the shovel is explained.
void Intro_Update(Intro* intro) {
    if (intro->stopped) return;
    App* const app = intro->app;
    Board* const board = intro->board;
    if (app->state == AppState::Intro && intro->extraTime > 0 && intro->time < intro->extraTime + g_introPause && (!board->paused || app->mode != Mode::Advert)) CrazyDave_Update(app);
    if (board->paused) return;
    if (app->state == AppState::Lost) {
        intro->time += kStep;
        Intro_UpdateZombiesWon(intro);
        return;
    }
    if (app->state != AppState::Intro || board->drawCount == 0) return;
    if (!intro->loaded) Intro_LoadStep(intro);
    if (!intro->streetFilled) Intro_PlaceStreetZombies(intro);
    if (Intro_SkipsStreet(intro) || !Board_PlantsAreChosen(intro->board)) Intro_AddLevelThings(intro);
    bool stands = intro->choosing || app->neighbourLine != -1 || Board_ShovelLesson(intro);
    if (app->mode == Mode::Advert) {
        Intro_UpdateUpsell(intro);
        if (app->neighbour != 0 && app->neighbour != 1) stands = true;
    }
    if (app->mode == Mode::Credits) {
        intro->time += kStep;
        Upsell_UpdateOpening(intro);
        return;
    }
    if (!stands) {
        intro->time += kStep;
        if (intro->time == intro->extraTime + g_introChoice && Board_PlantsAreChosen(intro->board)) {
            app->seedChooser->takesMouse = true;
            intro->choosing = true;
            GiveFocus(app, app->seedChooser);
        }
    }
    int end = g_introEnd;
    for (const int part : intro->lasting) end += part;
    if (intro->time < end) { Intro_UpdateLawn(intro); return; }
    Board_RemovePreviewZombies(intro->board);
    if (intro->board->lesson != Lesson::TakeCan) intro->board->menuButton->hidden = false;
    Intro_GiveShovel(intro);
    App_StartPlaying(intro->app);
}
REPLACE_VOID(0x440780, 0, Intro_Update, eax)
}  // namespace pvzre
