#pragma once
// What pvz_game.dll offers to pvz.exe.
extern "C" {
__declspec(dllexport) int pvz_play();                            // asks Steam, then plays; the program's answer to Windows
__declspec(dllexport) int pvz_prepare(const wchar_t* folder);  // reads the player's copy in `folder` and stops there; 0 if it went well
}
