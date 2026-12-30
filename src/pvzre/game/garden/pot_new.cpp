// A plant for the garden, just bought or won (re/garden.md).
#include <cstring>

#include "game/originals.h"

namespace pvzre {
void PottedPlant_New(PottedPlant* pot, PlantKind type) {
    std::memset(static_cast<void*>(pot), 0, sizeof *pot);
    pot->type = type;
    pot->facing = RandomBelow(2);
    pot->wateringsWanted = RandomBelow(3) + 3;
}
REPLACE_VOID(0x470EB0, 4, PottedPlant_New, esi, s0)
}  // namespace pvzre
