// A plant is put on the lawn by the player (re/playing.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_IsWater(Board* board, int column, int row);
int Board_CountPlants(Board* board, PlantKind type);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);

namespace {
constexpr int kDrops = 22, kEarth = 21, kSoundPlant = 7, kSoundWater = 52, kSoundGreenhouse = 92;
}

void Board_PlantingEffects(Board* board, int column, int row, Plant* plant) {
    App& app = *board->app;
    const int x = Board_ColumnToPixelX(board, column, row) + 41;
    int y = Board_ColumnToPixelY(board, column, row) + 74;
    if (plant && plant->type == PlantKind::LilyPad) y += 15;
    else if (plant && plant->type == PlantKind::FlowerPot) y += 30;
    if (board->scene == Scene::Greenhouse) return PlayGroup(app, kSoundGreenhouse);
    if (board->scene == Scene::Aquarium) return PlayGroup(app, kSoundWater);
    if (plant->type == PlantKind::CoffeeBean) return PlayGroup(app, kSoundPlant);
    const bool water = Board_IsWater(board, column, row);
    PlayGroup(app, water ? kSoundWater : kSoundPlant);
    Effects_AddParticles(app.effects->particles, static_cast<float>(x), static_cast<float>(y), 400000, water ? kDrops : kEarth);
}
REPLACE_VOID(0x4102E0, 4, Board_PlantingEffects, edx, ecx, eax, s0)

// With sound and earth; what was planted counts for the achievements.
Plant* Board_AddPlantWithEffects(Board* board, int column, int row, PlantKind type, PlantKind copied) {
    Plant* plant = PlantPool_Allocate(&board->plants);
    plant->onBoard = true;
    Plant_Initialise(plant, column, row, type, copied);
    Board_PlantingEffects(board, column, row, plant);
    Challenge_PicturePlantPlaced(board->challenge, plant);
    const int sunPlants = Board_CountPlants(board, PlantKind::Sunflower) + Board_CountPlants(board, PlantKind::SunShroom);
    if (sunPlants > board->mostSunPlants) board->mostSunPlants = sunPlants;

    const PlantKind real = type == PlantKind::Imitater ? copied : type;
    if (IsOneOf(real, PlantKind::Peashooter, PlantKind::SnowPea, PlantKind::Repeater, PlantKind::Threepeater, PlantKind::SplitPea, PlantKind::GatlingPea)) board->peasPlanted = true;
    if (IsOneOf(real, PlantKind::CabbagePult, PlantKind::KernelPult, PlantKind::MelonPult, PlantKind::WinterMelon)) board->lobbersPlanted = true;
    if (IsOneOf(real, PlantKind::PuffShroom, PlantKind::SunShroom, PlantKind::FumeShroom, PlantKind::HypnoShroom, PlantKind::ScaredyShroom, PlantKind::IceShroom, PlantKind::DoomShroom,
                PlantKind::MagnetShroom, PlantKind::SeaShroom, PlantKind::GloomShroom)) board->mushroomPlanted = true;
    else if (real != PlantKind::CoffeeBean) board->onlyMushrooms = false;
    return plant;
}
REPLACE(0x4105A0, 16, Board_AddPlantWithEffects, s0, s1, eax, s2, s3)
}  // namespace pvzre
