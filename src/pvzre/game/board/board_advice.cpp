// Messages, the arrow of the lessons, pausing and what is in the hand (re/text.md, re/playing.md, re/board_life.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
Rect* Plant_HitBox(Rect* box, Plant* plant);
bool Board_ToolUnlocked(Board* board, int tool);
bool App_AdventureDone(App* app);
bool Board_NextParticleSystem(Board* board, Particles** at);
bool Board_NextTrailEffect420740(Board* board, Animation** at);

namespace {
constexpr int kFirstTool = 6, kLastTool = 15, kTreeFood = 14;

// The next record that is in use and has not ended; -1 behind the last one, as the original leaves it.
template <class T> bool NextInPool(Pool<T>& pool, T** at) {
    T* const end = pool.block + pool.used;
    for (T* next = *at ? *at + 1 : pool.block; next < end; ++next) {
        if ((next->id & 0xFFFF0000) == 0 || next->gone) continue;
        *at = next;
        return true;
    }
    *at = reinterpret_cast<T*>(~std::uintptr_t{0});
    return false;
}
}  // namespace

bool Board_NextParticleSystem(Board* board, Particles** at) { return NextInPool(board->app->effects->particles->systems, at); }
REPLACE(0x4206E0, 0, Board_NextParticleSystem, eax, esi)
// Walks the animations, against its name.
bool Board_NextTrailEffect420740(Board* board, Animation** at) { return NextInPool(*board->app->effects->animations, at); }
REPLACE(0x420740, 0, Board_NextTrailEffect420740, eax, esi)

// Shows a message and notes that it was shown. The name promises more: one shown before is simply shown again.
void Board_ShowAdviceOnce(int which, Board* board, int style, Text* text) {
    board->adviceShown[which] = true;
    Message_Show(board->message, text, style);
    board->advice = which;
}
REPLACE_VOID(0x40FE90, 0, Board_ShowAdviceOnce, ebx, edi, ecx, edx)

void Board_EndAdvice(Board* board) {
    board->advice = -1;
    board->message->timeLeft = 0;
}
REPLACE_VOID(0x40FED0, 0, Board_EndAdvice, esi)

// Ends one message, or with -1 any. One of flying letters may still fly out.
void Board_ClearAdvice(int which, Board* board) {
    if (which != -1 && which != board->advice) return;
    Message& m = *board->message;
    const int out = m.letterTime + 101;
    m.timeLeft = m.flyingLetters == -1 ? 0 : m.timeLeft < out ? m.timeLeft : out;
    board->advice = -1;
}
REPLACE_VOID(0x40FF30, 0, Board_ClearAdvice, eax, esi)

void Board_StopTutorialArrow(Board* board) {
    if (Particles* arrow = board->app->effects->particles->systems.Find(board->lessonArrow)) ParticleSystem_End(arrow);
    board->lessonArrow = 0;
}
REPLACE_VOID(0x414530, 0, Board_StopTutorialArrow, esi)

void Board_StopEffects(Board* board, int kind) {
    for (Particles* p = nullptr; Board_NextParticleSystem(board, &p);) if (p->kind == kind) ParticleSystem_End(p);
}
REPLACE_VOID(0x421640, 0, Board_StopEffects, ebx, edi)

// Hides or shows what belongs to the water of the pool, whose animation then stands still.
void Board_ClearWaveList(Board* board, bool hide) {
    for (Particles* p = nullptr; Board_NextParticleSystem(board, &p);) {
        if (p->kind == 24 || (p->kind == 34 && board->poolFrozen == 0)) p->hidden = hide;
    }
    for (Animation* a = nullptr; Board_NextTrailEffect420740(board, &a);) {
        if (a->kind == 68) a->rate = hide ? 0.0f : static_cast<float>(RandomFloatBelow(2.0f) + 6.0);
    }
}
REPLACE_VOID(0x40E110, 0, Board_ClearWaveList, edi, ebx)

void Board_LeaveCleanUp(Board* board) {
    App* app = board->app;
    if (app->mode == Mode::Garden) ZenGarden_LeaveGarden(app->garden);
    if (app->mode == Mode::Tree) TreeOfWisdom_TakeFood(board->challenge);
    Sound_Release(app->sounds, 49);
    app->garden->board = nullptr;
    CrazyDave_Free(app);
    Effects_FreeAll(app->effects);
}
REPLACE_VOID(0x40BED0, 0, Board_LeaveCleanUp, esi)

// What an enemy with a frozen face, a falling giant ball or the like crushes around itself.
void Board_KillPlantsInRadius(Board* board, int x, int y) {
    for (Plant& p : Each<Plant>(board)) {
        Rect box;
        Plant_HitBox(&box, &p);
        if (!Rect_NearCircle(&box, x, y, 90)) continue;
        ++board->plantsCrushed;
        Plant_Remove(&p);
    }
}
REPLACE_VOID(0x4207A0, 4, Board_KillPlantsInRadius, edi, s0, ebx)

