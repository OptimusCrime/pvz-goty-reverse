// While a recording is played back, two threads read from it: the main thread the player's input, the loading thread its files and
// settings. The original lets each take what comes next, whenever it asks. If loading is quicker or slower than when it was
// recorded, both read the wrong bits (docs/replaying.md). Here they take turns: the loading thread waits until the main
// thread has come to its entry, and the main thread waits until it is read.
#pragma once
#include <cstdint>

namespace pvzre {
struct Player;  // the application, as far as playing back goes
using PrepareCommand = bool(__thiscall*)(Player*, bool);
using PlayCommands = void(__thiscall*)(Player*);

// May the loading thread take its entry now? If so it is given out to it.
bool Turns_LoadingMayTake(Player* app);
// For the main thread's player: reads the head of the next entry, but leaves those of the loading thread alone.
bool Turns_NextForPlayer(Player* app, PrepareCommand prepare);
// One round of the player.
void Turns_Play(Player* app, PlayCommands play);
// Entries of the loading thread that were met after loading; there should be none.
int Turns_Strays();
}  // namespace pvzre
