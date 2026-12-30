// What the player has reached: plants, screens, trophies (re/screens.md, re/seed_choice.md, re/rules.md).
#include "game/app/app_originals.h"

namespace pvzre {
namespace {
constexpr int kTrophies = 48, kTreeWord1 = 100, kTreeWord2 = 500, kTreeWord3 = 1000;
bool TreeIsAt(const App* app, int height) { return app->player && app->player->best[static_cast<int>(Mode::Tree)] >= height; }
int TrophiesMissing(App* app);
}  // namespace

bool App_AdventureDone(App* app) { return HasFinished(app->player); }
REPLACE(0x459990, 0, App_AdventureDone, eax)

// From these heights of the tree on, words it has told do something when typed.
bool App_Tree100(App* app) { return TreeIsAt(app, kTreeWord1); }
REPLACE(0x45BB70, 0, App_Tree100, eax)
bool App_Tree500(App* app) { return TreeIsAt(app, kTreeWord2); }
REPLACE(0x45BB50, 0, App_Tree500, eax)
bool App_Tree1000(App* app) { return TreeIsAt(app, kTreeWord3); }
REPLACE(0x45BB30, 0, App_Tree1000, eax)

bool App_KnowsAlmanac(App* app) { return app->player && (HasFinished(app->player) || app->player->level >= 15); }
REPLACE(0x459890, 0, App_KnowsAlmanac, eax)

bool App_KnowsStore(App* app) { return app->player && (HasFinished(app->player) || app->player->storeKnown || app->player->level >= 25); }
REPLACE(0x4598B0, 0, App_KnowsStore, eax)

bool App_KnowsGarden(App* app) { return app->player && !App_IsTrial(app) && (HasFinished(app->player) || app->player->level >= 45); }
REPLACE(0x4598E0, 0, App_KnowsGarden, eax)

// The plant that finishing this level brings, as its number: eight in ten levels, none for the fifth and the tenth. In all there are 40.
int Level_AwardPlant(int level) {
    const int area = (level - 1) / 10, inArea = (level - 1) % 10 + 1;
    int plant = area * 8 + inArea;
    if (inArea >= 10) plant -= 2;
    else if (inArea >= 5) --plant;
    return plant > 40 ? 40 : plant;
}
REPLACE(0x4592E0, 0, Level_AwardPlant, eax)

// How many kinds of plants the player knows, in the order of their numbers.
int App_SeedsKnown(App* app) {
    constexpr int all = 49;
    const int level = app->player->level;
    return HasFinished(app->player) || level > 50 ? all : Level_AwardPlant(level);
}
REPLACE(0x459310, 0, App_SeedsKnown, eax)

// The upgrades are bought: the first nine of the shop, in the order of the plants.
bool App_HasSeed(App* app, PlantKind plant) {
    if (App_IsTrial(app) && plant >= PlantKind::Jalapeno) return false;
    if (plant >= PlantKind::TwinSunflower && plant <= PlantKind::Imitater) return app->player->bought[static_cast<int>(plant) - static_cast<int>(PlantKind::GatlingPea)] > 0;
    return static_cast<int>(plant) < App_SeedsKnown(app);
}
REPLACE(0x459360, 0, App_HasSeed, esi, edi)

// Survival counts the rounds done, the others how often they were won. What never ends is never won.
bool App_ModeWon(App* app, Mode mode) {
    if (!app->player) return false;
    const int best = app->player->best[static_cast<int>(mode)];
    if (Between(mode, Mode::SurvivalFirst, Mode::SurvivalNormalLast)) return best >= 5;
    if (Between(mode, Mode::SurvivalHardFirst, Mode::SurvivalHardLast)) return best >= 10;
    if (Between(mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast) || mode == Mode::VaseLast || mode == Mode::ZombiePuzzleLast) return false;
    return best > 0;
}
REPLACE(0x459940, 0, App_ModeWon, ecx, eax)

int App_CountTrophies(App* app, int page) {
    int count = 0;
    for (const ModeRow& row : g_modeRows) if (row.page == page && App_ModeWon(app, row.mode)) ++count;
    return count;
}
REPLACE(0x45B460, 4, App_CountTrophies, ebx, s0)

namespace {
int TrophiesMissing(App* app) { return kTrophies - App_CountTrophies(app, 0) - App_CountTrophies(app, 1) - App_CountTrophies(app, 3); }
}  // namespace
int App_TrophiesMissing(App* app) { return TrophiesMissing(app); }
REPLACE(0x45B4E0, 0, App_TrophiesMissing, eax)

bool App_AllTrophies(App* app) { return HasFinished(app->player) && TrophiesMissing(app) <= 0; }
REPLACE(0x45B510, 0, App_AllTrophies, eax)

// Two questions the program asks itself through pointers to functions.
bool App_WantsToClose(void* unused) { static_cast<void>(unused); return g_app && g_app->closing; }
REPLACE(0x4534A0, 0, App_WantsToClose, eax)
bool App_RakeTestSwitch(void* unused) { static_cast<void>(unused); return g_app && g_app->player && g_app->player->rakeSwitch; }
REPLACE(0x4534C0, 0, App_RakeTestSwitch, eax)
}  // namespace pvzre
