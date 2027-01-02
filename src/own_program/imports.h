#pragma once
// What the game gets when it asks for a function of Windows or of Steam: in 32 bits Windows' and Steam's own, in 64 bits Windows' own (imports_windows.cpp);
// in the portable program those of src/portable/ (imports_portable.cpp).
#include <filesystem>

namespace own_program {
struct Import { int number; const char* name; };  // the number only if there is no name

// Null if there is none. Throws NoCopy if the whole library is missing.
void* FindImport(const std::filesystem::path& gameFolder, const char* library, const Import& wanted);

// The game asks for the file it was started from; the player's copy is meant.
void KeepProgramPath(const std::filesystem::path& program);

// Are the game's icon and pointer found in the copied data, although Windows has not loaded that program itself?
bool FindsPictures();

// Steam's functions where there is no steam_api.dll for the game (64 bits). Whether the game is owned the running Steam has said before (steam.cpp); its cloud and its achievements are not connected yet.
void* SteamFunctionWithoutAnswers(const char* name);
}  // namespace own_program
