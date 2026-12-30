#pragma once
// Small helpers for the plants and shots.
#include "game/plants/plant_originals.h"

namespace pvzre {
bool Board_NextZombie(Board* board, Zombie** at);
bool Board_NextPlant(Board* board, Plant** at);
bool Board_NextProjectile(Board* board, Projectile** at);
bool Board_NextCoin(Board* board, Coin** at);
bool Board_NextGridItem(Board* board, GridItem** at);

// for (Zombie& z : Zombies{board}): everything still there, in the order of the pool; records may go or come meanwhile.
template <class T, bool (*Next)(Board*, T**)> struct Walk {
    Board* board;
    struct Iterator {
        Board* board; T* at;
        T& operator*() const { return *at; }
        Iterator& operator++() { if (!Next(board, &at)) at = nullptr; return *this; }
        bool operator!=(const Iterator& other) const { return at != other.at; }
    };
    Iterator begin() const { Iterator first{board, nullptr}; ++first; return first; }
    Iterator end() const { return {board, nullptr}; }
};
using Zombies = Walk<Zombie, Board_NextZombie>;
using Plants = Walk<Plant, Board_NextPlant>;
using Projectiles = Walk<Projectile, Board_NextProjectile>;
using Coins = Walk<Coin, Board_NextCoin>;
using GridItems = Walk<GridItem, Board_NextGridItem>;

// The animation with this id, if it is still there.
inline Animation* FindAnimation(const App* app, std::uint32_t id) { return app->effects ? app->effects->animations->Find(id) : nullptr; }
// One of a plant's own animations, without asking whether it is still there.
inline Animation& HeadOf(const Plant* plant, int number) { return plant->app->effects->animations->block[plant->animations[number] & 0xFFFF]; }
inline Animation& BodyOf(const Plant* plant) { return HeadOf(plant, 0); }
inline AnimationTrack& TrackOf(Animation& animation, const char* track) { return animation.tracks[Reanim_TrackNumber(&animation, track)]; }

// A speed for an animation, a little different each time.
inline float RandomRate(float spread, double least) { return static_cast<float>(RandomFloatBelow(spread) + least); }
inline float Whole(int number) { return static_cast<float>(number); }

// By how much two boxes overlap across; negative: the gap between them.
inline int OverlapAcross(const Rect& a, const Rect& b) {
    const Rect &left = a.x < b.x ? a : b, &right = a.x < b.x ? b : a;
    const int leftEnd = left.x + left.width, rightEnd = right.x + right.width;
    return (leftEnd <= right.x || leftEnd <= rightEnd ? leftEnd : rightEnd) - right.x;
}
inline bool IsBossOrInRow(const Zombie& zombie, int row) { return zombie.type == ZombieKind::Boss || zombie.row == row; }

constexpr int kLoop = 0, kHold = 3;       // what an animation does at its end
constexpr int kStraight = 1, kSoft = 4;   // shapes of a curve between two values
}  // namespace pvzre
