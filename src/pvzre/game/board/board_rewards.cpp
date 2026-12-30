// What dying enemies leave, achievements, wide blows, and what the pointer holds (re/rules.md, re/board_life.md, re/playing.md).
#include <initializer_list>

#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_HasBelt(Board* board);
bool Board_HasFog(Board* board);
bool Board_IsPlainNight(Board* board);
bool Board_ShovelLesson(Intro* intro);
bool SeedPacket_CanBeTaken(Packet* packet);
int Board_CountCoins(Board* board, CoinKind type);
int Board_CoinValueLying41f5b0(Board* board);
int Coin_MoneyWorth(CoinKind type);
int Board_PixelToColumn(Board* board, int x, int y);
int Board_PixelToRow(Board* board, int x, int y);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
void Board_ClearAdvice(int which, Board* board);
void GridItem_Remove(GridItem* item);

namespace {
constexpr int kFromEnemy = 3, kSoundReward = 4;  // the way a coin moves; a group of sounds

bool IsDark(Scene scene) { return IsOneOf(scene, Scene::Night, Scene::Fog, Scene::RoofNight, Scene::MushroomGarden, Scene::Aquarium); }
bool HasFinished(const App& app) { return app.player && app.player->finished > 0; }
bool IsMushroom(PlantKind type) {
    return IsOneOf(type, PlantKind::PuffShroom, PlantKind::SeaShroom, PlantKind::SunShroom, PlantKind::FumeShroom, PlantKind::HypnoShroom, PlantKind::DoomShroom,
                   PlantKind::IceShroom, PlantKind::MagnetShroom, PlantKind::ScaredyShroom, PlantKind::GloomShroom);
}
bool Unlock(Board& board, int which) {
    const bool show = false;
    return Achievements_Unlock(&which, board.app, &show);
}
}  // namespace

// At the end of a level. True when at least one was new.
bool Board_CheckAchievements(Board* board) {
    const App& app = *board->app;
    const Mode mode = app.mode;
    const bool vases = IsMode(mode, Mode::VaseFirst, Mode::VaseLast), puzzle = IsMode(mode, Mode::ZombiePuzzleFirst, Mode::ZombiePuzzleLast);
    bool any = false;
    if (mode != Mode::Adventure && !vases && !puzzle && !IsSurvival(mode)) {
        bool& won = reinterpret_cast<bool*>(app.player->gamesWon)[static_cast<int>(mode) - 16];
        if (!won) won = true;
        int all = 1;
        for (const bool& game : app.player->gamesWon) all &= reinterpret_cast<const std::uint8_t&>(game);
        if (all) any = Unlock(*board, 16);
    }
    if (IsHammerLevel(app) || IsVaseLevel(app) || IsNutLevel(app)) return any;
    if (mode != Mode::Adventure && !puzzle && !IsSurvival(mode)) return any;
    if (mode == Mode::Adventure && board->level == 50) any |= Unlock(*board, 0);
    if (board->scene == Scene::Pool && !board->peasPlanted) any |= Unlock(*board, 7);
    if (IsOneOf(board->scene, Scene::Roof, Scene::RoofNight) && !Board_HasBelt(board) && !board->lobbersPlanted) any |= Unlock(*board, 9);
    if (IsDark(board->scene)) {
        if (!IsZombiePuzzle(app) && !board->mushroomPlanted) any |= Unlock(*board, 15);
    } else if (board->onlyMushrooms) any |= Unlock(*board, 14);
    return any;
}
REPLACE(0x41F200, 4, Board_CheckAchievements, s0)

