#pragma once
// Where the program lies, what it writes down and what it tells the player.
#include <filesystem>
#include <string>

namespace own_program {
std::filesystem::path OwnFolder();
void Log(const char* format, ...);      // a line in pvz.log beside the program
void Tell(const std::string& words);  // a window with an error
}  // namespace own_program
