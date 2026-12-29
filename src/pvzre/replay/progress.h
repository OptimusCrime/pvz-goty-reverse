// How far loading is (docs/replaying.md): the title screen lets its bar and its small animations go by it, and it depends on the speed of the computer. The number of animations
// begun before the level is part of every later animation's id. So recording notes every answer and playing back gives the same.
#pragma once
#include <string>

namespace pvzre {
inline constexpr unsigned kProgressAt = 0x5D1EA0;  // answers 0 to 1
bool Progress_Note(const std::wstring& file);     // recording
int Progress_Follow(const std::wstring& file);    // playing back; number of answers. Without the file, -1: full after 200 updates
void Progress_Attach();                           // within a Detours transaction
}  // namespace pvzre
