// What lies under the pointer, asked for as a plant (re/playing.md).
#include "game/board/board_originals.h"

namespace pvzre {
// In the garden the button that sells a plant counts as one too, with the kind of the grave buster; elsewhere that is a plant like others.
Plant* Hit_AsPlant(Hit* hit, Board* board) {
    constexpr int kPlant = 1;
    hit->kind = kPlant;
    Plant* const plant = static_cast<Plant*>(hit->what);
    return plant->type == PlantKind::GraveBuster && board->app->mode != Mode::Garden ? nullptr : plant;
}
REPLACE(0x414480, 0, Hit_AsPlant, eax, ecx)
}  // namespace pvzre
