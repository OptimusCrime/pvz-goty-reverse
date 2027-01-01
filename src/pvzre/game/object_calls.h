#pragma once
// Places in the tables of Steam's objects, in bytes, for CallForeign.

namespace pvzre {
enum StorageCall : int { kStorageFiles = 0x10 };    // how many files the cloud holds
enum UserCall : int { kUserIsLoggedOn = 4 };
enum StatisticsCall : int { kStatisticsAskFor = 0, kStatisticsIsReached = 0x18, kStatisticsReach = 0x1C, kStatisticsKeep = 0x28 };  // Steam's achievements
}  // namespace pvzre
