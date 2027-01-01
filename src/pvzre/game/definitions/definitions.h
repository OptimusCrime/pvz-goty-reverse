#pragma once
// What the rest of the game asks of its packed definitions (animations, particles, trails). Written in this folder, in a namespace of its own.
namespace pvzre {
namespace definitions {
void Reanim_PrepareTable();
void Reanim_EnsureLoaded(int kind, bool ahead);  // ahead: before it is needed, and only while the program has time for it
void Particle_LoadAll();
void Particle_FreeAllDefinitions();
void Trail_LoadAll();
void Trail_FreeAll();
}  // namespace definitions

using definitions::Reanim_PrepareTable, definitions::Reanim_EnsureLoaded, definitions::Particle_LoadAll, definitions::Particle_FreeAllDefinitions, definitions::Trail_LoadAll, definitions::Trail_FreeAll;
}  // namespace pvzre
