// After which updates a picture was drawn (docs/replaying.md). Drawing takes no random numbers, but it leaves marks: the clock of a level's intro starts with the
// first picture of the board (0x5588). How often is drawn depends on the speed of the computer, so a recording needs a list of it, and playing back keeps to that.
#pragma once
#include <filesystem>

namespace pvzre {
struct Program;
inline constexpr unsigned kDrawAt = 0x5D5660;  // draws what is marked; the main loop calls it when an update is done
// Recording: every picture goes to this file, the number of the update in four bytes.
bool Draws_Note(const std::filesystem::path& file);
// Playing back: pictures after exactly the updates in this file; without it one after every update. Gives how many there are, or -1 without a file.
int Draws_Follow(const std::filesystem::path& file);
void Draws_Attach();                   // before the game's start
void Draws_BeforeUpdate(Program* program);    // makes up for pictures of the last update that the main loop left out
}  // namespace pvzre
