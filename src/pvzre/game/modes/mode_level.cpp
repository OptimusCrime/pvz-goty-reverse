// What is special about a mode when its level begins: who may come, the first times, advice (re/minigames.md).
#include "game/modes/mode_field.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
void Beghouled_AddNewPlants(Challenge* challenge, MatchField* before, MatchField* field);
void Beghouled_FillField(Challenge* challenge, MatchField* field, bool runsAllowed);
void Beghouled_ReadField(MatchField* field, Challenge* challenge);
void Beghouled_UpdatePackets(Challenge* challenge);
void Challenge_AllowRandomZombies(Challenge* challenge);
void IZombie_ShowGoal(Challenge* challenge);
void Portal_StartLevel(Challenge* challenge);
void Squirrel_PlaceAll(Challenge* challenge);
void VaseBreaker_ShowShovelAdvice(Challenge* challenge);
Zombie* Zombiquarium_AddZombie(Challenge* challenge);

namespace {
bool IsBetween(Mode mode, Mode first, Mode last) { return mode >= first && mode <= last; }

template <class... Kinds> void Allow(Challenge* challenge, Kinds... kinds) { ((challenge->board->allowed[static_cast<int>(kinds)] = true), ...); }

void AllowByMode(Challenge* challenge) {
    using Z = ZombieKind;
    const App& app = *challenge->app;
    const auto allow = [challenge](auto... kinds) { Allow(challenge, kinds...); };
    if (IsBetween(app.mode, Mode::SurvivalFirst, Mode::SurvivalLast)) {
        if (challenge->rounds != 0) return Challenge_AllowRandomZombies(challenge);
        allow(Z::Ordinary, Z::Cone);
        if (app.mode > Mode::SurvivalNormalLast) allow(Z::Bucket);
        return;
    }
    if (app.mode == Mode::DoubleSpeed) return allow(Z::Ordinary, Z::Cone, Z::DolphinRider, Z::PoleVaulter);
    if (app.mode == Mode::Pogos) return allow(Z::Pogo);
    if (IsBungeeLevel(app)) return allow(Z::Ordinary, Z::Bucket, Z::Cone, Z::Ladder);
    if (app.mode == Mode::BigSun) return allow(Z::Ordinary, Z::Bucket, Z::Cone, Z::Football, Z::PoleVaulter, Z::JackInTheBox);
    if (app.mode == Mode::Gates) return allow(Z::Ordinary, Z::Bucket, Z::Football, Z::Balloon);
    if (IsSmallZombieLevel(app)) return allow(Z::Ordinary, Z::Cone, Z::Football, Z::Snorkel);
    if (app.mode == Mode::BigPlants) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::ScreenDoor, Z::Football, Z::JackInTheBox);
    if (app.mode == Mode::Rain) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::ScreenDoor, Z::Football, Z::Newspaper, Z::JackInTheBox, Z::Bungee);
    if (app.mode == Mode::HeavyShots) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::ScreenDoor, Z::Balloon);
    if (IsHammerLevel(app)) return allow(Z::Ordinary, Z::Cone, Z::Bucket);
    if (app.mode == Mode::IceAge) return allow(Z::BobsledTeam, Z::IceMachine);
    if (app.mode == Mode::FogFree) return allow(Z::Balloon);
    if (IsOneOf(app.mode, Mode::Beghouled, Mode::BeghouledTwist)) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::ScreenDoor, Z::Football, Z::Newspaper);
    if (app.mode == Mode::LastStand)
        return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::ScreenDoor, Z::Football, Z::Newspaper, Z::JackInTheBox, Z::PoleVaulter, Z::DolphinRider, Z::Ladder);
    if (app.mode == Mode::Columns) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::Football);
    if (app.mode == Mode::StormyNight) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::DolphinRider, Z::IceMachine, Z::JackInTheBox);
    if (app.mode == Mode::PlantHeads) return allow(Z::PeaHead, Z::NutHead);
    if (app.mode == Mode::PlantHeads2) return allow(Z::PeaHead, Z::NutHead, Z::JalapenoHead, Z::GatlingHead, Z::SquashHead, Z::TallNutHead);
    if (app.board && app.mode == Mode::NutsOnly) return allow(Z::Ordinary, Z::Cone);
    if (IsOneOf(app.mode, Mode::NutBowling, Mode::Adventure)) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::PoleVaulter, Z::Newspaper);
    if (app.mode == Mode::NutBowling2) return allow(Z::Ordinary, Z::Cone, Z::Bucket, Z::PoleVaulter, Z::Newspaper, Z::Dancer, Z::ScreenDoor);
    if (IsStormLevel(app)) return allow(Z::Ordinary, Z::Cone, Z::DolphinRider, Z::Balloon);
    allow(Z::Ordinary, Z::Cone, Z::Bucket);
}
}  // namespace

