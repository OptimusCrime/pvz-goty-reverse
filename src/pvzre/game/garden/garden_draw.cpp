// Pots with their plants, what a plant asks for, and the places that are free (re/garden_life.md, re/drawing_details.md).
#include "game/garden/garden_shared.h"
#include "game/modes/mode_drawing.h"

namespace pvzre {
int ZenGarden_PlantNeed(PottedPlant* pot);
float ZenGarden_PlantOffset(PlantKind type, float size);

// A pot with its plant, which grows with its age, at any size.
void ZenGarden_DrawPottedPlant(Garden* garden, Graphics* g, float x, float y, PottedPlant* potted, float scale, bool withPot) {
    constexpr int kPlainPot = 13, kWaterPot = 14, kSproutOfOthers = 15, kSwimming = 17, kInPotOnly = 18, kFacesLeft = 1, kNowhere = -1;
    GraphicsCopy page(g);
    ScaleX(page) = ScaleY(page) = scale;
    PlantKind type = potted->type;
    int look = 0;
    if (potted->age == 0) {
        type = PlantKind::Sprout;
        if (potted->type != PlantKind::Marigold) look = kSproutOfOthers;
    } else if (IsOneOf(type, PlantKind::TangleKelp, PlantKind::SeaShroom) && potted->garden == kInAquarium) look = kSwimming;
    else if (type == PlantKind::SunShroom) look = kInPotOnly;
    else look = potted->colours;
    float right = 0, down = Plant_DrawOffset(nullptr, type, garden->board, kNowhere, kNowhere);
    if (withPot) {
        constexpr float kPotDown = 26;
        PlantImage_Draw(&page, PlantKind::FlowerPot, x, static_cast<float>(static_cast<double>(scale) * kPotDown + y), PlantKind::None, GrowsInWater(type) ? kWaterPot : kPlainPot);
    }
    if (potted->facing == kFacesLeft) {
        ScaleX(page) = -scale;
        right = static_cast<float>(80.0 * scale);
    }
    const auto smaller = [&](double toRight, double toDown, double part) {
        right = static_cast<float>(toRight * ScaleX(page) + right);
        down = static_cast<float>(toDown * ScaleY(page) + down);
        ScaleX(page) = static_cast<float>(ScaleX(page) * part);
        ScaleY(page) = static_cast<float>(ScaleY(page) * part);
    };
    if (potted->age == 1) smaller(20, 40, 0.5);
    else if (potted->age == 2) smaller(10, 20, 0.75);
    if (withPot) down = static_cast<float>(static_cast<double>(Plant_PotHeight(type, scale)) + down);
    down = static_cast<float>(static_cast<double>(ZenGarden_PlantOffset(type, ScaleY(page))) + down);
    PlantImage_Draw(&page, type, static_cast<float>(static_cast<double>(right) + x), static_cast<float>(static_cast<double>(down) + y), PlantKind::None, look);
}
REPLACE_VOID(0x52B920, 28, ZenGarden_DrawPottedPlant, s0, s1, s2, s3, s4, s5, s6)

void ZenGarden_DrawPotSmall(Garden* garden, Graphics* g, PottedPlant* potted, float x, float y) {
    ZenGarden_DrawPottedPlant(garden, g, x, y, potted, 0.7f, true);
}
REPLACE_VOID(0x52B8F0, 8, ZenGarden_DrawPotSmall, edx, ecx, eax, s0, s1)

// The bubble beside a plant with what it wants.
void ZenGarden_DrawNeed(Garden* garden, Plant* plant, Graphics* g) {
    if (plant->pot == -1) return;
    const int need = ZenGarden_PlantNeed(&PotOf(garden, plant));
    if (need == kNeedsNothing) return;
    Graphics_DrawImage(g, g_picturePlantSpeech, 50, 0);
    if (need == kNeedsWater) Graphics_DrawImage(g, g_pictureWaterDrop, 67, 9);
    else if (need == kNeedsFood) Graphics_DrawImageCelAt(g, g_pictureNeeds, 61, 7, 0, 0);
    else if (need == kNeedsSpray) Graphics_DrawImageCelAt(g, g_pictureNeeds, 61, 7, 1, 0);
    else if (need == kNeedsMusic) Graphics_DrawImageCelAt(g, g_pictureNeeds, 60, 7, 2, 0);
}
REPLACE_VOID(0x530A00, 0, ZenGarden_DrawNeed, ecx, eax, edi)

// A shadow on every free place of the aquarium while a plant is held.
void ZenGarden_DrawFreeSpots(Garden* garden, Graphics* g) {
    constexpr int kPacket = 3, kPlantOfGarden = 5, kFromWheelbarrow = 16;  // Hand::holds
    if (garden->shown != kInAquarium || !IsOneOf(garden->board->hand->holds, kPlantOfGarden, kFromWheelbarrow, kPacket)) return;
    const int scene = static_cast<int>(garden->board->scene);
    const PotPlace* places = scene == 6 ? g_mushroomPots : scene == 8 ? g_aquariumPots : scene == 7 ? g_greenhousePots : nullptr;
    const int count = !places ? 0 : scene == 7 ? 32 : 8;
    constexpr float kShadowSize = 1.7f;
    for (int i = 0; i < count; ++i)
        if (!TopPlantOrNone(garden->board, places[i].column, places[i].row)) Image_DrawStretched(g, places[i].x - 35, places[i].y + 33, kShadowSize, kShadowSize);
}
REPLACE_VOID(0x52FF60, 8, ZenGarden_DrawFreeSpots, s0, s1)

// While chocolate is held, the snail asks for it if it had none for an hour.
void ZenGarden_DrawSnailSpeech(GridItem* snail, Graphics* g) {
    constexpr int kSnail = 10, kHoldsChocolate = 13;
    if (snail->type != kSnail || snail->board->hand->holds != kHoldsChocolate) return;
    if (SecondsNow(nullptr) - snail->app->garden->app->player->snailFedAt < kHour) return;
    constexpr float kSmall = 0.44f;
    Graphics_DrawImage(g, g_picturePlantSpeech, static_cast<int>(snail->x + 50.0), static_cast<int>(snail->y - 36.0));
    Image_DrawScaled(g_pictureChocolate, g, static_cast<float>(snail->x + 63.0), static_cast<float>(snail->y - 28.0), kSmall, kSmall);
}
REPLACE_VOID(0x451C40, 0, ZenGarden_DrawSnailSpeech, ecx, eax)
}  // namespace pvzre