namespace {
// A present that opens a part of the main menu, once, in the later half of its level.
bool DropPresent(Board& board, int x, int y, int level, CoinKind type) {
    if (!IsFirstAdventure(*board.app) || board.level != level || board.wavesStarted <= 5) return false;
    const Player& player = *board.app->player;  // only read now: there may be none
    if ((type == CoinKind::MoreGames ? player.unlockedGames : player.unlockedPuzzles) != 0 || Board_CountCoins(&board, type) != 0) return false;
    App_PlaySoundGroup(board.app, kSoundReward);
    Board_AddCoin(&board, x - 40, y, type, kFromEnemy);
    return true;
}

// The hammer costs no sun, but plants do: the less there is, the more comes.
bool DropSuns(Board& board, int x, int y, int times, int roll) {
    if (!IsHammerLevel(*board.app)) return false;
    const int limit = board.sun > 500 ? 2800 : board.sun > 350 ? 3100 : board.sun > 200 ? 3700 : 5000;
    if (roll < 2500 * times || roll >= limit * times) return false;
    PlayGroup(*board.app, kSoundReward);
    for (int away : {20, 40, 60}) Board_AddCoin(&board, x - away, y, CoinKind::Sun, kFromEnemy);
    return true;
}

// Chances of 30,000.
int GardenPlantChance(const Board& board) {
    const App& app = *board.app;
    const App& gardens = *app.garden->app;
    if (!HasFinished(gardens) || ZenGarden_IsFull(gardens.garden, true)) return 0;
    if (app.mode == Mode::Adventure && HasFinished(app)) return 24;
    return IsEndlessSurvival(app.mode) ? 3 : 12;
}
int ChocolateChance(const Board& board) {
    const App& app = *board.app;
    const Player& player = *app.garden->app->player;
    if (player.bought[wares::kSnail] == 0 || player.chocolate - 1000 >= 10) return 0;
    if (app.mode == Mode::Adventure && HasFinished(app)) return 72;
    return IsEndlessSurvival(app.mode) ? 9 : 36;
}
CoinKind PickReward(const Board& board, int times, int roll) {
    const int plant = GardenPlantChance(board), chocolate = plant + ChocolateChance(board);
    if (roll < plant * times) return CoinKind::Present;
    if (roll < chocolate * times) return CoinKind::Chocolate;
    if (roll < (chocolate + 14) * times) return board.app->player->bought[wares::kSlot] >= 1 ? CoinKind::Diamond : CoinKind::Gold;
    if (roll < (chocolate + 250) * times) return CoinKind::Gold;
    return roll < (chocolate + 2500) * times ? CoinKind::Silver : CoinKind::None;
}

// The level before the shop opens: no more money than the first things cost.
bool HasEnough(Board& board, CoinKind type) {
    const int next = g_newRecordsApp->player->bought[wares::kSlot] + 1, price = next == 1 ? 75 : next == 2 ? 500 : next == 3 ? 2000 : 8000;
    return Board_CoinValueLying41f5b0(&board) + Coin_MoneyWorth(type) + board.app->player->money + static_cast<int>(board.mowers.live) * 5 >= price;
}
}  // namespace

// An enemy is gone. Big ones have a chance several times as high.
void Board_DropReward(Board* board, int x, int y, int times) {
    App& app = *board->app;
    if (DropPresent(*board, x, y, 22, CoinKind::MoreGames)) return;
    if (DropPresent(*board, x, y, 36, CoinKind::MorePuzzles)) return;
    int roll = RandomBelow(30000);
    const bool firstMoney = IsFirstAdventure(app) && board->level == 11;
    if (firstMoney && !board->moneyDropped && board->wavesStarted > 5) roll = 1000;
    if (app.mode == Mode::Columns) roll *= 5;
    if (DropSuns(*board, x, y, times, roll)) return;
    if (board->wavesInRound > 70) return;
    const CoinKind type = PickReward(*board, times, roll);
    if (type == CoinKind::None || (IsNutLevel(app) && type <= CoinKind::Diamond) || (firstMoney && HasEnough(*board, type))) return;
    PlayGroup(app, kSoundReward);
    Board_AddCoin(board, x - 40, y, type, kFromEnemy);
    board->moneyDropped = true;
}
REPLACE_VOID(0x420960, 12, Board_DropReward, edi, s0, s1, s2)

// Everything in a circle and near its row burns or takes 1,800; ladders there go too. The number of enemies killed.
int Board_KillInRadius(Board* board, int row, int x, int y, int radius, int rows, bool burn, int flags) {
    int killed = 0;
    for (Zombie& z : Each<Zombie>(board)) {
        if (!Zombie_CanBeTarget(&z, flags)) continue;
        Rect box;
        Zombie_HitBox(&box, &z);
        const int away = z.type == ZombieKind::Boss ? 0 : z.row - row;
        if (away > rows || away < -rows || !Rect_NearCircle(&box, x, y, radius)) continue;
        if (burn) Zombie_Burn(&z);
        else Zombie_TakeDamage(&z, 18, 1800);
        killed += z.gone || IsDying(z);
    }
    const auto notBelow = [](int value, int least) { return value <= least ? least : value; };
    const int column = notBelow(Board_PixelToColumn(board, x, y), 0), middle = notBelow(Board_PixelToRow(board, notBelow(x, 40), y), 0);
    for (GridItem& item : Each<GridItem>(board)) {
        const int across = item.column - column, down = item.row - middle;
        if (item.type == ItemKind::Ladder && across <= rows && across >= -rows && down <= rows && down >= -rows) GridItem_Remove(&item);
    }
    return killed;
}
REPLACE(0x421460, 32, Board_KillInRadius, s0, s1, s2, s3, s4, s5, s6, s7)

