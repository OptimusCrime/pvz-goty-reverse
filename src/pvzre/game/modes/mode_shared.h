#pragma once
// What the functions of the special modes and of the garden share.
#include "game/board/board_walk.h"
#include "game/modes/mode_originals.h"
#include "game/originals.h"

namespace pvzre {
Animation* Reanim_AddToPool(Pool<Animation>* pool, int kind, float x, float y, int drawOrder);
void Reanim_KeepUntilGone(Animation* animation, const char* maybe);
void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group);
void Reanim_SetPart(Animation* animation, const char* track);
int Board_PixelToColumn(Board* board, int x, int y);
int Board_PixelToRow(Board* board, int x, int y);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
int Board_CountCoins(Board* board, CoinKind type);
GridItem* Board_GridItemAt(Board* board, ItemKind type, int column, int row);
int Plant_DrawOrder(Plant* plant);

// The record an id stands for where the original does not ask whether it is still there.
template <class T> T& RecordOf(Pool<T>& pool, std::uint32_t id) { return pool.block[id & 0xFFFF]; }
inline Animation& AnimationOf(App* app, std::uint32_t id) { return RecordOf(*app->effects->animations, id); }

// The message on the screen goes: a plain one at once, one with flying letters after they have flown out.
inline void EndMessage(Board* board) {
    Message& m = *board->message;
    if (m.flyingLetters == -1) m.timeLeft = 0;
    else if (m.timeLeft >= m.letterTime + 101) m.timeLeft = m.letterTime + 101;
    board->advice = -1;
}
inline void EndAdvice(Board* board, int advice) { if (board->advice == advice) EndMessage(board); }

// The characters of a string of the original's: short ones inside it, longer ones elsewhere.
inline const char* CharactersOf(const Text& text) { return text.capacity < 16 ? text.inside : *reinterpret_cast<const char* const*>(text.inside); }

// A string of the original's with the name of a text, freed at the end.
class NamedText {
public:
    explicit NamedText(const char* name) { String_FromC(&text_, name); }
    ~NamedText() { String_Free(&text_); }
    NamedText(const NamedText&) = delete;
    Text* operator&() { return &text_; }
private:
    Text text_;
};
constexpr int kAdviceStyle = 7, kLastingAdviceStyle = 8;
// A piece of advice, each number once a board.
inline void ShowAdviceOnce(Board* board, int advice, Text* text, int style = kAdviceStyle) {
    if (board->adviceShown[advice]) return;
    board->adviceShown[advice] = true;
    Message_Show(board->message, text, style);
    board->advice = advice;
}
inline void ShowAdviceOnce(Board* board, int advice, const char* name, int style = kAdviceStyle) { NamedText text(name); ShowAdviceOnce(board, advice, &text, style); }

// Order of drawing: later rows over earlier ones.
inline int OrderInRow(int row, int layer) { return 10000 * row + layer; }
inline bool HasRoom(const Pool<Zombie>& zombies) { return zombies.live < zombies.capacity - 1; }
// A new zombie of this kind; one in five has the other face. Null when the pool is full.
inline Zombie* NewZombie(Board* board, int row, ZombieKind type) {
    if (!HasRoom(board->zombies)) return nullptr;
    const bool otherFace = RandomBelow(5) == 0;
    Zombie* zombie = ZombiePool_Allocate(&board->zombies);
    Zombie_Initialise(zombie, row, type, otherFace, nullptr, 0);
    return zombie;
}
inline void AddParticles(App* app, float x, float y, int drawOrder, int kind) { Effects_AddParticles(app->effects->particles, x, y, drawOrder, kind); }

inline bool IsPlaying(const Board& board) { return !board.won && board.nextRoundIn <= 0 && board.fadeOut < 0; }

// The plant on a square that a click would meet first; null if there is none.
inline Plant* TopPlant(Board* board, int column, int row) {
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    return on.over ? on.over : on.plant ? on.plant : on.around ? on.around : on.under;
}

// The same where the square may lie outside, or where the lesson with the shovel lets nobody stand.
inline Plant* TopPlantOrNone(Board* board, int column, int row) {
    if (static_cast<unsigned>(column) > 8 || static_cast<unsigned>(row) > 5) return nullptr;
    if (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro)) return nullptr;
    return TopPlant(board, column, row);
}

// One of the sounds with several samples, at a pitch drawn from its range (re/music.md).
inline void PlaySound(App* app, int kind) {
    if (app->mute) return;
    float pitch = 0;
    if (const float range = g_soundKinds[kind].pitchRange; range != 0) pitch = RandomFloatBelow(range);
    Sound_Play(app->sounds, kind, pitch);
}
}  // namespace pvzre
