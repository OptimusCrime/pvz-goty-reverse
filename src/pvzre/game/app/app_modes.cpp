// Which kind of level this is: by the mode, or by the level of the adventure that is played the same way (re/levels.md, re/app_life.md).
#include "game/app/app_originals.h"

namespace pvzre {
bool App_IsSurvival(App* app) { return Between(app->mode, Mode::SurvivalFirst, Mode::SurvivalLast); }
REPLACE(0x458F20, 0, App_IsSurvival, eax)

bool App_IsPuzzle(App* app) { return Between(app->mode, Mode::VaseFirst, Mode::ZombiePuzzleLast); }
REPLACE(0x458F40, 0, App_IsPuzzle, eax)

// The mini-games and the hidden games.
bool App_IsSpecialMode(App* app) { return app->mode != Mode::Adventure && !App_IsPuzzle(app) && !App_IsSurvival(app); }
REPLACE(0x458F60, 0, App_IsSpecialMode, eax)

bool App_IsMode49(App* app) { return app->board && app->mode == Mode::HiddenAnimals; }
REPLACE(0x459000, 0, App_IsMode49, eax)

bool App_IsMode46(App* app) { return app->board && app->mode == Mode::NutsOnly; }
REPLACE(0x459070, 0, App_IsMode46, eax)

bool App_IsSlotMachine(App* app) { return app->board && app->mode == Mode::SlotMachine; }
REPLACE(0x4590C0, 0, App_IsSlotMachine, eax)

bool App_IsZombiePuzzle(App* app) { return app->board && Between(app->mode, Mode::ZombiePuzzleFirst, Mode::ZombiePuzzleLast); }
REPLACE(0x459020, 0, App_IsZombiePuzzle, eax)

bool App_IsVasePuzzle(App* app) { return Between(app->mode, Mode::VaseFirst, Mode::VaseLast) || (app->mode == Mode::Adventure && app->player->level == 35); }
REPLACE(0x459140, 0, App_IsVasePuzzle, ecx)

bool App_IsHammerLevel(App* app) { return app->board && ModeOrLevel(app, Mode::Hammer, 15); }
REPLACE(0x4590E0, 0, App_IsHammerLevel, ecx)

bool App_IsSmallZombieLevel(App* app) { return app->board && ModeOrLevel(app, Mode::SmallZombies, 25); }
REPLACE(0x459110, 0, App_IsSmallZombieLevel, ecx)

bool App_IsStorm(App* app) { return app->board && ModeOrLevel(app, Mode::NoFog, 40); }
REPLACE(0x459170, 0, App_IsStorm, ecx)

bool App_IsBungeeLevel(App* app) { return app->board && ModeOrLevel(app, Mode::Bungees, 45); }
REPLACE(0x4591A0, 0, App_IsBungeeLevel, ecx)

bool App_IsFinalBoss(App* app) { return app->board && ModeOrLevel(app, Mode::Boss, 50); }
REPLACE(0x459220, 0, App_IsFinalBoss, ecx)

bool App_IsNutLevel(App* app) { return app->board && (app->mode == Mode::NutBowling2 || ModeOrLevel(app, Mode::NutBowling, 5)); }
REPLACE(0x459090, 0, App_IsNutLevel, ecx)

// The levels of the adventure with a belt that no other game repeats.
bool App_IsFirstBelts(App* app) { return app->board && app->mode == Mode::Adventure && IsOneOf(app->player->level, 10, 20, 30); }
REPLACE(0x4591D0, 0, App_IsFirstBelts, ecx)

// Levels without the bank of packets on top.
bool App_NoSeedBank(App* app) {
    return IsOneOf(app->mode, Mode::Rain, Mode::Advert, Mode::Credits, Mode::Garden, Mode::Tree) || App_IsHammerLevel(app) || App_IsMode49(app) || App_IsVasePuzzle(app);
}
REPLACE(0x459250, 0, App_NoSeedBank, ecx)

// Waves come without a pause and without an end by the last one: the level is won by something else.
bool App_WavesGoOn(App* app) {
    const Mode mode = app->mode;
    if (app->board && (IsOneOf(mode, Mode::Picture, Mode::Picture2, Mode::Picture3, Mode::SlotMachine) || App_IsFinalBoss(app))) return true;
    return IsOneOf(mode, Mode::Beghouled, Mode::BeghouledTwist, Mode::Advert, Mode::Credits);
}
REPLACE(0x458F90, 0, App_WavesGoOn, ecx)

bool App_IsFirstAdventure(App* app) { return app->mode == Mode::Adventure && !HasFinished(app->player); }
REPLACE(0x4599B0, 0, App_IsFirstAdventure, eax)

// An ordinary level is being played, not the garden, the tree or a film.
bool App_LevelRuns(Board* board) {
    const App* app = board->app;
    return !IsOneOf(app->mode, Mode::Unfinished, Mode::Advert, Mode::Credits, Mode::Garden, Mode::Tree) && app->state == AppState::Playing;
}
REPLACE(0x40C280, 0, App_LevelRuns, eax)
}  // namespace pvzre
