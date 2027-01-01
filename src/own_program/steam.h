#pragma once
// The program of its own plays only if Steam is running and says that the game is owned (decided by the user, 2027-01-01).
// Steam is asked through Valve's own steam_api.dll that lies with the player's copy of the game.
#include <filesystem>
#include <string>

namespace own_program {
enum class Ownership { Owned, NoSteam, NotOwned };
Ownership AskSteam(const std::filesystem::path& gameFolder);

// Where Steam has installed the game; empty if nowhere.
std::filesystem::path FindInstalledGame();
}  // namespace own_program
