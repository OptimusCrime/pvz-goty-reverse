#pragma once
// A session that is recorded, played back or played by a made-up player (docs/replaying.md), for pvzre.dll in the original game and for the program of its own alike.
// What is wanted stands in a file beside the program, one word a line:
//   trace   writes checksums of every update to pvzre.trace (trace.h)
//   play    plays a recording back, with pictures, sounds, progress and time of day as noted beside it; the game needs its own words -play and -demofile= as well
//   again   with `play`: this computer's own drawing, sounds and clock instead, noted as while recording
//   made    lets a made-up player play while the game records itself (made_player.h)
//   fast    hurries the last two
//   aside   an ordinary game whose saves and settings are none of the player's own: files in the folder, the rest in memory only (tools/show_game.py)
//   look    writes the plain bytes of the level now and then to pvzre.look, and for the updates named in pvzre.range to pvzre.board
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>

namespace pvzre {
using Words = std::set<std::string>;
Words Session_ReadWords(const std::filesystem::path& file);

// Where its files lie, and who writes its messages down.
struct SessionPlace {
    std::filesystem::path folder;
    void (*log)(const char* format, ...);
};
// Hooks itself in (hook.h), before the game's start. False if the player's own saves could not be kept out: then the game must not run.
bool Session_Begin(const SessionPlace& place, const Words& words);
bool Session_NeedsStart();                            // is there something to do at the game's start (seams.h: g_atStart)?
void Session_AtStart(std::uint32_t mainThread, bool inTime);  // loads the recording there
inline void (*g_everyFewUpdates)() = nullptr;         // called now and then while a trace is written
}  // namespace pvzre
