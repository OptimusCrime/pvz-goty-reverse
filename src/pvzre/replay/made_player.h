// A made-up player for recordings that nobody has to play (docs/replaying.md): sends the game's window mouse messages, as Windows would, while the original records itself.
// It looks at the running level and presses on, chooses plants, plants, picks up what falls, digs, answers dialogs. Its own random numbers, never the game's.
#pragma once
#include <filesystem>
#include "game/records.h"

namespace pvzre {
// "<level|mode|menu> <number> <updates> <seed>"; false if it says anything else
bool MadePlayer_Read(const std::filesystem::path& file);
// Before the start: the game finds its own small registry (window, quiet, the player "Made") and nothing it writes there is kept. The real one is not touched.
bool MadePlayer_Registry();
void MadePlayer_Update(App* app);  // before every update
}  // namespace pvzre
