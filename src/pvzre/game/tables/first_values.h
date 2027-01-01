#pragma once
namespace pvzre {
namespace definitions { void ReadLayouts(); }  // definition_layouts.cpp
// For the program of its own with variables in their own room (PVZRE_OWN_PLACES, game_data.h): reads from the player's copy what the original's variables and tables hold before anything runs.
void ReadFirstValues();
}  // namespace pvzre
