// Clicks in the special modes (re/minigames.md, re/puzzle_rules.md, re/puzzles.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Board_SunOnTheWay(Board* board);
int Challenge_MayPlant(Challenge* challenge, int column, int row, PlantKind type);
void BeghouledTwist_Click(Challenge* challenge, int x, int y);
void Challenge_PuzzleDone(Challenge* challenge, int column, int row);
void Hammer_HitZombie(Challenge* challenge, int x, int y);
int IZombie_PacketToZombie(int packet);
void IZombie_PlaceZombie(Challenge* challenge, ZombieKind type, int column, int row);
void VaseBreaker_ClickVase(Challenge* challenge, GridItem* vase);
void VaseBreaker_TalkBetweenRounds(Challenge* challenge);
Zombie* Zombiquarium_AddZombie(Challenge* challenge);
void Zombiquarium_Click(Challenge* challenge, int x, int y);

namespace {
enum HitKind { kNothing = 0, kPlantHit = 1, kCoin = 3, kSlotHandle = 18, kVaseHit = 19 };
constexpr int kAnyAdvice = -1;
}  // namespace

// The aquarium's shop: another swimmer, or the trophy.
void Zombiquarium_ClickPacket(Challenge* challenge, Packet* packet) {
    constexpr PlantKind kSwimmer{58}, kTrophy{59};
    constexpr int kMostZombies = 100, kLessonBuy = 0x13, kLessonBought = 0x14, kAdviceBuy = 0x33, kSoundIntoWater = 0x13, kParticlesSplash = 0x16;
    const int cost = Board_PlantCostNow(challenge->board, packet->type, PlantKind::None);
    if (cost > Board_SunOnTheWay(challenge->board) + challenge->board->sun) return;
    if (packet->type == kSwimmer) {
        if (Board_CountZombies(challenge->board) > kMostZombies) return;
        if (challenge->board->lesson == kLessonBuy) {
            Board_ClearAdvice(kAdviceBuy, challenge->board);
            Board_StopTutorialArrow(challenge->board);
            challenge->board->lesson = kLessonBought;
        }
        const Zombie* zombie = Zombiquarium_AddZombie(challenge);
        PlaySound(challenge->app, kSoundIntoWater);
        AddParticles(challenge->app, static_cast<float>(zombie->x + 60.0), static_cast<float>(zombie->y + 20.0), 400000, kParticlesSplash);
    } else if (packet->type == kTrophy) {
        Challenge_PuzzleDone(challenge, 2, 0);
        EndMessage(challenge->board);
    }
    Board_SpendSun(challenge->board, cost);
}
REPLACE_VOID(0x42B880, 4, Zombiquarium_ClickPacket, s0, eax)

namespace {
// The handle of the slot machine: three packets begin to turn, if the sun is enough.
void PullHandle(Challenge* challenge) {
    constexpr int kPrice = 25, kTurns = 400, kRolling = 4, kLessonPulled = 14;
    if (!Board_SpendSun(challenge->board, kPrice)) return;
    for (int i = 0; i < 3; ++i) {
        Packet& packet = challenge->board->bank->packets[i];
        packet.turned = 0;
        packet.turning = kTurns;
        SeedPacket_RollSlot(&packet);
    }
    Reanim_PlayAndStart(&AnimationOf(challenge->app, challenge->animation), names::partPull, 3, 0, 36);
    challenge->state = kRolling;
    Tutorial_SetState(challenge->board, kLessonPulled);
    Board_ClearAdvice(kAnyAdvice, challenge->board);
    ++challenge->pulls;
    PlaySample(challenge->app, g_soundSlotMachine);
}
}  // namespace

