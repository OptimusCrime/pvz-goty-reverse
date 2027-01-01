#pragma once
// The particle systems and trails that the program has read, by kind.
#include "game/definitions/definition_shared.h"
#include "game/effects/particle_shared.h"
#include "game/effects/trail_record.h"

namespace pvzre {
template <class Kind> struct KnownDefinitions {
    int count;
    Kind* kinds;
    int fileCount;
    const definitions::DefinitionFile* files;  // what they are read from
    void Forget() { *this = {}; }
};
inline auto& g_particles = GameVariable<KnownDefinitions<SystemKind>>(0x731C98);
inline auto& g_trails = GameVariable<KnownDefinitions<TrailKind>>(0x731CB0);
}  // namespace pvzre
