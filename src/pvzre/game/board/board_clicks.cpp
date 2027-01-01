// Clicks on the board (re/playing.md), and the typed words that change how it looks (re/board_life.md).
#include <cmath>

#include "framework/tables/program_table.h"
#include "framework/tables/virtual_call.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_CanInteract(Board* board);
bool Board_HitTest(Board* board, int x, int y, Hit* hit);
int Board_CountPlants(Board* board, PlantKind type);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
Plant* Board_AddPlant(Board* board, int column, int row, PlantKind type, PlantKind copied);
void Board_UpdatePointer(Board* board);
void Board_EndAdvice(Board* board);
bool Board_HoldsPacket(Board* board);
void Board_ClickCoins(Coin* coin, int button);
void Board_DropPacketBack(Board* board);
void Board_StopTutorialArrow(Board* board);
bool Board_NextParticleSystem(Board* board, Particles** at);
bool Board_NextTrailEffect420740(Board* board, Animation** at);
void CoinPool_Clear(Pool<Coin>* pool);
void Pool_422410(Pool<GridItem>* pool);
void LawnMowerPool_Clear(Pool<Mower>* pool);

namespace {
constexpr int kPlantHit = 1, kSoundDig = 8, kSoundNo = 9, kSoundTricked = 16, kSoundMoustache = 78, kSoundDance = 100;
constexpr int kMoustacheAchievement = 19, kStaysForEver = 95, kLastStandOver = 10;
bool CanBePressed(const Button* b) { return b && b->pointed && !b->disabled && !b->hidden; }
}  // namespace

// The cannon's second click: where it shall hit. The right button, the edge above the lawn and a second click at once do nothing.
void Board_FireCannon(Board* board, int x, int y, int button) {
    if (button >= 0 && y >= 80) {
        if (board->cannonAimTime > 0) {
            const float dx = static_cast<float>(board->cannonAimX) - static_cast<float>(x), dy = static_cast<float>(board->cannonAimY) - static_cast<float>(y);
            const float sum = static_cast<float>(static_cast<double>(dx) * dx + static_cast<double>(dy) * dy);
            if (static_cast<float>(std::sqrt(static_cast<double>(sum))) < 100) return;
        }
        if (board->hand->holds != Holds::UsablePacket) {
            if (Plant* cannon = board->plants.Find(board->hand->cannon)) Plant_LaunchCob(cannon, x, y);
        }
    }
    Board_ClearPointer(board);
}
REPLACE_VOID(0x413190, 12, Board_FireCannon, eax, s0, s1, s2)

// A click with the shovel or a tool of the garden in the hand.
void Board_ClickWithShovel(Board* board, int x, int y, int button, Holds tool) {
    App& app = *board->app;
    if (button < 0) {
        Board_ClearPointer(board);
        PlayGroup(app, kSoundNo);
        return;
    }
    if (app.mode == Mode::Garden) return ZenGarden_UseHeldTool(app.garden, tool, x, y);
    if (app.mode == Mode::Tree) return TreeOfWisdom_Click(board->challenge, x, y);
    Hit hit;
    Board_HitTest(board, x, y, &hit);
    Plant* plant = static_cast<Plant*>(hit.what);
    if (hit.kind != kPlantHit || plant->type == PlantKind::GraveBuster) {
        PlayGroup(app, kSoundNo);
    } else if (tool == Holds::Shovel) {
        PlayGroup(app, kSoundDig);
        ++board->plantsDug;
        Plant_Remove(plant);
        if (plant->type == PlantKind::Cattail) {  // under a cover its leaf comes back
            PlantsOn on;
            Board_PlantsAt(&on, board, plant->column, plant->row);
            if (on.around) Board_AddPlant(board, plant->column, plant->row, PlantKind::LilyPad, PlantKind::None);
        }
        if (IsOneOf(board->lesson, Lesson::ShovelTaken, Lesson::DigOn)) Tutorial_SetState(board, Board_CountPlants(board, PlantKind::Peashooter) == 0 ? Lesson::AllDug : Lesson::DigOn);
    }
    Board_ClearPointer(board);
}
REPLACE_VOID(0x414570, 8, Board_ClickWithShovel, eax, edx, ecx, s0, s1)

