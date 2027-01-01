// The four lawns that the advert and the opening of the last film show: who stands where (re/minigames.md, re/drawing_details.md).
#include "framework/tables/widget_tables.h"
#include "game/intro/intro_shared.h"

namespace pvzre {
void Board_ClearObjects(Intro* intro);
Zombie* Board_AddZombie(Board* board, ZombieKind type, int row, int wave);
void Plant_Initialise(Plant* plant, int column, int row, PlantKind type, PlantKind copied);
Plant* PlantPool_Allocate(Pool<Plant>* pool);
float Zombie_PosYForRow(Zombie* zombie, int row);

namespace {
struct ShownPlant { signed char row, column, type; };
struct ShownZombie { signed char row, type; short x; };
constexpr int kZombieOrder = 303004, kOrderPerRow = 10000, kUpdatesBefore = 100;
constexpr ShownPlant kPoolOfOpeningPlants[] = {
    {1, 0, 18}, {2, 0, 16}, {2, 0, 0}, {3, 0, 16}, {3, 0, 0}, {4, 0, 1}, {0, 1, 18}, {1, 1, 1}, {2, 1, 16}, {2, 1, 1}, {4, 1, 18}, {5, 1, 18},
    {0, 2, 1}, {1, 2, 0}, {3, 2, 16}, {3, 2, 0}, {4, 2, 1}, {5, 2, 1}, {0, 3, 22}, {4, 3, 18}, {2, 4, 16}, {2, 4, 22}, {1, 5, 22}, {4, 5, 22},
    {5, 5, 22}, {0, 6, 21}, {4, 6, 21}, {1, 7, 21},
};
constexpr ShownZombie kPoolOfOpeningZombies[] = {
    {0, 0, 460}, {0, 7, 680}, {0, 2, 730}, {0, 0, 810}, {1, 2, 670}, {1, 0, 740}, {1, 0, 880}, {2, 0, 500}, {2, 2, 680}, {3, 4, 604}, {3, 11, 880}, {4, 0, 600},
    {4, 4, 690}, {4, 0, 780}, {5, 22, 730}, {5, 0, 590},
};
constexpr ShownPlant kPoolPlants[] = {
    {1, 0, 18}, {2, 0, 16}, {2, 0, 0}, {3, 0, 16}, {3, 0, 0}, {4, 0, 1}, {0, 1, 18}, {1, 1, 1}, {2, 1, 16}, {2, 1, 1}, {4, 1, 18}, {5, 1, 18},
    {0, 2, 1}, {1, 2, 0}, {3, 2, 16}, {3, 2, 0}, {4, 2, 1}, {5, 2, 1}, {4, 3, 18}, {0, 4, 22}, {2, 4, 16}, {2, 4, 22}, {1, 5, 22}, {4, 5, 22},
    {5, 5, 22}, {0, 6, 21}, {3, 6, 19}, {4, 6, 21}, {5, 6, 17}, {1, 7, 21},
};
constexpr ShownZombie kPoolZombies[] = {
    {0, 0, 460}, {0, 12, 680}, {1, 2, 670}, {1, 0, 740}, {2, 0, 500}, {2, 2, 680}, {3, 0, 604}, {4, 0, 690}, {4, 0, 740}, {5, 4, 730}, {5, 0, 590},
};
constexpr ShownPlant kFogPlants[] = {
    {1, 0, 9}, {4, 0, 9}, {0, 1, 9}, {1, 1, 9}, {2, 1, 16}, {2, 1, 26}, {4, 1, 9}, {5, 1, 9}, {0, 2, 26}, {4, 2, 26}, {5, 2, 10}, {1, 3, 10},
    {2, 3, 16}, {3, 3, 16}, {3, 3, 26}, {5, 3, 8}, {0, 4, 8}, {1, 4, 31}, {2, 4, 24}, {5, 4, 8}, {1, 5, 8}, {2, 5, 16}, {2, 5, 25}, {3, 5, 24},
    {2, 6, 24}, {3, 6, 24},
};
constexpr ShownZombie kFogZombies[] = {
    {0, 0, 460}, {0, 0, 680}, {0, 16, 780}, {1, 2, 670}, {1, 16, 640}, {2, 4, 640}, {3, 2, 780}, {4, 16, 704}, {4, 0, 690}, {5, 4, 590}, {5, 0, 740},
};
constexpr ShownPlant kRoofPlants[] = {
    {0, 0, 33}, {0, 0, 32}, {1, 0, 33}, {1, 0, 32}, {2, 0, 33}, {2, 0, 1}, {3, 0, 33}, {3, 0, 1}, {4, 0, 33}, {4, 0, 32}, {0, 1, 33}, {0, 1, 32},
    {1, 1, 33}, {1, 1, 1}, {2, 1, 33}, {2, 1, 32}, {3, 1, 33}, {3, 1, 32}, {4, 1, 33}, {4, 1, 1}, {0, 2, 33}, {0, 2, 32}, {1, 2, 33}, {1, 2, 32},
    {2, 2, 33}, {2, 2, 32}, {3, 2, 33}, {3, 2, 1}, {4, 2, 33}, {4, 2, 32}, {1, 3, 33}, {1, 3, 32}, {2, 3, 33}, {2, 3, 32}, {3, 3, 33}, {3, 3, 1},
    {4, 3, 33}, {4, 3, 32}, {0, 4, 33}, {0, 4, 6}, {1, 4, 33}, {1, 4, 6}, {2, 4, 33}, {2, 4, 7}, {3, 4, 33}, {2, 5, 33}, {2, 5, 3}, {3, 5, 33},
    {3, 5, 18}, {4, 5, 33}, {4, 5, 3},
};
constexpr ShownZombie kRoofZombies[] = {
    {0, 0, 460}, {0, 0, 680}, {1, 22, 780}, {1, 2, 670}, {0, 0, 580}, {1, 0, 540}, {1, 4, 500}, {2, 4, 640}, {3, 2, 780}, {3, 0, 380}, {4, 22, 704}, {4, 0, 690},
    {4, 0, 590},
};

void Place(Board* board, const ShownPlant& shown) {
    Plant* const plant = PlantPool_Allocate(&board->plants);
    plant->onBoard = true;
    Plant_Initialise(plant, shown.column, shown.row, static_cast<PlantKind>(shown.type), PlantKind::None);
}
void Place(Board* board, const ShownZombie& shown) {
    Zombie* const zombie = Board_AddZombie(board, static_cast<ZombieKind>(shown.type), shown.row, 0);
    zombie->x = shown.x;
    const float y = Zombie_PosYForRow(zombie, shown.row);
    zombie->row = shown.row;
    zombie->y = y;
    zombie->drawOrder = kZombieOrder + kOrderPerRow * shown.row;
    zombie->place.x = static_cast<int>(zombie->x);
    zombie->place.y = static_cast<int>(y);
}

// Everybody in place, and a second of play before it is seen.
template <class Plants, class Zombies> void Build(Intro* intro, const Plants& plants, const Zombies& zombies) {
    for (const ShownPlant& plant : plants) Place(intro->board, plant);
    for (const ShownZombie& zombie : zombies) Place(intro->board, zombie);
    intro->stopped = true;
    for (int update = 0; update < kUpdatesBefore; ++update) CallVirtual(intro->board, &ContainerTable::Update);
    intro->stopped = false;
}
void Begin(Intro* intro) {
    Board_ClearObjects(intro);
    intro->app->mute = true;
}
}  // namespace

void Upsell_ScenePool(Intro* intro) {
    Begin(intro);
    Build(intro, kPoolOfOpeningPlants, kPoolOfOpeningZombies);  // stays silent
}
REPLACE_VOID(0x442100, 0, Upsell_ScenePool, edi)

void Upsell_ScenePool2(Intro* intro) {
    Begin(intro);
    Build(intro, kPoolPlants, kPoolZombies);
    intro->app->mute = false;
}
REPLACE_VOID(0x442DB0, 0, Upsell_ScenePool2, edi)

void Upsell_SceneFog(Intro* intro) {
    Begin(intro);
    intro->board->scene = Scene::Fog;
    Build(intro, kFogPlants, kFogZombies);
    intro->app->mute = false;
}
REPLACE_VOID(0x443800, 0, Upsell_SceneFog, edi)

void Upsell_SceneRoof(Intro* intro) {
    Board* const board = intro->board;
    Begin(intro);
    board->scene = Scene::Roof;
    for (int row = 0; row < 6; ++row) board->rowKinds[row] = row < 5 ? RowKind::Lawn : RowKind::Bare;
    for (auto& column : board->squares) for (int row = 0; row < 6; ++row) column[row] = board->rowKinds[row] != RowKind::Bare ? SquareKind::Grass : SquareKind::Bare;
    Build(intro, kRoofPlants, kRoofZombies);
    intro->app->mute = false;
}
REPLACE_VOID(0x444250, 0, Upsell_SceneRoof, edi)
}  // namespace pvzre
