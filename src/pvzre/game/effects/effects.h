#pragma once
// What the rest of the game asks of its effects: particles, trails, animations, and choosing by weight. Written in this folder, in a namespace of its own.
#include <cstdint>

#include "game/records.h"

namespace pvzre {
struct Triangles;
namespace effects {
// Everything that moves and shines (Effects), and the stores all of it lives in.
void Effects_Construct(Effects* effects);
void Effects_Destruct(Effects* effects);
void Pools_FreeAll();
BlockPool* BlockPool_OfSize(int size);
void Emitters_Empty(Pool<Emitter>* emitters);
void ParticleSystems_Empty(Pool<Particles>* systems);
void Particles_Empty(Pool<Particle>* particles);
void List_AddLast(EffectList* list, const std::uint32_t* id);
Animation* Effects_AddReanim(Pool<Animation>* pool);

// Particle systems. `emitter` is the name of one of its emitters, none for all.
Particles* Effects_AddParticles(ParticlePools* pools, float x, float y, int drawOrder, int kind);
void Particles_UpdateSystem(Particles* system);
void ParticleSystem_Draw(Particles* system, Graphics* g);
void ParticleSystem_End(Particles* system);
void ParticleSystem_SetPosition(Particles* system, float x, float y);
void ParticleSystem_SetColour(Particles* system, const int* colour, const char* emitter);
void Particles_CrossFadeSystem(Particles* system, const char* emitter);
void Particles_ScaleAll(Particles* system, float scale);
void Particles_SetExtraDraw(Particles* system, bool on);
void Particles_SetImage(Particles* system, void* picture);
void TriangleGroup_Clear(Triangles* triangles);

// Choosing at random, the heavier the likelier.
Weighted* WeightedPick(Weighted* list, int count);
WeightedSquare* WeightedPick_Grid(WeightedSquare* list, int count);
int WeightedRow_Pick(RowPick* rows);
void WeightedRow_Taken(RowPick* rows, int row);
}  // namespace effects

using effects::Effects_Construct, effects::Effects_Destruct, effects::Pools_FreeAll, effects::BlockPool_OfSize, effects::Emitters_Empty, effects::ParticleSystems_Empty, effects::Particles_Empty, effects::List_AddLast, effects::Effects_AddReanim;
using effects::Effects_AddParticles, effects::Particles_UpdateSystem, effects::ParticleSystem_Draw, effects::ParticleSystem_End, effects::ParticleSystem_SetPosition, effects::ParticleSystem_SetColour, effects::Particles_CrossFadeSystem;
using effects::Particles_ScaleAll, effects::Particles_SetExtraDraw, effects::Particles_SetImage, effects::TriangleGroup_Clear;
inline void ParticleSystem_SetColour(Particles* system, const char* emitter, const Colour* colour) { effects::ParticleSystem_SetColour(system, &colour->red, emitter); }
using effects::WeightedPick, effects::WeightedPick_Grid, effects::WeightedRow_Pick, effects::WeightedRow_Taken;
}  // namespace pvzre