namespace {
void PressMenu(Board* board) {
    App* app = board->app;
    if (CallVirtual(app, &ProgramTable::GetDialog, 17) != nullptr || CallVirtual(app, &ProgramTable::GetDialog, 18) != nullptr) return;
    board->menuButton->pointed = false;
    board->menuButton->pressed = false;
    Board_UpdatePointer(board);
    Board_ClearPointer(board);
    if (board->lesson == Lesson::LeaveGarden) {
        app->levelEnded = 1;
        App_RemoveBoard(app);
        App_StartMode(app, Mode::Adventure, false);
    } else if (IsOneOf(app->mode, Mode::Garden, Mode::Tree, Mode::Advert)) {
        app->levelEnded = 4;
        App_LeaveToMenu(app);
    } else {
        PlaySample(app, g_soundPause);
        GameApp_ShowOptionsDialog(app, false);
    }
}
void PressStart(Board* board) {
    App* app = board->app;
    if (app->mode == Mode::Garden) {
        Board_EndAdvice(board);
        ZenGarden_OpenStore(app->garden);
    } else if (app->mode == Mode::Tree) TreeOfWisdom_OpenStore(board->challenge);
    else if (app->mode == Mode::LastStand) {  // the zombies may come
        board->challenge->state = kLastStandOver;
        board->startButton->hidden = true;
        board->startButton->disabled = true;
        board->nextWaveIn = board->waveWait = 10;
    } else if (app->mode == Mode::Advert) {
        App_ReportIngame(app);
        App_LeaveToMenu(app);
    }
}
}  // namespace

// The buttons act when the mouse is let go.
void Board_MouseUp(Board* board, int x, int y, int button) {
    Widget_MouseUpCounted(AsWidget(board), x, y, button);
    if (board->startButtonPressed) {
        board->startButtonPressed = false;
        return;
    }
    if (board->challenge->app->mode == Mode::Beghouled && Beghouled_EndDrag(board->challenge) && button > 0) return;
    if (CanBePressed(board->menuButton) && Board_CanInteract(board) && button > 0) return PressMenu(board);
    if (CanBePressed(board->startButton) && Board_CanInteract(board) && button > 0) PressStart(board);
}
REPLACE_VOID(0x415A50, 12, Board_MouseUp, ecx, s0, s1, s2)

void Board_MouseMove(Board* board, int x, int y) {
    Widget_MouseMove(board, x, y);
    Challenge_MouseMove(board->challenge, x, y);
}
REPLACE_VOID(0x415CB0, 8, Board_MouseMove, ecx, s0, s1)

namespace {
bool HasMany(const App& app, int ware) { return app.player->bought[ware] > 1000; }  // the shop counts from there
// What the hand holds after a click on this tool; 0 for none, -1 when there is nothing left of it.
int HeldTool(Board* board, int tool) {
    const App& app = *board->app;
    switch (tool) {
    case 7: return HasMany(app, wares::kFertilizer) ? 10 : -1;  // fertilizer
    case 8: return HasMany(app, wares::kBugSpray) ? 11 : -1;  // against the insects
    case 9: return 12;                          // gramophone
    case 10: return HasMany(app, wares::kChocolate) ? 13 : -1; // chocolate
    case 11: return 14;                         // glove
    case 12: return 15;                         // selling
    case 13: return 16;                         // wheelbarrow
    case 14: return !TreeOfWisdom_CanFeed(board->challenge) ? 0 : HasMany(app, wares::kTreeFood) ? 17 : -1;
    default: return 0;
    }
}
}  // namespace