void Board_CheatGlasses(Board* board, bool on) {
    PlaySample(board->app, g_soundBoing);
    board->sunglasses = on;
    board->app->sunglasses = on;
    for (Zombie& z : Each<Zombie>(board)) Zombie_ShowGlasses(&z, on);
}
REPLACE_VOID(0x41E7C0, 0, Board_CheatGlasses, edi, ebx)
void Board_CheatSweets(Board* board, bool on) {
    PlayGroup(*board->app, 65);
    board->sweets = on;
    board->app->sweets = on;
}
REPLACE_VOID(0x41E820, 0, Board_CheatSweets, esi, ebx)

bool Board_ToolUnlocked(Board* board, int tool) {
    const App& app = *board->app;
    if (app.mode == Mode::Tree) return IsOneOf(tool, kTreeFood, kLastTool);
    if (app.mode != Mode::Garden) return false;
    if (tool == 12) return App_AdventureDone(board->app);  // selling; asked without a look at the player
    const int* bought = app.player->bought;
    switch (tool) {
    case 6: return true;                 // the can
    case 7: return bought[wares::kFertilizer] > 0;
    case 8: return bought[wares::kBugSpray] > 0;
    case 9: return bought[wares::kPhonograph] > 0;
    case 10: return bought[wares::kChocolate] > 0;
    case 11: return bought[wares::kGlove] > 0;
    case 13: return bought[wares::kWheelbarrow] > 0;
    case 15: return bought[wares::kMushroomGarden] != 0 || bought[wares::kAquarium] != 0 || bought[wares::kTree] != 0;  // another garden to go to
    default: return false;
    }
}
REPLACE(0x421730, 0, Board_ToolUnlocked, eax, ecx)

// Where a tool of the garden lies; those not bought leave no gap.
Rect* Board_FirstTool(Rect* place, Board* board, int tool) {
    if (board->app->mode == Mode::Tree) {
        if (tool == kTreeFood) place->x = 30;
        return place;
    }
    bool all = true;
    for (int i = kFirstTool; i <= kLastTool; ++i) if (i != kTreeFood && !Board_ToolUnlocked(board, i)) all = false;
    place->x = all ? 0 : 30;
    for (int i = kFirstTool; i < tool; ++i) if (Board_ToolUnlocked(board, i)) place->x += 70;
    return place;
}
REPLACE(0x40E360, 8, Board_FirstTool, edi, s0, s1)

// Puts back what is in the hand. A packet of the lawn lies there again, the first time for longer.
void Board_DropPacketBack(Board* board) {
    const Hand& hand = *board->hand;
    if (hand.holds == Holds::LyingPacket) {
        Coin& coin = board->coins.block[hand.coin & 0xFFFF];
        coin.collected = false;
        if (coin.timesDropped == 0 && coin.lying > 1200) coin.lying = 1200;
        ++coin.timesDropped;
    } else if (hand.holds == Holds::Packet) board->bank->packets[hand.slot].ready = true;
    Board_ClearPointer(board);
}
REPLACE_VOID(0x410200, 0, Board_DropPacketBack, eax)

// The plant in the hand, or none.
PlantKind Board_PointerSeed(Board* board) {
    const Hand& hand = *board->hand;
    if (hand.holds == Holds::Wheelbarrow) {
        if (const PottedPlant* pot = ZenGarden_InWheelbarrow(board->app->garden)) return pot->type;
    }
    if (hand.holds < Holds::Packet || hand.holds > Holds::BarrowPlant) return PlantKind::None;
    return hand.type == PlantKind::Imitater ? hand.copied : hand.type;
}
REPLACE(0x410190, 0, Board_PointerSeed, eax)

// A loaded cannon is clicked: the pointer aims, for 30 updates without effect.
void Board_AimCannon(Plant* cannon, int x, int y) {
    if (cannon->state != PlantState::CannonReady) return;
    Board* board = cannon->board;
    Board_ClearPointer(board);
    Hand& hand = *board->hand;
    hand.type = PlantKind::None;
    hand.holds = Holds::CannonAim;
    hand.slot = -1;
    hand.coin = 0;
    hand.cannon = cannon->id;
    board->cannonAimTime = 30;
    board->cannonAimX = x;
    board->cannonAimY = y;
}
REPLACE_VOID(0x46C7E0, 8, Board_AimCannon, esi, s0, s1)

void Board_PauseSet(Board* board, bool paused) {
    if (board->paused == paused) return;
    App* app = board->app;
    board->paused = paused;
    if (paused) {
        if (app->player->money > 0) board->moneyShown = 1000;
        if (app->state == AppState::Intro) return;  // the plants are being chosen
        Sound_PauseAll(app->sounds, true);
        Music_Pause(app->music, true);
        return;
    }
    Sound_PauseAll(app->sounds, false);
    Music& music = *app->music;
    if (!music.paused) return;
    if (music.tune != -1) Music_Play(&music, music.tune, music.pausedAt, music.pausedAtDrums);
    music.paused = false;
}
REPLACE_VOID(0x415CE0, 0, Board_PauseSet, ecx, eax)
}  // namespace pvzre