// Reasons against taking a plant to this scene, one bit each; 0 when there is none.
int Board_PlantFitsScene(Board* board, PlantKind type) {
    enum { kSleepsByDay = 1, kNeedsWater = 2, kNeedsGraves = 4, kNeedsFog = 8, kNeedsRoof = 16, kNotOnRoof = 32, kNobodySleeps = 128 };
    const Scene scene = board->scene;
    const bool roof = IsOneOf(scene, Scene::Roof, Scene::RoofNight);
    int reasons = IsMushroom(type) && !IsDark(scene) ? kSleepsByDay : 0;
    if (type == PlantKind::CoffeeBean && IsDark(scene)) reasons |= kNobodySleeps;
    if (type == PlantKind::GraveBuster && !Board_IsPlainNight(board)) reasons |= kNeedsGraves;
    if (type == PlantKind::Plantern && !Board_HasFog(board)) reasons |= kNeedsFog;
    if (type == PlantKind::FlowerPot && !roof) reasons |= kNeedsRoof;
    if (roof && IsOneOf(type, PlantKind::Spikeweed, PlantKind::Spikerock)) reasons |= kNotOnRoof;
    const bool water = IsOneOf(scene, Scene::Pool, Scene::Fog);
    if (!water && IsOneOf(type, PlantKind::LilyPad, PlantKind::TangleKelp, PlantKind::SeaShroom, PlantKind::Cattail)) reasons |= kNeedsWater;
    return reasons;
}
REPLACE(0x420810, 0, Board_PlantFitsScene, edx, esi)

// The row the player means: tall and flat plants are held differently, and the bean looks for a sleeper near by.
int Board_RowUnderTool(Board* board, PlantKind type, int x, int y) {
    if (IsOneOf(type, PlantKind::CoffeeBean, PlantKind::GraveBuster)) y += 15;
    if (IsOneOf(type, PlantKind::Spikeweed, PlantKind::Spikerock)) y -= 15;
    if (board->app->mode == Mode::Garden && board->scene == Scene::Greenhouse) y -= 25;
    if (type == PlantKind::CoffeeBean) {
        const int column = Board_PixelToColumn(board, x, y);
        for (int lower : {0, 30, -50}) {
            const int row = Board_PixelToRow(board, x, y + lower);
            if (column < 0 || column > 8 || row < 0 || row > 5 || (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro))) continue;
            PlantsOn on;
            Board_PlantsAt(&on, board, column, row);
            if (on.plant && on.plant->asleep) return row;
        }
    }
    return Board_PixelToRow(board, x, y);
}
REPLACE(0x41FED0, 8, Board_RowUnderTool, esi, eax, s0, s1)

// Empties the hand. The lessons go back a step.
void Board_ClearPointer(Board* board) {
    const int advice = board->advice;
    if (board->message->timeLeft > 0 && ((advice >= 5 && advice <= 11) || IsOneOf(advice, 23, 24, 25, 26, 28))) Board_ClearAdvice(advice, board);
    Hand& hand = *board->hand;
    hand.type = PlantKind::None;
    hand.holds = Holds::Nothing;
    hand.slot = -1;
    hand.coin = hand.unusedId = hand.cannon = hand.gardenPlant = 0;
    App_SetCursor(board->app, 0);
    Challenge_PointerCleared(board->challenge);
    const Lesson lesson = board->lesson;
    if (lesson == Lesson::PlantIt) Tutorial_SetState(board, Lesson::TakePacket);
    else if (lesson == Lesson::ShovelTaken) Tutorial_SetState(board, Lesson::TakeShovel);
    else if (IsOneOf(lesson, Lesson::FlowersTaken, Lesson::FlowersMore)) Tutorial_SetState(board, SeedPacket_CanBeTaken(&board->bank->packets[1]) ? Lesson::Flowers : Lesson::FlowersMore);
    else if (IsOneOf(lesson, Lesson::MoreTaken, Lesson::MorePlanted)) Tutorial_SetState(board, SeedPacket_CanBeTaken(&board->bank->packets[1]) ? Lesson::MoreFlowers : Lesson::MorePlanted);
}
REPLACE_VOID(0x415840, 0, Board_ClearPointer, edi)
}  // namespace pvzre
