// The time of day (docs/replaying.md): graves, the plants Dave chooses and the garden depend on it, and a recording does not hold it. From the first update on
// the game's clock therefore goes by updates, a hundred to the second, while recording and while playing back alike; the recording keeps where it began.
#pragma once
#include <filesystem>
#include "game/records.h"

namespace pvzre {
inline constexpr unsigned kTimeSlot = 0x6D51AC;      // GetSystemTimeAsFileTime, behind all of the library's time functions
inline constexpr unsigned kStartTimeOf = 0x990;      // place in the app: the time when the program started, seed of the graves
void Clock_Note(const std::filesystem::path& file);           // recording
bool Clock_Follow(const std::filesystem::path& file);         // playing back; without the file, false: some fixed time
void Clock_BeforeUpdate(App* app);                  // the first call starts it
}  // namespace pvzre
