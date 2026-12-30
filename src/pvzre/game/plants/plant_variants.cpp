// The looks of plants in the garden, and whether a magnet still pulls.
#include <cmath>

#include "game/plants/plant_parts.h"

namespace pvzre {
// Something of what the magnet holds is still on its way to its place; the gold magnet: it holds anything at all. (Draws nothing, in spite of the name.)
bool Plant_DrawBehind(Plant* plant) {
    if (plant->type == PlantKind::GoldMagnet) {
        for (const HeldMetal& held : plant->metal) if (held.kind) return true;
    } else if (plant->type == PlantKind::MagnetShroom) {
        for (const HeldMetal& held : plant->metal) {
            if (!held.kind) continue;
            const float dx = static_cast<float>(static_cast<double>(plant->place.x) + held.toX - held.x), dy = static_cast<float>(static_cast<double>(plant->place.y) + held.toY - held.y);
            const float squares = static_cast<float>(static_cast<double>(dx) * dx + static_cast<double>(dy) * dy);
            if (static_cast<float>(std::sqrt(static_cast<double>(squares))) > 20) return true;
        }
    }
    return false;
}
REPLACE(0x468090, 0, Plant_DrawBehind, ebx)

// Marigolds come in eleven colours; a few other kinds look different in the garden. The numbers are saved with the potted plant.
void PlantImage_Create(Animation* body, int variant) {
    static constexpr int kPetals[11][3] = {{255, 255, 255}, {230, 30, 195}, {250, 125, 5}, {255, 145, 215}, {160, 255, 245}, {230, 30, 30},
                                           {5, 130, 255}, {195, 55, 235}, {235, 210, 255}, {255, 245, 55}, {180, 255, 105}};
    constexpr int kFirstPetals = 2, kLastPetals = 12;
    if (variant >= kFirstPetals && variant <= kLastPetals) {
        AnimationTrack& petals = TrackOf(*body, "Marigold_petals");
        for (int i = 0; i < 3; ++i) petals.colour[i] = kPetals[variant - kFirstPetals][i];
        petals.colour[3] = 255;
        return;
    }
    switch (variant) {
        case 1: body->colour = 0; break;
        case 16: body->colour = 1; break;
        case 13: Reanim_SetPart(body, "anim_zengarden"); break;
        case 14: Reanim_SetPart(body, "anim_waterplants"); break;
        case 15: Reanim_SetPart(body, "anim_idle_noflower"); break;
        case 17: Reanim_SetPart(body, "anim_idle_aquarium"); break;
        case 18: Reanim_SetPart(body, "anim_bigidle"); break;
        default: break;
    }
}
REPLACE_VOID(0x476F50, 0, PlantImage_Create, eax, edi)
}  // namespace pvzre
