#pragma once
// Kinds of coins and ways they move, by the original's own numbers (re/pickups.md, re/objects_life.md).
namespace pvzre {
enum CoinKind : int {
    kSilver = 1, kGold = 2, kDiamond = 3, kSun = 4, kSmallSun = 5, kLargeSun = 6, kPrizePacket = 7, kPrizeTrophy = 8, kPrizeShovel = 9, kPrizeAlmanac = 10, kPrizeKeys = 11, kPrizeVase = 12,
    kPrizeCan = 13, kPrizeTaco = 14, kPrizeNote = 15, kLyingPacket = 16, kPresent = 17, kPrizeMoneyBag = 18, kPrizePresent = 19, kPrizeDiamond = 20, kPrizeSilverFlower = 21,
    kPrizeGoldFlower = 22, kChocolate = 23, kPrizeChocolate = 24, kMoreGames = 25, kMorePuzzles = 26, kMoreSurvival = 27
};
enum CoinWay : int { kFalls = 0, kFallsSlowly = 1, kFromPlant = 2, kJumpsOut = 3, kTakenAtOnce = 4, kFansOut = 5, kFromTheRight = 6, kStays = 7 };
}  // namespace pvzre
