// What happens to the plants of the garden: put down, carried, watered, happy (re/garden.md, re/garden_life.md).
#include "framework/tables/program_table.h"
#include "framework/library.h"
#include "game/garden/garden_shared.h"

namespace pvzre {
int Curve_WholeNumber(int start, int end, int now, int from, int to, int curve);
float Random_Between(float from, float to);
int ZenGarden_PlantIsHappy(Garden* garden, Plant* plant);
int ZenGarden_PlantNeed(PottedPlant* pot);
bool ZenGarden_NewDaySinceWater(PottedPlant* pot);
bool ZenGarden_WishMetToday(PottedPlant* pot);
void ZenGarden_FreePot(Garden* garden, int* column, int* row);
void ZenGarden_AddSnail(Garden* garden);

namespace {
constexpr int kSoundPlanted = 7, kSoundCoin = 4, kSoundWish = 0x47, kFromPlant = 3;
constexpr int kShopDialog = 4, kOtherDialog = 47;
constexpr float kFastFrom = 25;
}  // namespace

void ZenGarden_RemovePlant(Garden* garden, Plant* plant) {
    Plant_Remove(plant);
    if (Plant* under = PotUnder(garden->board, plant->column, plant->row)) Plant_Remove(under);
}
REPLACE_VOID(0x52BDE0, 4, ZenGarden_RemovePlant, s0, eax)

void ZenGarden_IntoWheelbarrow(Garden* garden, Plant* plant) {
    PottedPlant& pot = PotOf(garden, plant);
    ZenGarden_RemovePlant(garden, plant);
    pot.garden = kInWheelbarrow;
    pot.column = pot.row = 0;
    PlaySound(garden->app, kSoundPlanted);
}
REPLACE_VOID(0x52FCD0, 0, ZenGarden_IntoWheelbarrow, ecx, eax)

// Puts the plants of the garden shown on the board.
void ZenGarden_Start(Garden* garden) {
    garden->board = garden->app->board;
    for (int i = 0; i < garden->app->player->potCount; ++i) if (garden->app->player->pots[i].garden == garden->shown) ZenGarden_CreatePlant(garden, i);
    garden->board->challenge->stateTime = 3000;
    ZenGarden_AddSnail(garden);
    Music_PlayForLevel(garden->app->music);
}
REPLACE_VOID(0x52BE50, 0, ZenGarden_Start, esi)

// A new plant for the greenhouse.
void ZenGarden_PlacePot(Garden* garden, PottedPlant* plant) {
    const int number = garden->app->player->potCount;
    PottedPlant& pot = garden->app->player->pots[number];
    pot = *plant;
    pot.garden = kInGreenhouse;
    pot.wateredAt = 0;
    ZenGarden_FreePot(garden, &pot.column, &pot.row);
    ++garden->app->player->potCount;
    if (garden->app->mode != Mode::Garden || !garden->board || pot.garden != garden->shown) return;
    Plant* shown = ZenGarden_CreatePlant(garden, number);
    if (!CallVirtual<void*>(garden->app, &ProgramTable::GetDialog, kShopDialog)) Board_PlantingEffects(garden->board, pot.column, pot.row, shown);
}
REPLACE_VOID(0x52C090, 4, ZenGarden_PlacePot, s0, edx)

// On a new day full grown plants want water again; those in the water have a wish at once.
void ZenGarden_NewDay(Garden* garden) {
    if (!garden->app->player) return;
    for (int i = 0; i < garden->app->player->potCount; ++i) {
        PottedPlant& pot = garden->app->player->pots[i];
        if (pot.age != kFullGrown || !ZenGarden_NewDaySinceWater(&pot)) continue;
        if (GrowsInWater(pot.type)) {
            pot.wateredAt = Library_LongSeconds(nullptr);
            pot.wish = RandomBelow(2) + kNeedsSpray;
        } else pot.waterings = pot.wish = 0;
    }
}
REPLACE_VOID(0x52D400, 4, ZenGarden_NewDay, s0)

void ZenGarden_AddGlow(Garden* garden, Plant* plant) {
    constexpr int kRound = 0x57, kInWater = 0x56, kOnPot = 0x55;
    Plant* under = PotUnder(garden->board, plant->column, plant->row);
    if (!under) Plant_AddParticle(plant, plant->place.x + 40, plant->place.y + 60, plant->drawOrder - 1, kRound);
    else if (GrowsInWater(plant->type)) Plant_AddParticle(under, under->place.x + 40, under->place.y + 61, under->drawOrder - 1, kInWater);
    else Plant_AddParticle(under, under->place.x + 40, under->place.y + 63, under->drawOrder - 1, kOnPot);
}
REPLACE_VOID(0x52D180, 0, ZenGarden_AddGlow, eax, ecx)

void ZenGarden_RemoveGlow(Garden* garden, Plant* plant) {
    const Plant* under = PotUnder(garden->board, plant->column, plant->row);
    if (Particles* glow = garden->app->effects->particles->systems.Find(under ? under->particles : plant->particles)) ParticleSystem_End(glow);
}
REPLACE_VOID(0x52D250, 4, ZenGarden_RemoveGlow, s0, edi)

void ZenGarden_FeedChocolate(Garden* garden, Plant* plant) {
    constexpr int kParticlesEaten = 0x46;
    PotOf(garden, plant).chocolateAt = Library_LongSeconds(nullptr);
    plant->actionTime = 200;
    AddParticles(garden->app, static_cast<float>(plant->place.x + 40.0), static_cast<float>(plant->place.y + 40.0), plant->drawOrder + 1, kParticlesEaten);
}
REPLACE_VOID(0x52DC90, 0, ZenGarden_FeedChocolate, ebx, eax)

void ZenGarden_WaterPlant(Garden* garden, Plant* plant) {
    PottedPlant& pot = PotOf(garden, plant);
    ++pot.waterings;
    const std::int64_t now = Library_LongSeconds(nullptr);
    int earlier = RandomBelow(9);  // so that not all are dry at the same time
    if (IsOneOf(garden->board->lesson, Lesson::WaterIt, Lesson::KeepWatering)) earlier = 9;
    pot.wateredAt = now - earlier;
    PlaySound(garden->app, kSoundCoin);
    Board_AddCoin(garden->board, plant->place.x + 40, plant->place.y, CoinKind::Silver, kFromPlant);
    if (pot.age == kFullGrown && pot.wish == 0) pot.wish = RandomBelow(2) + kNeedsSpray;
    if (garden->board->lesson == Lesson::WaterIt) {
        garden->board->lesson = Lesson::KeepWatering;
        ShowLongAdvice(garden->board, names::gardenKeepWatering);
    }
}
REPLACE_VOID(0x52CE30, 4, ZenGarden_WaterPlant, ecx, s0)

// Spray or music: gold, more of it for the plants that need another garden.
void ZenGarden_WishMet(Garden* garden, Plant* plant) {
    PottedPlant& pot = PotOf(garden, plant);
    pot.wishMetAt = Library_LongSeconds(nullptr);
    pot.wish = pot.waterings = 0;
    PlaySound(garden->app, kSoundWish);
    PlaySound(garden->app, kSoundCoin);
    const Rect& at = plant->place;
    Board_AddCoin(garden->board, at.x + 40, at.y, CoinKind::Gold, kFromPlant);
    if (!GrowsAtNight(plant->type) && !GrowsInWater(plant->type)) return;
    Board_AddCoin(garden->board, at.x + 10, at.y, CoinKind::Gold, kFromPlant);
    Board_AddCoin(garden->board, at.x + 70, at.y, CoinKind::Gold, kFromPlant);
}
REPLACE_VOID(0x52CB70, 4, ZenGarden_WishMet, s0, esi)

// Chocolate makes a plant move twice as fast.
void ZenGarden_AnimationSpeed(Garden* garden, Plant* plant) {
    App& app = *garden->app;
    Animation& body = AnimationOf(&app, plant->animations[0]);
    const bool chocolate = HasChocolate(PotOf(garden, plant));
    if ((body.rate >= kFastFrom) == chocolate) return;
    float rate;
    if (plant->type == PlantKind::PotatoMine) rate = 12;
    else if (IsOneOf(plant->type, PlantKind::Peashooter, PlantKind::SnowPea, PlantKind::Repeater, PlantKind::LeftRepeater, PlantKind::GatlingPea, PlantKind::SplitPea,
                     PlantKind::Threepeater, PlantKind::Marigold)) rate = static_cast<float>(RandomFloatBelow(5) + 15.0);
    else rate = Random_Between(10, 15);
    if (chocolate) {
        rate = static_cast<float>(static_cast<double>(rate) + rate);
        if (rate < kFastFrom) rate = kFastFrom;
    }
    body.rate = rate;
    for (int i = 1; i < 4; ++i)
        if (Animation* head = FindAnimation(app, plant->animations[i])) {
            head->rate = body.rate;
            head->at = body.at;
        }
}
REPLACE_VOID(0x530540, 4, ZenGarden_AnimationSpeed, eax, s0)

// A happy plant gives a coin now and then, the later the longer ago its wish was met.
void ZenGarden_UpdatePlantNeeds(Garden* garden, Plant* plant) {
    --plant->actionTime;
    ZenGarden_AnimationSpeed(garden, plant);
    if (HasChocolate(PotOf(garden, plant))) --plant->actionTime;
    if (plant->actionTime > 0) return;
    constexpr int kFreshMinutes = 5, kTiredMinutes = 30, kStraight = 1, kLeast = 1800;
    plant->actionTime = RandomBelow(Curve_WholeNumber(kFreshMinutes, kTiredMinutes, ZenGarden_PlantIsHappy(garden, plant), 3000, 15000, kStraight) - (kLeast - 1)) + kLeast;
    PlaySound(garden->app, kSoundCoin);
    const int drawn = RandomBelow(1000);
    const bool gold = Curve_WholeNumber(kFreshMinutes, kTiredMinutes, ZenGarden_PlantIsHappy(garden, plant), 0, 80, kStraight) + drawn < 100;
    Board_AddCoin(garden->board, plant->place.x, plant->place.y, gold ? CoinKind::Gold : CoinKind::Silver, kFromPlant);
}
REPLACE_VOID(0x530800, 0, ZenGarden_UpdatePlantNeeds, edi, esi)

// How the plant and its pot look, by what it wants.
void ZenGarden_UpdateLook(Garden* garden, Plant* plant) {
    PottedPlant& pot = PotOf(garden, plant);
    const PlantState was = plant->state;
    const int need = ZenGarden_PlantNeed(&pot);
    if (need == kNeedsWater) plant->state = PlantState::Plain;
    else if (need != kNeedsNothing) plant->state = PlantState::GardenWants;
    else if (ZenGarden_WishMetToday(&pot)) plant->state = PlantState::GardenHappy;
    else plant->state = plant->asleep ? PlantState::Plain : PlantState::GardenStands;
    if (was == plant->state) return;

    const Plant* under = PotUnder(garden->board, plant->column, plant->row);
    if (under && !GrowsInWater(plant->type)) {
        Animation& potAnimation = AnimationOf(garden->app, under->animations[0]);
        void* const picture = IsOneOf(plant->state, PlantState::GardenStands, PlantState::GardenWants, PlantState::GardenHappy) ? g_pictureWateredPot : nullptr;
        Reanim_SetPictureOfTrack(&potAnimation, names::partPot, picture);
    }
    if (was == PlantState::GardenHappy) ZenGarden_RemoveGlow(garden, plant);
    if (plant->state == PlantState::GardenHappy) {
        Plant_SetAsleep(plant, false);
        ZenGarden_AddGlow(garden, plant);
    } else if (Plant_SleepsByDay(plant->type) && !IsOneOf(garden->board->scene, Scene::Night, Scene::Fog, Scene::RoofNight, Scene::MushroomGarden, Scene::Aquarium)) {
        Plant_SetAsleep(plant, true);
    }
}
REPLACE_VOID(0x52CFC0, 4, ZenGarden_UpdateLook, s0, eax)

void ZenGarden_UpdatePlant(Garden* garden, Plant* plant) {
    PottedPlant& pot = PotOf(garden, plant);
    const std::int64_t now = Library_LongSeconds(nullptr);
    if (pot.wateredAt > now || pot.wishMetAt > now || pot.grownAt > now || pot.chocolateAt > now)  // the clock was put back
        pot.wateredAt = pot.wishMetAt = pot.grownAt = pot.chocolateAt = 0;
    if (plant->asleep) return;
    if (plant->stateTime > 0) --plant->stateTime;
    if (pot.age == kFullGrown && ZenGarden_WishMetToday(&pot)) ZenGarden_UpdatePlantNeeds(garden, plant);
    ZenGarden_UpdateLook(garden, plant);
}
REPLACE_VOID(0x530940, 0, ZenGarden_UpdatePlant, ecx, eax)

// The neighbour's lesson goes on when his words are over: an arrow at the watering can.
void ZenGarden_LessonPickCan(Garden* garden) {
    Board* board = garden->board;
    Rect place;
    Board_HasShovel(board, &place);
    int x = place.x;
    if (board->app->mode != Mode::Tree) {
        constexpr int kFirstTool = 6, kTools = 10, kNotCounted = 14;
        bool all = true;
        for (int tool = kFirstTool; tool < kFirstTool + kTools; ++tool) if (tool != kNotCounted && !Board_ToolUnlocked(board, tool)) all = false;
        x = all ? 0 : 30;
    }
    Tutorial_ShowArrow(board, x + 10, place.y + 10);
    ShowLongAdvice(garden->board, names::gardenTakeCan);
    garden->board->lesson = Lesson::TakeCan;
}
REPLACE_VOID(0x530090, 4, ZenGarden_LessonPickCan, s0)

void ZenGarden_ClickDave(Garden* garden) {
    if (garden->app->neighbourLine == -1) return;
    if (CallVirtual<void*>(garden->app, &ProgramTable::GetDialog, kShopDialog) || CallVirtual<void*>(garden->app, &ProgramTable::GetDialog, kOtherDialog)) return;
    constexpr int kLineGiftOfPlants = 2102, kLineCan = 2104;
    if (garden->app->neighbourLine == kLineCan) ZenGarden_LessonPickCan(garden);
    if (!CrazyDave_NextLine(garden->app)) { CrazyDave_Leave(garden->app); return; }
    if (garden->app->neighbourLine != kLineGiftOfPlants || garden->app->player->potCount != 0) return;
    for (int i = 0; i < 2; ++i) {
        PottedPlant plant;
        PottedPlant_New(&plant, PlantKind::Marigold);
        plant.colours = RandomBelow(11) + 2;
        plant.wateringsWanted = 3;
        ZenGarden_PlacePot(garden->app->garden, &plant);
    }
}
REPLACE_VOID(0x5301D0, 0, ZenGarden_ClickDave, edi)
}  // namespace pvzre
