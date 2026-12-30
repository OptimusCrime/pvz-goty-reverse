#pragma once
// Ways the coins move, by the original's own numbers (re/pickups.md, re/objects_life.md).
namespace pvzre {
enum CoinWay : int { kFalls = 0, kFallsSlowly = 1, kFromPlant = 2, kJumpsOut = 3, kTakenAtOnce = 4, kFansOut = 5, kFromTheRight = 6, kStays = 7 };
}  // namespace pvzre
