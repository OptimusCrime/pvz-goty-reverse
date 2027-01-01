// Questions about the level as a whole: its end, its lessons, belt, meter, flags, graves (re/levels.md, re/level_end.md, re/board_life.md).
#include "framework/tables/program_table.h"
#include "game/board/board_walk.h"
#include "replace.h"

namespace pvzre {
bool Board_ShovelLesson(Intro* intro) { return intro->board->lesson >= Lesson::TakeShovel && intro->board->lesson <= Lesson::DigOn; }
REPLACE(0x440760, 0, Board_ShovelLesson, eax)

bool Board_IsEnding(Board* board) { return board->won || board->nextRoundIn > 0 || board->fadeOut >= 0; }
REPLACE(0x416F30, 0, Board_IsEnding, eax)

bool Board_HoldsPacket(Board* board) { return board->hand->holds >= Holds::Packet && board->hand->holds <= Holds::BarrowPlant; }
REPLACE(0x410160, 0, Board_HoldsPacket, eax)

// Ten waves to a flag; all of them where the first adventure's level has fewer.
int Board_WavesPerFlag(Board* board) { return IsFirstAdventure(*board->app) && board->waves < 10 ? board->waves : 10; }
REPLACE(0x40C530, 0, Board_WavesPerFlag, ecx)

// The last wave before each flag. The very first level has none.
bool Board_IsBigWave(Board* board, int wave) {
    if (IsFirstAdventure(*board->app) && board->level == 1) return false;
    const int perFlag = Board_WavesPerFlag(board);
    return wave % perFlag == perFlag - 1;
}
REPLACE(0x40C560, 4, Board_IsBigWave, edx, s0)

// Flags passed in all rounds. A big wave that is still on the lawn does not count yet.
int Board_FlagsDone(Board* board) {
    const Mode mode = board->app->mode;
    const int perFlag = Board_WavesPerFlag(board);
    int perRound = perFlag;
    if (mode == Mode::LastStand || IsMode(mode, Mode::SurvivalFirst, Mode::SurvivalNormalLast)) perRound = 10;
    else if (IsMode(mode, Mode::SurvivalHardFirst, Mode::SurvivalLast)) perRound = 20;
    const int before = board->challenge->rounds * perRound / perFlag;
    const bool stillFighting = Board_IsBigWave(board, board->wavesStarted - 1) && board->fadeOut < 0 && board->nextRoundIn == 0;
    return before + (stillFighting ? board->wavesStarted - 1 : board->wavesStarted) / perFlag;
}
REPLACE(0x416760, 0, Board_FlagsDone, esi)

// The start of the generator that makes a level come out the same each time it is begun.
int Board_LevelSeed(Board* board) {
    const App& app = *board->app;
    const int own = app.player->number + board->seed;
    return app.mode == Mode::Adventure ? own + 101 * app.player->finished + board->level : own + 101 * board->challenge->rounds + static_cast<int>(app.mode);
}
REPLACE(0x40D550, 0, Board_LevelSeed, ecx)

// The pause between two rounds of the vases, while the neighbour has something to say.
bool Board_ShowsVaseNext(Board* board) { return IsVaseLevel(*board->app) && board->nextRoundIn > 0 && board->app->neighbour != 0; }
REPLACE(0x41E2C0, 0, Board_ShowsVaseNext, edx)

// Mowers that were not needed give money, but not in the first ten levels, nor in the scenes shown for themselves.
bool Board_MowersPay(Board* board) {
    const Intro& intro = *board->intro;
    if (IsOneOf(intro.app->mode, Mode::Advert, Mode::Credits) && !intro.done) return false;
    return !IsFirstAdventure(*board->app) || board->level >= 11;
}
REPLACE(0x420E70, 0, Board_MowersPay, edx)

// Night in the front yard, where graves call zombies: not in levels with rules of their own.
bool Board_IsPlainNight(Board* board) {
    const App& app = *board->app;
    if (IsNutLevel(app) || IsZombiePuzzle(app) || IsVaseLevel(app) || IsMatchThree(app.mode) || IsOneOf(app.mode, Mode::Pogos, Mode::Gates, Mode::LastStand)) return false;
    return board->scene == Scene::Night;
}
REPLACE(0x41FBF0, 0, Board_IsPlainNight, edx)

bool Board_CanHaveGraves(Board* board) {
    const App& app = *board->app;
    if (IsHammerLevel(app) || IsBossLevel(app) || IsZombiePuzzle(app) || IsVaseLevel(app)) return false;
    return !IsOneOf(app.mode, Mode::Unfinished, Mode::Garden, Mode::Tree, Mode::Aquarium) && !(app.board && app.mode == Mode::HiddenAnimals);
}
REPLACE(0x41FCA0, 0, Board_CanHaveGraves, eax)

// Levels to which a belt brings the plants.
bool Board_HasBelt(Board* board) {
    const App& app = *board->app;
    if (IsBossLevel(app) || IsNutLevel(app) || IsSmallZombieLevel(app) || IsStormLevel(app) || IsBungeeLevel(app)) return true;
    if (app.board && (app.mode == Mode::NutsOnly || (app.mode == Mode::Adventure && IsOneOf(app.player->level, 10, 20, 30)))) return true;
    return IsOneOf(app.mode, Mode::Gates, Mode::Columns, Mode::StormyNight);
}
REPLACE(0x41FA00, 0, Board_HasBelt, eax)

// The progress meter: always where something is counted, else once the waves have begun.
bool Board_HasMeter(Board* board) {
    const App& app = *board->app;
    if (IsMatchThree(app.mode) || IsBossLevel(app) || IsZombiePuzzle(app) || (app.board && IsOneOf(app.mode, Mode::SlotMachine, Mode::HiddenAnimals))) return true;
    return board->meter && !WavesGoOn(app) && !IsOneOf(app.mode, Mode::Garden, Mode::Tree) && !IsVaseLevel(app);
}
REPLACE(0x41A880, 0, Board_HasMeter, edx)

// Does the meter have flags on it?
bool Board_MeterSections(Board* board) {
    const App& app = *board->app;
    if ((IsFirstAdventure(app) && board->level == 1) || IsHammerLevel(app) || IsBossLevel(app) || IsZombiePuzzle(app)) return false;
    return !IsMatchThree(app.mode) && app.mode != Mode::Aquarium && !(app.board && IsOneOf(app.mode, Mode::SlotMachine, Mode::HiddenAnimals));
}
REPLACE(0x41A910, 0, Board_MeterSections, edx)

// May the pointer pick something up? Not while paused, behind a window, with most things in hand, or when the picture fades.
bool Board_CanInteract(Board* board) {
    App* app = board->app;
    if (board->paused || CallVirtual(app, &ProgramTable::GetDialogCount) > 0) return false;
    const Holds holds = board->hand->holds;
    const bool handFree = !(holds >= Holds::Packet && holds <= Holds::Shovel) && !(holds >= Holds::WateringCan && holds <= Holds::TreeFood);  // the hammer and the cannon's aim do not matter
    if (!handFree || board->fadeOut >= 0 || board->challenge->state == 8) return false;
    return app->mode == Mode::Advert || app->neighbour == 0;
}
REPLACE(0x4159A0, 0, Board_CanInteract, esi)
}  // namespace pvzre
