#pragma once
// What pvz_game.dll offers to pvz.exe. Outside of Windows both are one program (main_portable.cpp).
#include <filesystem>

#ifdef _WIN32
#define PVZRE_OFFERED __declspec(dllexport)
#else
#define PVZRE_OFFERED
#endif

extern "C" {
PVZRE_OFFERED int pvz_play();                                                          // asks Steam, then plays; the program's answer to the system
PVZRE_OFFERED int pvz_prepare(const std::filesystem::path::value_type* folder);  // reads the player's copy in `folder` and stops there; 0 if it went well
}
