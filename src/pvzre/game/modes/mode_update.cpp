// The start and the step of every update of the special modes: which rules run in which mode (re/minigames.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Board_SunOnTheWay(Board* board);
void Beghouled_Update(Challenge* challenge);
void Challenge_HammerLesson(Challenge* challenge);
void Challenge_UpdateRainingSeeds(Challenge* challenge);
void Challenge_UpdateStorm(Challenge* challenge);
void IZombie_Update(Challenge* challenge);
void LastStand_UpdateButton(Challenge* challenge);
void Portal_Update(Challenge* challenge);
void Squirrel_UpdateAll(Challenge* challenge);
void TreeOfWisdom_Update(Challenge* challenge);
void VaseBreaker_UpdateHammer(Challenge* challenge);
void ZenGarden_Start(Garden* garden);

namespace {
constexpr int kHandleX = 473;  // the slot machine's handle, from the left edge of the bank
constexpr int kAnimationSlotMachine = 0x62, kSoundWeather = 0x31;

// Where packets cost nothing at first, the bank comes down only when there is sun.
void LowerBank(Board* board) {
    if (board->bank->place.y >= 0) return;
    if (Board_SunOnTheWay(board) + board->sun <= 0 && board->bank->place.y <= -Image_GetHeight(g_pictureBank)) return;
    board->bank->place.y += 2;
    if (board->bank->place.y > 0) board->bank->place.y = 0;
}
template <class... Kinds> void FillBelt(Challenge* challenge, Kinds... kinds) {
    (SeedBank_AddToBelt(challenge->board->bank, kinds), ...);
    challenge->beltTime = 1000;
}
void AddAtStart(Board* board, int column, int row, PlantKind type) {
    Plant* plant = PlantPool_Allocate(&board->plants);
    plant->onBoard = true;
    Plant_Initialise(plant, column, row, type, PlantKind::None);
}
}  // namespace

Challenge* Challenge_Construct(Challenge* challenge) {
    App* app = g_newRecordsApp;
    challenge->app = app;
    challenge->board = app->board;
    challenge->dragging = false;
    challenge->dragX = challenge->dragY = 0;
    challenge->stateTime = challenge->beltTime = challenge->points = challenge->state = 0;
    challenge->redLine = false;
    challenge->lastPacket = PlantKind::None;
    challenge->rounds = challenge->pulls = challenge->chain = 0;
    challenge->animation = 0;
    challenge->column = challenge->row = challenge->vases = challenge->untilDrops = challenge->line = 0;
    for (auto& cloud : challenge->clouds) cloud = 0;
    for (auto& column : challenge->holes) for (bool& hole : column) hole = false;
    for (bool& bought : challenge->upgrades) bought = false;
    if (!app->board || app->mode != Mode::SlotMachine) return challenge;
    const Rect& bank = challenge->board->bank->place;
    const int x = bank.x + kHandleX, y = bank.y;
    Reanim_EnsureLoaded(kAnimationSlotMachine, 1);
    Animation* machine = App_AddReanim(challenge->app, static_cast<float>(x - 377.0), static_cast<float>(y - 20.0), 0, kAnimationSlotMachine);
    machine->rate = 0;
    machine->hanging = true;
    challenge->animation = machine->id;
    return challenge;
}
REPLACE(0x422D50, 0, Challenge_Construct, esi)

void Challenge_Start(Challenge* challenge) {
    using K = PlantKind;
    App* app = challenge->app;
    if (app->mode == Mode::Rain) {
        challenge->stateTime = 100;
        PlaySound(app, kSoundWeather);
    }
    if (IsStormLevel(*app)) {
        constexpr int kFlashesEarly = 6;
        challenge->state = kFlashesEarly;
        challenge->stateTime = 150;
        PlaySound(app, kSoundWeather);
    }
    if (IsBossLevel(*app)) FillBelt(challenge, K::CabbagePult, K::Jalapeno, K::CabbagePult, K::IceShroom);
    if (app->mode == Mode::Garden) {
        app->garden->shown = 0;
        ZenGarden_Start(app->garden);
    }
    if (challenge->app->mode == Mode::Columns) FillBelt(challenge, K::PotatoMine, K::TallNut, K::MelonPult, K::MagnetShroom, K::CoffeeBean, K::MelonPult);
    if (challenge->app->mode == Mode::StormyNight) FillBelt(challenge, K::Peashooter, K::IceShroom);
    if (IsZombiePuzzle(*challenge->app)) Challenge_PlacePuzzlePlants(challenge);
    if (IsVaseLevel(*challenge->app)) Challenge_PlaceVases(challenge);
    if (IsFirstAdventure(*challenge->app) && challenge->board->level == 5) {  // three to dig up
        AddAtStart(challenge->board, 5, 1, K::Peashooter);
        AddAtStart(challenge->board, 7, 2, K::Peashooter);
        AddAtStart(challenge->board, 6, 3, K::Peashooter);
    }
    if (challenge->app->mode == Mode::BeghouledTwist) challenge->column = challenge->row = -1;
    if (challenge->app->mode == Mode::Tree) TreeOfWisdom_Construct(challenge);
}
REPLACE_VOID(0x422F20, 0, Challenge_Start, eax)

void Challenge_Update(Challenge* challenge) {
    App& app = *challenge->app;
    if (IsStormLevel(app)) Challenge_UpdateStorm(challenge);
    if (challenge->board->paused) {
        if (app.mode == Mode::BeghouledTwist) challenge->column = challenge->row = -1;
        return;
    }
    if (app.mode == Mode::Rain || IsStormLevel(app)) Challenge_UpdateRain(challenge);
    constexpr int kInPlay = 3;
    if (app.state != kInPlay && app.mode != Mode::Tree) return;
    if (Board_HasBelt(challenge->board)) Challenge_UpdateConveyor(challenge);
    if (IsMatchThree(app.mode)) Beghouled_Update(challenge);
    if (IsVaseLevel(app)) VaseBreaker_UpdateHammer(challenge);
    if (IsVaseLevel(app) || IsHammerLevel(app)) LowerBank(challenge->board);
    if (IsHammerLevel(app)) Challenge_HammerLesson(challenge);
    if (IsZombiePuzzle(app)) IZombie_Update(challenge);
    if (app.board && app.mode == Mode::SlotMachine) Challenge_UpdateSlotMachine(challenge);
    if (app.mode == Mode::DoubleSpeed) Board_UpdateLevel(challenge->board);
    if (app.mode == Mode::Rain) Challenge_UpdateRainingSeeds(challenge);
    if (app.mode == Mode::Gates) Portal_Update(challenge);
    if (app.board && app.mode == Mode::HiddenAnimals) Squirrel_UpdateAll(challenge);
    if (app.mode == Mode::Aquarium) Zombiquarium_Update(challenge);
    if (app.mode == Mode::Tree) TreeOfWisdom_Update(challenge);
    if (app.mode == Mode::Unfinished && challenge->board->counter == 3000) {
        constexpr int kSoundNo = 0x44;
        PlaySound(&app, kSoundNo);
        PlaySample(&app, g_soundLost);
    }
    if (app.mode == Mode::LastStand) LastStand_UpdateButton(challenge);
    Animation* animation = FindAnimation(app, challenge->animation);
    if (animation && animation->hanging) Reanim_Update(animation);
}
REPLACE_VOID(0x428200, 0, Challenge_Update, eax)
}  // namespace pvzre