void Challenge_SetAllowedZombies(Challenge* challenge) {
    AllowByMode(challenge);
    // The yeti, once the player has come to its level a second time.
    const App& app = *challenge->app;
    constexpr int kYeti = static_cast<int>(ZombieKind::Yeti);
    if (!app.player || app.player->finished <= 0 || (app.player->finished < 2 && app.player->level < g_zombieRows[kYeti].firstLevel)) return;
    if (!IsHammerLevel(app) && !IsSmallZombieLevel(app)) Allow(challenge, ZombieKind::Yeti);
}
REPLACE_VOID(0x4293C0, 0, Challenge_SetAllowedZombies, esi)

namespace {
constexpr int kAdviceSurvive = 0x3F, kAdviceFeed = 0x32;

void FirstWaveIn(Challenge* challenge, int time) { challenge->board->nextWaveIn = challenge->board->waveWait = time; }

void ShowGoal(Challenge* challenge, const char* name) {
    NamedText text(name);
    Message_Show(challenge->board->message, &text, kAdviceStyle);
    challenge->board->advice = -1;
}
void ShowFlagsToSurvive(Challenge* challenge, int flags, int style) {
    Text goal;
    {
        NamedText text(names::surviveFlags);
        Text_ReplaceNumber(&goal, &text, names::flagsPlace, flags);
    }
    ShowAdviceOnce(challenge->board, kAdviceSurvive, &goal, style);
    String_Free(&goal);
}
// The same words by way of a text that is there before (its room is taken and given back in the original's order).
void ShowFlagsOfSurvival(Challenge* challenge, int flags) {
    constexpr int kAll = -1;
    NamedText goal(names::emptyText);
    {
        NamedText text(names::surviveFlags);
        Text made;
        Text_ReplaceNumber(&made, &text, names::flagsPlace, flags);
        String_AssignPart(&goal, &made, 0, kAll);
        String_Free(&made);
    }
    ShowAdviceOnce(challenge->board, kAdviceSurvive, &goal);
}
void StartSurvival(Challenge* challenge) {
    constexpr int kLastStandStyle = 13;
    const Mode mode = challenge->app->mode;
    if (challenge->rounds != 0) return;
    if (mode == Mode::LastStand) ShowFlagsToSurvive(challenge, 5, kLastStandStyle);
    else if (IsBetween(mode, Mode::SurvivalFirst, Mode::SurvivalNormalLast)) ShowFlagsOfSurvival(challenge, 5);
    else if (IsBetween(mode, Mode::SurvivalHardFirst, Mode::SurvivalHardLast)) ShowFlagsOfSurvival(challenge, 10);
    else if (IsBetween(mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast)) ShowAdviceOnce(challenge->board, kAdviceSurvive, names::surviveEndless);
}
void StartMatchThree(Challenge* challenge) {
    FirstWaveIn(challenge, 200);
    challenge->stateTime = 1500;
    MatchField before, field;
    Beghouled_ReadField(&before, challenge);
    Beghouled_ReadField(&field, challenge);
    Beghouled_FillField(challenge, &field, false);
    Beghouled_AddNewPlants(challenge, &before, &field);
    Beghouled_UpdatePackets(challenge);
    ShowGoal(challenge, challenge->app->mode == Mode::Beghouled ? names::matchDrag : names::matchTurn);
}
}  // namespace