// A click on the board, before the ordinary rules see it. True: it is used up. A negative number of clicks is the other button.
bool Challenge_Click(Challenge* challenge, Hit* hit, int x, int y, int clicks) {
    constexpr int kInPlay = 3, kHoldsHammer = 7;
    App* app = challenge->app;
    const Mode mode = app->mode;
    if (mode == Mode::Garden) return ZenGarden_Click(app->garden, x, y, clicks, hit);
    if (app->state != kInPlay) return false;
    Board* board = challenge->board;
    if (Board_ShowsVaseNext(board) && app->neighbourLine != -1) { VaseBreaker_TalkBetweenRounds(challenge); return true; }
    if (hit->kind == kCoin && clicks >= 0) return false;
    if (IsMatchThree(mode) && challenge->state != 0) return false;
    if (mode == Mode::Beghouled && hit->kind == kPlantHit) {
        if (IsPlaying(*board)) {
            challenge->dragging = true;
            challenge->dragX = x;
            challenge->dragY = y;
        }
        return true;
    }
    if (mode == Mode::BeghouledTwist) BeghouledTwist_Click(challenge, x, y);
    if (app->board && app->mode == Mode::SlotMachine && hit->kind == kSlotHandle && board->hand->holds == 0 && challenge->state == 0) { PullHandle(challenge); return true; }
    if (IsHammerLevel(*app) && hit->kind == kNothing && board->hand->holds == kHoldsHammer && clicks >= 0) { Hammer_HitZombie(challenge, x, y); return true; }
    if (app->mode == Mode::Aquarium) {
        if (clicks <= -1) { PlaySample(app, g_soundTapGlass); return true; }
        if (hit->kind == kNothing) { Zombiquarium_Click(challenge, x, y); return true; }
    }
    if (!IsVaseLevel(*app) || hit->kind != kVaseHit) return false;
    VaseBreaker_ClickVase(challenge, static_cast<GridItem*>(hit->what));
    Board_ClearPointer(challenge->board);
    return true;
}
REPLACE(0x425A50, 16, Challenge_Click, s0, eax, s1, s2, s3)

// Puts down the zombie in the hand.
void IZombie_ClickWithZombie(Challenge* challenge, int x, int y, int clicks) {
    constexpr PlantKind kRopePacket{66};
    constexpr int kAdviceRope = 0x36, kAdviceLine = 0x35, kAdviceShort = 6, kSoundPlaced = 7, kSoundNo = 9;
    int column = -1, row = -1;
    if (clicks >= 0) {
        const PlantKind type = challenge->board->hand->type;
        int under = y;  // some things are held higher or lower than they stand
        if (IsOneOf(type, PlantKind::CoffeeBean, PlantKind::GraveBuster)) under += 15;
        if (IsOneOf(type, PlantKind::Spikeweed, PlantKind::Spikerock)) under -= 15;
        if (challenge->board->app->mode == Mode::Garden && challenge->board->scene == Scene::Greenhouse) under -= 25;
        column = Board_PixelToColumn(challenge->board, x, under);
        row = Board_RowUnderTool(challenge->board, challenge->board->hand->type, x, y);
    }
    if (column == -1 || row == -1) {
        Board_DropPacketBack(challenge->board);
        PlaySound(challenge->app, kSoundNo);
        return;
    }
    Board* board = challenge->board;
    if (Challenge_MayPlant(challenge, column, row, board->hand->type) != 0) {
        Board_ClearAdvice(kAnyAdvice, board);
        if (challenge->board->hand->type == kRopePacket) ShowAdviceOnce(challenge->board, kAdviceRope, names::brainsRopeOnPlants, kAdviceShort);
        else ShowAdviceOnce(challenge->board, kAdviceLine, names::brainsBeyondLine, kAdviceShort);
        return;
    }
    if (!challenge->app->freePlanting) {
        const int cost = Board_PlantCostNow(board, board->hand->type, board->hand->copied);
        if (!Board_SpendSun(challenge->board, cost)) return;
    }
    Board_ClearAdvice(kAdviceRope, challenge->board);
    Board_ClearAdvice(kAdviceLine, challenge->board);
    const ZombieKind zombie{IZombie_PacketToZombie(static_cast<int>(challenge->board->hand->type))};
    IZombie_PlaceZombie(challenge, zombie, column, row);
    SeedPacket_WasPlanted(&challenge->board->bank->packets[challenge->board->hand->slot]);
    PlaySound(challenge->app, kSoundPlaced);
    Board_ClearPointer(challenge->board);
}
REPLACE_VOID(0x42DE00, 16, IZombie_ClickWithZombie, s0, s1, s2, s3)
}  // namespace pvzre
