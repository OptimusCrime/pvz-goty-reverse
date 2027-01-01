#pragma once
// The player's own PlantsVsZombies.exe, read as data only: texts, tables, beginnings of variables and the pointer pictures. None of its code is taken.
//
// With PVZRE_OWN_PLACES (always in 64 bits) the data lies in ordinary memory, wherever Windows gives it, and nothing of the original's addresses is left (game_text.h, game_data.h).
// Without it the data lies at the original's addresses. The place of the code is filled so that whoever goes there stops, except where a function of ours begins: there stands a jump to it.
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>

namespace own_program {
struct NoCopy : std::runtime_error { using runtime_error::runtime_error; };  // why the file can not be used, in words for the player

struct Room { std::uint32_t from, to; };
inline constexpr Room kCode{0x401000, 0x6D5000}, kWhole{0x400000, 0x81E000};

// Throws NoCopy.
void PlaceData(const std::filesystem::path& program);
// The functions of Windows and Steam that the game calls through its table. Ours take the place of some of them.
void ConnectImports(const std::filesystem::path& gameFolder);
void PlaceOurFunctions();
// Does Windows find the game's icon and pointer in the copied data, although it has not loaded that program itself?
bool WindowsFindsPictures();
// Nothing else may be written there any more. From now on somebody who runs into a place without a function of ours is told which.
void CloseCode();
}  // namespace own_program