// The shovel or a tool of the garden is taken into the hand.
void Board_PickTool(Board* board, int tool) {
    const App& app = *board->app;
    if (board->paused || (app.state != AppState::Playing && !IsOneOf(board->intro->board->lesson, Lesson::TakeShovel, Lesson::ShovelTaken, Lesson::DigOn))) return;
    Hand& hand = *board->hand;
    if (tool == 5) {
        if (board->lesson == Lesson::TakeShovel) Tutorial_SetState(board, Lesson::ShovelTaken);
        hand.holds = Holds::Shovel;
        PlayGroup(app, 75);
    } else if (tool == 6) {
        if (board->lesson == Lesson::TakeCan) {
            board->lesson = Lesson::WaterIt;
            Text text;
            String_FromC(&text, g_textWaterPlant);
            Message_Show(board->message, &text, 17);
            board->advice = -1;
            String_Free(&text);
            Board_StopTutorialArrow(board);
        }
        hand.holds = Holds::WateringCan;
        PlayGroup(app, kSoundNo);
    } else if (const int holds = HeldTool(board, tool); holds > 0) {
        hand.holds = static_cast<Holds>(holds);
        PlayGroup(app, kSoundNo);
    } else if (holds < 0) PlaySample(board->app, g_soundBuzzer);
    hand.type = PlantKind::None;
}
REPLACE_VOID(0x415120, 0, Board_PickTool, ebx, edx)

namespace {
void SoundOfButton(Board* board, int button) {
    App* app = board->app;
    if (CanBePressed(board->menuButton) && Board_CanInteract(board) && button > 0) PlaySample(app, g_soundGraveButton);
    else if (CanBePressed(board->startButton) && Board_CanInteract(board) && button > 0) {
        if (IsOneOf(app->mode, Mode::Garden, Mode::Tree)) PlaySample(app, g_soundTap);
        else if (IsOneOf(app->mode, Mode::LastStand, Mode::Advert)) PlaySample(app, g_soundGraveButton);
    }
}

// What a click does while the level runs; the order counts.
void ClickOn(Board* board, const Hit& hit, int x, int y, int button) {
    App* app = board->app;
    const Holds holds = board->hand->holds;
    if (hit.kind == 0 && holds == Holds::CannonAim) Board_FireCannon(board, x, y, button);
    else if (hit.kind == 3 && button >= 0) {
        Coin* coin = static_cast<Coin*>(hit.what);
        if (coin->board) Board_ClickCoins(coin, button);
    } else if (holds == Holds::Shovel || (holds >= Holds::WateringCan && holds <= Holds::TreeFood)) Board_ClickWithShovel(board, x, y, button, holds);
    else if (Board_HoldsPacket(board)) Board_ClickWithPlant(board, x, y, button);
    else if (hit.kind == 4) {
        Packet* packet = static_cast<Packet*>(hit.what);
        if (!packet->board->paused) SeedPacket_Click(packet);
    } else if (hit.kind == 15) {
        if (app->mode == Mode::Garden) ZenGarden_NextGarden(app->garden);
        else if (app->mode == Mode::Tree) TreeOfWisdom_Leave(board->challenge);
        PlaySample(board->app, g_soundTap);
    } else if (hit.kind >= 5 && hit.kind <= 14) Board_PickTool(board, hit.kind);
    else if (hit.kind == 1 && button >= 0) Board_AimCannon(static_cast<Plant*>(hit.what), x, y);
}
}  // namespace

// The buttons only sound here; they act when the mouse is let go.
void Board_MouseDown(Board* board, int x, int y, int button) {
    Widget_MouseDownCounted(AsWidget(board), x, y, button);
    board->startButtonPressed = !Board_CanInteract(board);
    if (board->frozenFor > 0) return;
    Hit hit;
    Board_HitTest(board, x, y, &hit);
    if (Challenge_Click(board->challenge, &hit, x, y, button)) return;
    SoundOfButton(board, button);
    if (board->app->state == AppState::Intro && board->app->seedChooser) SeedChooser_EndLawnView(board->app->seedChooser);
    if (board->app->state == AppState::Lost) return Intro_AfterLost(board->intro);
    if (board->app->state == AppState::Intro) Intro_MouseDown(board->intro);
    const App& app = *board->app;
    if (app.developer && !IsVaseLevel(app) && board->nextRoundIn > 0) {
        board->nextRoundIn = 2;
        for (int& time : board->iceTime) if (time > 2) time = 2;
    }
    ClickOn(board, hit, x, y, button);
    Board_UpdatePointer(board);
}
REPLACE_VOID(0x415430, 12, Board_MouseDown, ecx, s0, s1, s2)