void Challenge_InitLevel(Challenge* challenge) {
    constexpr int kHammerInHand = 7, kStormBegins = 5, kLessonSlotMachine = 13, kIcePlace = 400, kForEver = 0x7FFFFFFF;
    const App& app = *challenge->app;
    const auto is = [&app](auto... modes) { return IsOneOf(app.mode, modes...); };
    Board* board = challenge->board;
    if (IsHammerLevel(app)) {
        board->hand->holds = kHammerInHand;
        FirstWaveIn(challenge, 200);
    }
    if (IsStormLevel(app)) {
        challenge->state = kStormBegins;
        challenge->stateTime = 400;
    }
    if (is(Mode::IceAge))
        for (int row = 0; row < 6; ++row) {
            constexpr int kWater = 2;
            if (board->rowKinds[row] == kWater) continue;
            board->iceFrom[row] = kIcePlace;
            board->iceTime[row] = kForEver;
        }
    if (IsNutLevel(app)) {
        FirstWaveIn(challenge, 200);
        SeedBank_AddToBelt(board->bank, PlantKind::WallNut);
        challenge->beltTime = 400;
        challenge->redLine = true;
    }
    if (is(Mode::NutsOnly, Mode::HiddenAnimals))
        for (int column = 0; column < 9; ++column)
            for (int row = 0; row < 5; ++row) Board_AddPlantWithEffects(board, column, row, PlantKind::WallNut, PlantKind::None);
    if (IsBetween(app.mode, Mode::VaseFirst, Mode::VaseLast) || (app.mode == Mode::Adventure && app.player->level == 35)) VaseBreaker_ShowShovelAdvice(challenge);
    if (IsSmallZombieLevel(app) || IsStormLevel(app) || IsBungeeLevel(app) || is(Mode::StormyNight)) {
        FirstWaveIn(challenge, 200);
        challenge->beltTime = 200;
    }
    StartSurvival(challenge);
    if (is(Mode::Picture2)) ShowGoal(challenge, names::picture2Goal);
    if (is(Mode::Picture3)) ShowGoal(challenge, names::picture3Goal);
    if (is(Mode::Picture)) ShowGoal(challenge, names::pictureGoal);
    if (app.board && is(Mode::SlotMachine)) Tutorial_SetState(board, kLessonSlotMachine);
    if (is(Mode::Beghouled, Mode::BeghouledTwist)) StartMatchThree(challenge);
    if (app.board && is(Mode::Adventure) && IsOneOf(app.player->level, 10, 20, 30)) {
        FirstWaveIn(challenge, 100);
        challenge->beltTime = 200;
    }
    if (is(Mode::Gates)) Portal_StartLevel(challenge);
    if (is(Mode::Columns)) {
        board->wavesStarted = 9;
        board->nextWaveIn = 2400;
    }
    if (is(Mode::FogFree, Mode::IceAge)) board->nextWaveIn = 4500;
    if (is(Mode::Pogos)) board->nextWaveIn = 5500;
    if (is(Mode::Aquarium)) {
        constexpr int kUntilClicked = 9;
        ShowAdviceOnce(board, kAdviceFeed, names::swimmersFeed, kUntilClicked);
        Zombiquarium_AddZombie(challenge);
        Zombiquarium_AddZombie(challenge);
    }
    if (app.board && IsBetween(app.mode, Mode::ZombiePuzzleFirst, Mode::ZombiePuzzleLast)) IZombie_ShowGoal(challenge);
    if (app.board && is(Mode::HiddenAnimals)) Squirrel_PlaceAll(challenge);
}
REPLACE_VOID(0x423280, 4, Challenge_InitLevel, s0)
}  // namespace pvzre
