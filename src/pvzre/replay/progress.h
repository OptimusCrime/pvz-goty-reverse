// How far loading is (docs/replaying.md): the title screen lets its bar and its small animations go by it, and it depends on the speed of the computer. The number of animations
// begun before the level is part of every later animation's id. So recording notes the answer of every update and playing back gives the same.
#pragma once
#include <filesystem>

namespace pvzre {
struct Program;
inline constexpr unsigned kProgressAt = 0x5D1EA0;  // answers 0 to 1
bool Progress_Note(const std::filesystem::path& file);     // recording
int Progress_Follow(const std::filesystem::path& file);    // playing back; number of answers. Without the file, -1: full after 200 updates
void Progress_Attach();                           // before the game's start
// The title also looks whether the loading thread has ended (app 0x56a), which can happen in the middle of an update. It gets a copy of its own, in our memory,
// that changes only between updates: while recording as soon as the thread has ended, playing back at the same update.
inline constexpr unsigned kTitleLooksAt = 0x49D0C1;
void Progress_BeforeUpdate(Program* program);
}  // namespace pvzre
