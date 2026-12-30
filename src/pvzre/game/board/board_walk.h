#pragma once
// Walking through the board's records, and questions about single records that several files of the board ask.
#include "game/tables.h"

namespace pvzre {
bool Board_NextZombie(Board* board, Zombie** at);
bool Board_NextPlant(Board* board, Plant** at);
bool Board_NextProjectile(Board* board, Projectile** at);
bool Board_NextCoin(Board* board, Coin** at);
bool Board_NextLawnMower(Board* board, Mower** at);
bool Board_NextGridItem(Board* board, GridItem** at);
inline bool NextRecord(Board* board, Zombie** at) { return Board_NextZombie(board, at); }
inline bool NextRecord(Board* board, Plant** at) { return Board_NextPlant(board, at); }
inline bool NextRecord(Board* board, Projectile** at) { return Board_NextProjectile(board, at); }
inline bool NextRecord(Board* board, Coin** at) { return Board_NextCoin(board, at); }
inline bool NextRecord(Board* board, Mower** at) { return Board_NextLawnMower(board, at); }
inline bool NextRecord(Board* board, GridItem** at) { return Board_NextGridItem(board, at); }

// for (Zombie& z : Each<Zombie>(board)): every record that has not left; those made on the way are met as well.
template <class T> struct Each {
    Board* board;
    explicit Each(Board* b) : board(b) {}
    struct Iterator {
        Board* board; T* at;
        T& operator*() const { return *at; }
        Iterator& operator++() { if (!NextRecord(board, &at)) at = nullptr; return *this; }
        bool operator!=(const Iterator& other) const { return at != other.at; }
    };
    Iterator begin() { Iterator first{board, nullptr}; ++first; return first; }
    Iterator end() { return {board, nullptr}; }
};

// To a whole number as the original does it on every processor of today: cut off; what does not fit (or is no number) becomes the lowest number.
inline int Whole(double value) { return value > -2147483649.0 && value < 2147483648.0 ? static_cast<int>(value) : -2147483647 - 1; }

// How far two stretches lie over each other; negative is the gap between them.
inline int Overlap(int a, int aEnd, int b, int bEnd) {
    const int start = a < b ? b : a, firstEnd = a < b ? aEnd : bEnd, lastEnd = a < b ? bEnd : aEnd;
    return firstEnd <= start || firstEnd <= lastEnd ? firstEnd - start : lastEnd - start;
}

inline bool IsDying(const Zombie& z) { return z.state >= ZombieState::Dying && z.state <= ZombieState::Mown; }
inline bool IsOnlyShown(const Zombie& z) { return z.wave == -2 || z.wave == -3; }
inline bool IsMode(Mode mode, Mode first, Mode last) { return mode >= first && mode <= last; }
inline bool IsSurvival(Mode mode) { return IsMode(mode, Mode::SurvivalFirst, Mode::SurvivalLast); }
inline bool IsEndlessSurvival(Mode mode) { return IsMode(mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast); }
// The adventure played for the first time (or by nobody yet).
inline bool IsFirstAdventure(const App& app) { return app.mode == Mode::Adventure && (!app.player || app.player->finished <= 0); }
// The rules of a level of the adventure or of the mode that is like it, while there is a board.
inline bool IsLevelOrMode(const App& app, int level, Mode mode) { return app.board && (app.mode == mode || (app.mode == Mode::Adventure && app.player->level == level)); }
inline bool IsNutLevel(const App& app) { return IsLevelOrMode(app, 5, Mode::NutBowling) || IsLevelOrMode(app, 5, Mode::NutBowling2); }
inline bool IsHammerLevel(const App& app) { return IsLevelOrMode(app, 15, Mode::Hammer); }
inline bool IsSmallZombieLevel(const App& app) { return IsLevelOrMode(app, 25, Mode::SmallZombies); }
inline bool IsStormLevel(const App& app) { return IsLevelOrMode(app, 40, Mode::NoFog); }
inline bool IsBungeeLevel(const App& app) { return IsLevelOrMode(app, 45, Mode::Bungees); }
inline bool IsBossLevel(const App& app) { return IsLevelOrMode(app, 50, Mode::Boss); }
inline bool IsZombiePuzzle(const App& app) { return app.board && IsMode(app.mode, Mode::ZombiePuzzleFirst, Mode::ZombiePuzzleLast); }
inline bool IsVaseLevel(const App& app) { return IsMode(app.mode, Mode::VaseFirst, Mode::VaseLast) || (app.mode == Mode::Adventure && app.player->level == 35); }
inline bool IsMatchThree(Mode mode) { return mode == Mode::Beghouled || mode == Mode::BeghouledTwist; }
// Levels that end by something else than their last wave.
inline bool WavesGoOn(const App& app) {
    if (IsMatchThree(app.mode) || app.mode == Mode::Advert || app.mode == Mode::Credits) return true;
    return app.board && (IsOneOf(app.mode, Mode::Picture, Mode::Picture2, Mode::Picture3, Mode::SlotMachine) || IsBossLevel(app));
}
// Flat, carried off, removed, or a squash in the air.
inline bool IsAbsent(const Plant& p) { return (p.type == PlantKind::Squash && p.state >= PlantState::SquashFalls && p.state <= PlantState::SquashLies) || p.flat || p.carried == 2 || p.gone; }
inline bool IsUpgrade(PlantKind type) { return type >= PlantKind::GatlingPea && type <= PlantKind::CobCannon; }
inline Animation* FindAnimation(const App& app, std::uint32_t id) { return app.effects ? app.effects->animations->Find(id) : nullptr; }
}  // namespace pvzre
