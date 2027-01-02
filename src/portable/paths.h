#pragma once
// Places on the disk. The game writes them as Windows does, with backslashes and without minding capital letters.
#include <filesystem>
#include <string>

namespace portable {
// Where the system has it: what is there is found whatever its capitals.
std::filesystem::path SystemPath(std::string_view gamePath);
std::string GamePath(const std::filesystem::path& path);

// Below it the game keeps its players, as "PopCap Games\PlantsVsZombies".
std::filesystem::path DataFolder();
std::filesystem::path DesktopFolder();
}  // namespace portable
