// The world a recording is played back in (docs/replaying.md). The recording holds what the game read, but two things pass it by:
// Steam's cloud, and the look at the disk after saving. Both have changed since it was recorded, and playing back must never change the player's own saves.
// So the game gets a cloud in memory, filled with what was there when the recording began, a data folder of its own, and no achievements.
// A third thing: whether its window is active the game asks Windows when it makes the window (0x5dbbf0), and playing back it never hears of a change.
// (Web pages that the game wants to open are not opened.)
// If another window was in front just then no button would take a click to the end. So its own window always counts as active.
#pragma once
#include <filesystem>
#include <string>
#include "system_call.h"

namespace pvzre {
inline constexpr unsigned kStorageSlot = 0x6D548C, kStatsSlot = 0x6D5484, kActiveWindowSlot = 0x6D53DC, kOpenSlot = 0x6D5298;  // where the game keeps the addresses of Steam's two services
inline constexpr unsigned kSetFolderAt = 0x6054C0, kWriteFileAt = 0x5D3390, kEraseFileAt = 0x5D3FC0;

// Before the game starts. cloud: folder with the files of that time (none: empty); data: folder that the game takes for its own. Gives the number of cloud files, or -1.
int World_Enter(const std::filesystem::path& cloud, const std::string& data);
inline constexpr unsigned kWindowOwnerAt = 0x731CDC, kWindowOf = 0x374;  // the app, and its window in there
bool World_Lead(unsigned slot, void* to);  // another function in a place of the program's table of imports
// Leads the three functions above to ours, before the game's start.
void World_Attach();
}  // namespace pvzre