void Board_KeyDown(Board* board, int key) {
    constexpr int kEnter = 13, kEscape = 27, kSpace = 32;
    Board_TypedCheat(board, key);
    App* app = board->app;
    const bool garden = IsOneOf(app->mode, Mode::Garden, Mode::Tree);
    if (app->state == AppState::Intro && !garden) return Intro_KeyDown(board->intro, key);
    if (key == kSpace || key == kEnter) {
        if (IsVaseLevel(*app) && board->nextRoundIn > 0 && app->neighbour != 0 && app->neighbourLine != -1) return VaseBreaker_TalkBetweenRounds(board->challenge);
        if (garden) return ZenGarden_ClickDave(app->garden);
    }
    if (key == kSpace) {
        if (!App_CanPause(app)) return;
        PlaySample(app, g_soundPause);
        PauseDialog_Show(board->app);
    } else if (key == kEscape) {
        if (board->hand->holds != Holds::Nothing) Board_DropPacketBack(board);
        else if (Board_CanInteract(board) && board->app->state != AppState::Lost) GameApp_ShowOptionsDialog(board->app, false);
    }
}
REPLACE_VOID(0x41F0C0, 4, Board_KeyDown, ecx, s0)
void Board_KeyChar(Board* board, int letter) { (void)board; (void)letter; }  // typed letters mean nothing here
REPLACE_VOID(0x41F1F0, 4, Board_KeyChar, ecx, s0)

// All zombies with moustaches.
void Board_CheatMustache(Board* board, bool on) {
    PlayGroup(*board->app, kSoundMoustache);
    board->moustaches = on;
    board->app->moustaches = on;
    const bool shown = true;
    const int which = kMoustacheAchievement;
    Achievements_Unlock(&which, board->app, &shown);
    for (Zombie& z : Each<Zombie>(board)) Zombie_ShowMustache(&z, on);
}
REPLACE_VOID(0x41E6F0, 0, Board_CheatMustache, edi, ebx)

// The plain ones dance; their walk is chosen again.
void Board_CheatDance(Board* board, bool on) {
    PlayGroup(*board->app, kSoundDance);
    board->dance = on;
    board->app->dance = on;
    for (Zombie& z : Each<Zombie>(board)) {
        if (IsOnlyShown(z) || Zombie_SpeedNow(&z) || z.gone || IsDying(z)) continue;
        if (IsOneOf(z.type, ZombieKind::Ordinary, ZombieKind::Cone, ZombieKind::Bucket)) Zombie_ChooseWalkAnimation(&z, 0);
    }
}
REPLACE_VOID(0x41E890, 4, Board_CheatDance, s0, ebx)

// The mowers of the plain lawn look different; the word off again leaves those that stand there as they are.
void Board_CheatTrickedOut(Board* board, bool on) {
    PlayGroup(*board->app, kSoundTricked);
    board->trickedOut = on;
    board->app->trickedOut = on;
    for (Mower& m : Each<Mower>(board)) {
        if (m.kind != 0) continue;
        Animation& a = m.app->effects->animations->block[m.animation & 0xFFFF];
        a.at = a.rate >= 0 ? 0 : 0.9999999f;
        a.lastTime = -1;
        Reanim_SetTrackRange(&a, g_partMowerTricked, &a.firstFrame, &a.frameCount);
    }
}
REPLACE_VOID(0x41E990, 0, Board_CheatTrickedOut, edi, ebx)

// Everything leaves the board.
void Board_ClearObjects(Intro* intro) {
    Board* board = intro->board;
    for (int row = 0; row < 6; ++row) {
        board->iceTime[row] = 0;
        board->iceFrom[row] = 800;
    }
    ZombiePool_Clear(&board->zombies);
    PlantPool_Clear(&board->plants);
    CoinPool_Clear(&board->coins);
    ProjectilePool_Clear(&board->projectiles);
    Pool_422410(&board->gridItems);
    LawnMowerPool_Clear(&board->mowers);
    for (Particles* p = nullptr; Board_NextParticleSystem(board, &p);) ParticleSystem_End(p);
    for (Animation* a = nullptr; Board_NextTrailEffect420740(board, &a);) if (a->kind != kStaysForEver) Reanim_Free(a);
    board->poolSparkle = 0;
    if (intro->upsell) CallVirtual(intro->upsell, &DeletableTable::Delete, 1);
    intro->upsell = nullptr;
}
REPLACE_VOID(0x441FB0, 0, Board_ClearObjects, ebx)
}  // namespace pvzre
