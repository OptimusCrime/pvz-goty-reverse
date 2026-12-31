// An enemy reaches the house (re/level_end.md), and the words typed for fun (re/board_life.md).
#include <cstring>

#include "framework/library.h"
#include "game/board/board_advise.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
int Board_FlagsDone(Board* board);
void Board_ClearAdvice(int which, Board* board);
void Board_ReleaseZombies(Board* board);
void Board_ClearWaveList(Board* board, bool hide);
void Board_StopTutorialArrow(Board* board);
void Board_UpdatePointer(Board* board);
void Board_CheatMustache(Board* board, bool on);
void Board_CheatTrickedOut(Board* board, bool on);
void Board_CheatGlasses(Board* board, bool on);
void Board_CheatSweets(Board* board, bool on);
void Board_CheatDance(Board* board, bool on);

namespace {
constexpr int kLostDialog = 17, kDialogSlot = 0x12C, kDialogSize = 0x190, kLetters = 70;
constexpr int kStyleTyped = 13;
const char* Key(std::uint32_t address) { return reinterpret_cast<const char*>(address); }

// Only the one that got in is left near the house.
void RemoveOthersInHouse(Board* board, Zombie* winner) {
    for (Zombie& z : Each<Zombie>(board)) {
        if (&z == winner) continue;
        Rect box;
        Zombie_HitBox(&box, &z);
        if (box.x < -50 || z.state == ZombieState::RisesFromGrave || z.state == ZombieState::DancerRises) Zombie_Remove(&z);
        const bool giant = IsOneOf(z.type, ZombieKind::Giant, ZombieKind::RedEyedGiant);
        if (giant && (z.gone || (z.state >= ZombieState::Dying && z.state <= ZombieState::Mown)) && z.x < 140) Zombie_Remove(&z);
    }
}
void KeepRecord(Board* board) {
    const int mode = static_cast<int>(board->app->mode);
    if (mode < 1 || mode > 15) return;
    const int flags = Board_FlagsDone(board);
    int& best = board->app->player->best[mode];
    if (flags <= best) return;
    best = flags;
    if (board->app->player) Player_Save(board->app->player);
}
// What the window says; false: the enemy walks in first.
bool TextOfLoss(Board* board, Text* text) {
    const App& app = *board->app;
    Text pattern, amount, filled;
    text->size = 0;
    text->capacity = 15;  // empty, the letters inside
    text->inside[0] = 0;
    // The letters are copied, long ones into memory of their own.
    const auto take = [&] { String_AssignPart(text, &filled, 0, -1); String_Free(&filled); };
    if (app.mode == Mode::Aquarium) String_FromC(text, Key(0x6EC598));
    else if (app.mode == Mode::LastStand) {
        Text_FormatCount(&amount, Board_FlagsDone(board), Key(0x6EC5C8), Key(0x6EC5B8));
        String_FromC(&pattern, Key(0x6EC5DC));
        Text_ReplaceName(&filled, &pattern, Key(0x6EC5D4), &amount);
        take();
        String_Free(&pattern);
        String_Free(&amount);
    } else if (IsOneOf(app.mode, Mode::VaseLast, Mode::ZombiePuzzleLast)) {
        const int rounds = board->challenge->rounds;
        String_FromC(&pattern, Key(0x6EC5F8));
        Text_ReplaceNumber(&filled, &pattern, g_textNumberMark, rounds);
        take();
        String_Free(&pattern);
    } else if (IsZombiePuzzle(app)) String_FromC(text, Key(0x6EC618));
    else return false;
    return true;
}
void ShowLoss(Board* board, Text* text) {
    App* app = board->app;
    void* memory = Library_New(kDialogSize);
    void* dialog = memory ? GameOverDialog_Construct(memory, text, 1) : nullptr;
    CallVirtual<void>(app, kDialogSlot, kLostDialog, dialog);
    Music_Stop(board->app->music);
    Board_ReleaseZombies(board);
    PlaySample(board->app, g_soundLost);
    Reanim_EnsureLoaded(kLetters, 1);
    Animation* letters = App_AddReanim(board->app, -220, 0, 900000, kLetters);
    letters->loop = 3;
    std::memcpy(letters->tracks[Reanim_TrackNumber(letters, Key(0x6EC634))].colour, g_colourOfLost, sizeof g_colourOfLost);
    Reanim_SetPart(letters, Key(0x6EC640));
}

// A word that wants a higher tree: a hint while one plays, and the sound for no.
void RefuseWord(Board* board) {
    if (board->app->state == AppState::Playing) Say(board, kStyleTyped, 0x6ECC34);
    PlaySample(board->app, g_soundBuzzer);
}
}  // namespace

void Board_ZombieGotThrough(Board* board, Zombie* zombie) {
    if (board->app->state == AppState::Lost) return;
    Board_ClearAdvice(-1, board);
    if (board->nextRoundIn > 0) board->nextRoundIn = 0;
    board->app->levelEnded = 2;
    RemoveOthersInHouse(board, zombie);
    KeepRecord(board);
    Text text;
    if (TextOfLoss(board, &text)) {
        ShowLoss(board, &text);
        String_Free(&text);
        return;
    }
    board->app->state = AppState::Lost;
    Zombie_WalkIntoHouse(zombie);
    Board_ClearAdvice(-1, board);
    Intro_StartLosing(board->intro);
    Board_ClearWaveList(board, true);
    Board_StopTutorialArrow(board);
    Board_UpdatePointer(board);
}
REPLACE_VOID(0x4168F0, 8, Board_ZombieGotThrough, s0, s1)

// Each key goes to the words in turn until one is complete; typed again it is off again.
void Board_TypedCheat(Board* board, int key) {
    App* app = board->app;
    const auto typed = [&](int word) { return Input_TypedMatches(app->typedWords[word], static_cast<char>(key)); };
    if (typed(0)) PlayGroup(*app, 9);
    else if (typed(1) || typed(2)) Board_CheatMustache(board, !board->moustaches);
    else if (typed(3) || typed(4)) Board_CheatTrickedOut(board, !board->trickedOut);
    else if (typed(5)) Board_CheatGlasses(board, !board->sunglasses);
    else if (typed(6)) {
        if (App_Tree1000(app)) Board_CheatSweets(board, !board->sweets);
        else RefuseWord(board);
    } else if (typed(7)) {
        if (App_Tree500(app)) Board_CheatDance(board, !board->dance);
        else RefuseWord(board);
    } else if (typed(8)) {
        if (!App_Tree100(app)) return RefuseWord(board);
        const bool on = !board->flowers;
        PlaySample(app, g_soundSprout);
        board->flowers = on;
        board->app->flowers = on;
    } else if (typed(9)) {
        const bool on = !board->otherGroans;
        PlaySample(app, g_soundTypedGroans);
        board->otherGroans = on;
        board->app->otherGroans = on;
    }
}
REPLACE_VOID(0x41EA90, 0, Board_TypedCheat, edx, ecx)
}  // namespace pvzre
