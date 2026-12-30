// What the program keeps between two runs, and its state in words for a crash report (re/app_life.md).
#include "game/saving/save_players.h"
#include "game/screens/menu_shared.h"

namespace pvzre {
bool App_IsFirstAdventure(App* app);
Text* Level_FormatName(Text* result, int level);
Player* Player_New(PlayerList* list, const Text* name);
struct Program; struct Text; bool SexyAppBase_RegistryWriteString(Program* program, const Text* name, const Text* value);
inline bool App_RegistryWriteText(App* app, const Text* name, const Text* value) { return Same<bool>(static_cast<bool (*)(Program*, const Text*, const Text*)>(pvzre::SexyAppBase_RegistryWriteString), app, name, value); }
struct Program; struct Text; bool SexyAppBase_RegistryReadString(Program* program, const Text* name, Text* value);
inline bool App_RegistryReadText(App* app, const Text* name, Text* value) { return Same<bool>(static_cast<bool (*)(Program*, const Text*, Text*)>(pvzre::SexyAppBase_RegistryReadString), app, name, value); }
ORIGINAL(0x6395C0, void, App_FrameworkWriteRegistry, (App* app), REG(ecx, 0))

namespace {
const char* const kLastPlayer = "CurUser";
// The words for the program's states are the original's own.
const char* WordsAt(std::uint32_t address) { return reinterpret_cast<const char*>(address); }
}  // namespace

void GameApp_WriteRegistry(App* app) {
    if (app->player) {
        {
            const OwnText name(kLastPlayer);
            App_RegistryWriteText(app, &name, reinterpret_cast<const Text*>(app->player));
        }
        Player_Save(app->player);
    }
    App_FrameworkWriteRegistry(app);
}
REPLACE_VOID(0x4540F0, 0, GameApp_WriteRegistry, ecx)

// The player of the last time, else the first of the list.
void GameApp_ReadRegistry(App* app) {
    PlayerList_Load(app->players, false);
    OwnText last(g_noLetters);
    bool known = false;
    if (!app->player) {
        const OwnText name(kLastPlayer);
        known = App_RegistryReadText(app, &name, &last);
    }
    if (known) app->player = PlayerList_ByName(app->players, &last);
    if (!app->player) app->player = PlayerList_First(app->players);
}
REPLACE_VOID(0x457FF0, 0, GameApp_ReadRegistry, ecx)

Text* App_DescribeState(Text* result) {
    const auto say = [result](const char* words) { String_FromLetters(result, words); return result; };
    App* const app = g_app;
    if (!app) return say(WordsAt(0x6F1950));
    switch (app->state) {
        case AppState::Loading: return say(WordsAt(0x6F195C));
        case AppState::Menu: return say(WordsAt(0x6F196C));
        case AppState::Award: return say(WordsAt(0x6F197C));
        case AppState::GameChoice: return say(WordsAt(0x6F198C));
        case AppState::Credits: return say(WordsAt(0x6F19A0));
        default: break;
    }
    if (!app->board) return say(WordsAt(0x6F19A8));
    if (App_IsFirstAdventure(app)) return Level_FormatName(result, app->board->level);
    if (app->mode != Mode::Adventure) return say(g_modeRows[static_cast<int>(app->mode) - 1].name);
    MadeText level;
    Level_FormatName(&level, app->board->level);
    return Text_FormatName(result, "F%s", Letters(&level));
}
REPLACE(0x45B9C0, 0, App_DescribeState, s0)

// For trying things out, with the developer's mark that nothing in the program sets: six players who have come a different way.
void Player_MakeReadyPlayers(MainMenu* menu) {
    using namespace wares;
    struct Ready { std::uint32_t name; int level, finished, money, games, puzzles, survival, slots, waterMowers, roofMowers; };
    static constexpr Ready kReady[] = {
        {0x6EEC40, 11, 0, 0, 0, 0, 0, 0, 0, 0},   {0x6EEC48, 21, 0, 400, 1, 0, 0, 1, 0, 0},  {0x6EEC50, 31, 0, 400, 1, 0, 1, 2, 1, 0},
        {0x6EEC58, 41, 0, 500, 1, 1, 1, 2, 1, 0}, {0x6EEC60, 1, 1, 1000, 1, 1, 1, 2, 1, 1},
    };
    const auto add = [menu](std::uint32_t name) {
        const OwnText text(WordsAt(name));
        return Player_New(menu->app->players, &text);
    };
    for (const Ready& ready : kReady) {
        Player* const player = add(ready.name);
        if (!player) continue;
        player->level = ready.level;
        if (ready.finished) player->finished = ready.finished;
        if (ready.money) player->money = ready.money;
        if (ready.games) player->unlockedGames = ready.games;
        if (ready.puzzles) player->unlockedPuzzles = ready.puzzles;
        if (ready.survival) player->unlockedSurvival = ready.survival;
        if (ready.slots) player->bought[kSlot] = ready.slots;
        if (ready.waterMowers) player->bought[kPoolCleaner] = ready.waterMowers;
        if (ready.roofMowers) player->bought[kRoofCleaner] = ready.roofMowers;
        Player_Save(player);
    }
    constexpr std::uint32_t kEverythingName = 0x6EEC6C;
    Player* const player = add(kEverythingName);
    if (!player) return;
    constexpr int kFiveLeft = 1005, kGift = 50000, kTimesWon = 20;
    player->level = 1;
    player->finished = 2;
    player->money += kGift;
    for (const int ware : {kFertilizer, kBugSpray, kChocolate, kTreeFood}) player->bought[ware] = kFiveLeft;
    for (int plant = kFirstPlant; plant < kLawnMower; ++plant) player->bought[plant] = 1;
    for (const int ware : {kPhonograph, kGlove, kMushroomGarden, kWheelbarrow, kPoolCleaner, kRoofCleaner, kAquarium, kTree}) player->bought[ware] = 1;
    player->bought[kSlot] = 3;
    player->unlockedGames = player->unlockedPuzzles = 1;
    constexpr Mode kSurvivalEndless{13};  // the three endless ones and the tree have counts of their own
    constexpr int kTree = static_cast<int>(Mode::Tree), kModes = 100;
    player->best[kTree] = 1;
    for (int mode = 1; mode <= kModes; ++mode)
        if (!IsOneOf(static_cast<Mode>(mode), kSurvivalEndless, Mode::Tree, Mode::VaseLast, Mode::ZombiePuzzleLast)) player->best[mode] = kTimesWon;
    Player_Save(player);
}
REPLACE_VOID(0x4511A0, 0, Player_MakeReadyPlayers, ecx)
}  // namespace pvzre
