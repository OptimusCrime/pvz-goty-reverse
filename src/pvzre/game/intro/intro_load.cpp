// Before the introduction of a level: the movements and pictures it will need are loaded, and the enemies put into the street (re/credits_and_board_details.md).
#include "game/intro/intro_shared.h"

namespace pvzre {  // written elsewhere
namespace definitions { struct ResourceManager; bool Pictures_LoadGroup(ResourceManager* manager, const Text* group); }
}  // namespace pvzre

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
void Intro_PlaceStreetZombies(Intro* intro);
void Plant_PreloadReanim(PlantKind plant);
void Zombie_PreloadReanim(ZombieKind kind);
struct PerfTimer { char state[0x20]; };
struct Stopwatch; Stopwatch* PerfTimer_Construct(Stopwatch* watch);
inline void PerfTimer_Construct(PerfTimer* timer) { return Same<void>(static_cast<Stopwatch* (*)(Stopwatch*)>(pvzre::PerfTimer_Construct), timer); }
struct Stopwatch; void PerfTimer_Start(Stopwatch* watch);
inline void PerfTimer_Start(PerfTimer* timer) { return Same<void>(static_cast<void (*)(Stopwatch*)>(pvzre::PerfTimer_Start), timer); }
struct Stopwatch; double PerfTimer_GetDuration(Stopwatch* watch);
inline double PerfTimer_GetDuration(PerfTimer* timer) { return Same<double>(static_cast<double (*)(Stopwatch*)>(pvzre::PerfTimer_GetDuration), timer); }
inline void Pictures_LoadGroup(void* resources, const Text* name) { return Same<void>(static_cast<bool (*)(definitions::ResourceManager*, const Text*)>(pvzre::definitions::Pictures_LoadGroup), resources, name); }

namespace {
constexpr int kWaveSize = 50, kPlants = 53, kLoadTime = 0x57B4;
inline constexpr GameTextAt g_groupPool{0x6EBCE0};
inline constexpr GameTextAt g_groupFog{0x6EBCF8};
inline constexpr GameTextAt g_groupRoof{0x6EBD10};
inline constexpr GameTextAt g_groupGames{0x6EB640};
inline constexpr GameTextAt g_groupCredits{0x6EB6A4};

template <class... Kinds> void Load(Kinds... kinds) { (Reanim_EnsureLoaded(kinds, 1), ...); }
void LoadGroup(const char* group) {
    const OwnText name(group);
    Pictures_LoadGroup(g_newRecordsApp->resources, &name);
}
template <class... Plants> void LoadPlants(Plants... plants) { (Plant_PreloadReanim(static_cast<PlantKind>(plants)), ...); }
template <class... Kinds> void LoadShownZombies(Kinds... kinds) { (Zombie_PreloadReanim(static_cast<ZombieKind>(kinds)), ...); }

// The plant that this level of the first adventure gives.
PlantKind PlantOfLevel(int level) {
    const int ten = (level - 1) / 10, place = (level - 1) % 10 + 1;
    const int plant = ten * 8 + place - (place >= 10 ? 2 : place >= 5 ? 1 : 0);
    return static_cast<PlantKind>(plant < 40 ? plant : 40);
}

void LoadOwnPlants(App* app) {
    for (int plant = 0; plant < kPlants; ++plant)
        if (plant == static_cast<int>(PlantKind::GatlingPea) ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, static_cast<PlantKind>(plant))) LoadPlants(plant);
}

void LoadForLevel(const Intro* intro) {
    const App& app = *intro->app;
    const Board* const board = intro->board;
    if (intro->talk != -1) Load(95);  // the neighbour
    if (app.player->bought[wares::kRake] != 0) Load(112);  // the rake
    if (app.mode == Mode::Garden) LoadPlants(51, 38);
    Load(IsOneOf(board->scene, Scene::Roof, Scene::RoofNight) ? 89 : 8);  // mowers
    if (IsOneOf(board->scene, Scene::Pool, Scene::Fog)) Load(32, 88);
    const Intro* const own = board->intro;
    const bool withoutPacket = IsOneOf(own->app->mode, Mode::Advert, Mode::Credits) && !own->done;
    if (!withoutPacket && !(IsFirstAdventure(*board->app) && board->level < 11)) Load(35, 116, 109);
    if (intro->lasting[0] > 0) Load(2);  // new grass
    if (app.mode == static_cast<Mode>(26)) Load(102, 103);
    if (IsHammerLevel(app) || IsVaseLevel(app)) Load(97);
    if (IsStormLevel(app) || app.mode == static_cast<Mode>(19)) Load(113, 114);
    if (app.mode == Mode::Garden) Load(105, 106, 107, 108, 111);
    if (app.mode == Mode::Tree) Load(106);
}

void LoadForAdvert() {
    for (const char* const group : std::initializer_list<const char*>{g_groupPool, g_groupFog, g_groupRoof, g_groupGames}) LoadGroup(group);
    LoadShownZombies(0, 2, 4, 12, 18, 16, 22);
    LoadPlants(17, 18, 31, 16, 22, 21, 19, 1, 0, 9, 9, 33, 25, 10, 26, 8, 24, 32, 3, 6);
}
void LoadForCredits() {
    LoadGroup(g_groupPool);
    LoadGroup(g_groupCredits);
    LoadShownZombies(0, 2, 4, 12);
    LoadPlants(1, 0, 17, 18, 16, 22, 21, 19);
}
}  // namespace

void Intro_LoadStep(Intro* intro) {
    if (intro->loaded) return;
    intro->loaded = true;
    PerfTimer timer;
    PerfTimer_Construct(&timer);
    PerfTimer_Start(&timer);
    Board* const board = intro->board;
    for (int wave = 0; wave < board->waves; ++wave)
        for (int place = 0; place < kWaveSize && static_cast<int>(board->plan[wave][place]) != -1; ++place) Zombie_PreloadReanim(board->plan[wave][place]);
    LoadOwnPlants(intro->app);
    if (IsFirstAdventure(*intro->app) && board->level <= 50) Plant_PreloadReanim(PlantOfLevel(board->level));
    LoadForLevel(intro);
    if (intro->app->mode == Mode::Advert) LoadForAdvert();
    if (intro->app->mode == Mode::Credits) LoadForCredits();
    Intro_PlaceStreetZombies(intro);
    const int took = static_cast<int>(PerfTimer_GetDuration(&timer));
    FieldAt<int>(board, kLoadTime) = took > 0 ? static_cast<int>(PerfTimer_GetDuration(&timer)) : 0;
}
REPLACE_VOID(0x43DB80, 4, Intro_LoadStep, s0)
}  // namespace pvzre
