// While a recording is played back, two threads read from it: the main thread the player's input, the loading thread its files and
// settings. The original lets each take what comes next, whenever it asks. If loading is quicker or slower than when it was
// recorded, both read the wrong bits (docs/replaying.md). Here they take turns: the loading thread waits until the main
// thread has come to its entry, and the main thread waits until it is read.
#pragma once
#include <cstdint>

namespace pvzre {
struct Player;  // the application, as far as playing back goes
using PrepareCommand = bool(__thiscall*)(Player*, bool);
using OrdinaryPriority = void(__cdecl*)();  // for the main thread, as the original does it after loading
using Wait = bool(__cdecl*)();  // a moment; false: do not wait any longer

// May the loading thread take its entry now? If so it is given out to it.
bool Turns_LoadingMayTake(Player* app);
// For the main thread's player: reads the head of the next entry. One of the loading thread is offered to it, and the player waits here
// until it is read: once the player has returned with an entry still due, the game's loop never calls it again (0x5dca10).
// Entries before the mark "loaded" that the loading thread did not take although it has ended belong to the last step of loading, which the
// main thread does itself (0x5d47e0). The original notes them before the mark, but playing back does that step only after it: so it is done here.
bool Turns_NextForPlayer(Player* app, PrepareCommand prepare, Wait wait, OrdinaryPriority ordinaryPriority);
}  // namespace pvzre
