// Which sounds had ended (docs/replaying.md). The game takes a random number for a sound only when one of its eight places for that sound is free (Sound_Play, 0x5237c0),
// and a place is free when the sound card has played the last one to its end: real time that a recording does not hold. So recording notes the answers and playing back gives the same.
#pragma once
#include <filesystem>

namespace pvzre {
inline constexpr unsigned kSoundPlaysAt = 0x62B970, kGetChannelAt = 0x62ACE0, kSoundReleasedAt = 0x62B9D0;             // is it still playing; a channel of the sound card for a sound, or null
inline constexpr unsigned kAskedForEnd = 0x523745, kAskedForChannel = 0x52394A;            // where the game's own sound list goes on after asking; others that ask get the plain answer
bool Sounds_Note(const std::filesystem::path& file);     // recording: every sound that ended and every channel refused
int Sounds_Follow(const std::filesystem::path& file);    // playing back; gives how many there are. Without the file, -1: a sound then ends after a fixed time, so that two runs are at least alike
void Sounds_Attach();                           // before the game's start
}  // namespace pvzre
