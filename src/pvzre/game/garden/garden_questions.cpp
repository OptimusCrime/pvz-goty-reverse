// Questions about the garden and its plants (re/garden.md, re/garden_life.md).
#include "framework/library.h"
#include "game/garden/garden_shared.h"

namespace pvzre {
int ZenGarden_PlantNeed(PottedPlant* pot);

namespace {
bool IsLaterDay(std::int64_t now, std::int64_t moment) {
    LibraryDate today, that;
    Library_LocalDate(&today, &now);
    Library_LocalDate(&that, &moment);
    return today.year > that.year || today.dayOfYear > that.dayOfYear;
}
}  // namespace

// Chocolate falls once there is a snail and while there are less than ten pieces.
bool ZenGarden_CanDropChocolate(Garden* garden) {
    constexpr int kCountFrom = 1000;
    const Player& player = *garden->app->player;
    return player.bought[wares::kSnail] != 0 && player.chocolate - kCountFrom < 10;
}
REPLACE(0x52BF30, 0, ZenGarden_CanDropChocolate, eax)

bool ZenGarden_PlantThirsty(Garden* garden, Plant* plant) { return plant->pot != -1 && ZenGarden_PlantNeed(&PotOf(garden, plant)) == kNeedsWater; }
REPLACE(0x52CD50, 0, ZenGarden_PlantThirsty, ecx, eax)

PottedPlant* ZenGarden_InWheelbarrow(Garden* garden) {
    Player& player = *garden->app->player;
    for (int i = 0; i < player.potCount; ++i) if (player.pots[i].garden == kInWheelbarrow) return &player.pots[i];
    return nullptr;
}
REPLACE(0x52FD60, 0, ZenGarden_InWheelbarrow, eax)

bool ZenGarden_AllSprouted(Garden* garden) {
    const Player& player = *garden->app->player;
    for (int i = 0; i < player.potCount; ++i) if (player.pots[i].age == 0) return false;
    return true;
}
REPLACE(0x52CDF0, 0, ZenGarden_AllSprouted, ecx)

// The kind of a found plant: any but the pot and the marigold, which is only sold.
PlantKind ZenGarden_RandomPlant() {
    constexpr int kKinds = 40;
    PlantKind kinds[kKinds];
    int count = 0;
    for (int i = 0; i < kKinds; ++i) if (!IsOneOf(PlantKind(i), PlantKind::Marigold, PlantKind::FlowerPot)) kinds[count++] = PlantKind(i);
    return kinds[RandomBelow(count)];
}
REPLACE(0x530E90, 0, ZenGarden_RandomPlant, eax)  // takes nothing; the bridge wants a place

bool ZenGarden_AnyThirsty(Garden* garden) {
    for (int i = 0; i < garden->app->player->potCount; ++i) if (ZenGarden_PlantNeed(&garden->app->player->pots[i]) == kNeedsWater) return true;
    return false;
}
REPLACE(0x52CCF0, 4, ZenGarden_AnyThirsty, s0)

int ZenGarden_CountWantFood(Garden* garden) {
    int count = 0;
    for (int i = 0; i < garden->app->player->potCount; ++i) if (ZenGarden_PlantNeed(&garden->app->player->pots[i]) == kNeedsFood) ++count;
    return count;
}
REPLACE(0x52CD80, 4, ZenGarden_CountWantFood, s0)

// Are the 32 places of the greenhouse taken? The plants still lying about can be counted in.
bool ZenGarden_IsFull(Garden* garden, bool withPlantsLyingAbout) {
    constexpr int kPlaces = 32;
    int count = 0;
    if (garden->board && withPlantsLyingAbout) {
        count = Board_CountCoins(garden->board, CoinKind::PrizePresent);
        count += Board_CountCoins(garden->board, CoinKind::Present);
    }
    const Player& player = *garden->app->player;
    for (int i = 0; i < player.potCount; ++i) if (player.pots[i].garden == kInGreenhouse) ++count;
    return count >= kPlaces;
}
REPLACE(0x52BF60, 4, ZenGarden_IsFull, esi, s0)

// A wish counts as met for an hour and for the rest of the day.
bool ZenGarden_WishMetToday(PottedPlant* pot) {
    const std::int64_t now = Library_LongSeconds(nullptr);
    return now - pot->wishMetAt < kHour || !IsLaterDay(now, pot->wishMetAt);
}
REPLACE(0x52D300, 4, ZenGarden_WishMetToday, s0)

bool ZenGarden_NewDaySinceWater(PottedPlant* pot) {
    const std::int64_t now = Library_LongSeconds(nullptr);
    return now - pot->wateredAt >= kHour && IsLaterDay(now, pot->wateredAt);
}
REPLACE(0x52D380, 4, ZenGarden_NewDaySinceWater, s0)

bool ZenGarden_WantsChocolate(Garden* garden, Plant* plant) {
    PottedPlant& pot = PotOf(garden, plant);
    return pot.age == kFullGrown && ZenGarden_WishMetToday(&pot) && !HasChocolate(pot);
}
REPLACE(0x52BED0, 0, ZenGarden_WantsChocolate, edx, eax)

// Minutes since the wish was met; none while it has chocolate.
int ZenGarden_PlantIsHappy(Garden* garden, Plant* plant) {
    const PottedPlant& pot = PotOf(garden, plant);
    const int minutes = static_cast<int>(SecondsSince(pot.wishMetAt)) / 60;
    return HasChocolate(pot) ? 0 : minutes;
}
REPLACE(0x530780, 0, ZenGarden_PlantIsHappy, edx, eax)

// What a plant wants now: water until it has had enough, then food; when it is full grown, a spray or music once a day.
int ZenGarden_PlantNeed(PottedPlant* pot) {
    if (pot->age != 0 && GrowsAtNight(pot->type) && pot->garden == kInGreenhouse) return kNeedsNothing;  // it sleeps here
    if (pot->garden == kInWheelbarrow) return kNeedsNothing;
    const bool dry = SecondsSince(pot->wateredAt) > 15;
    if (SecondsSince(pot->grownAt) < kHour || ZenGarden_WishMetToday(pot)) return kNeedsNothing;
    if (Plant_FloatsOnWater(pot->type) && pot->age != 0) {
        if (pot->age != kFullGrown) return pot->garden == kInAquarium ? kNeedsFood : kNeedsNothing;
        return ZenGarden_NewDaySinceWater(pot) ? kNeedsNothing : pot->wish;
    }
    if (!dry) return kNeedsNothing;
    if (pot->waterings < pot->wateringsWanted) return kNeedsWater;
    if (pot->age != kFullGrown) return kNeedsFood;
    if (ZenGarden_NewDaySinceWater(pot)) return kNeedsNothing;
    return pot->wish != 0 ? pot->wish : kNeedsWater;
}
REPLACE(0x52D4A0, 0, ZenGarden_PlantNeed, esi)

int ZenGarden_PlantPrice(Garden* garden, Plant* plant) {
    const PottedPlant& pot = PotOf(garden, plant);
    if (pot.type == PlantKind::Marigold && pot.age >= 0 && pot.age <= 3) return 150 + 50 * pot.age;
    switch (pot.age) {
        case 0: return 150;
        case 1: return 300;
        case 2: return 500;
        case 3: return Plant_SleepsByDay(pot.type) || Plant_FloatsOnWater(pot.type) ? 1000 : 800;
        default: return pot.age;  // there are no others
    }
}
REPLACE(0x52C140, 0, ZenGarden_PlantPrice, edx, eax)

// A free place of the greenhouse. In the neighbour's lesson only those his box of words does not cover.
void ZenGarden_FreePot(Garden* garden, int* column, int* row) {
    WeightedSquare places[8 * 4];
    int count = 0;
    const App& app = *garden->app;
    for (int c = 0; c < 8; ++c)
        for (int r = 0; r < 4; ++r) {
            if (app.neighbourLine != -1 && (c < 2 || r < 1)) continue;
            bool taken = false;
            for (int i = 0; i < app.player->potCount && !taken; ++i) {
                const PottedPlant& pot = app.player->pots[i];
                taken = pot.garden == kInGreenhouse && pot.column == c && pot.row == r;
            }
            if (!taken) places[count++] = {c, r, 1};
        }
    const WeightedSquare* drawn = WeightedPick_Grid(places, count);
    *column = drawn->column;
    *row = drawn->row;
}
REPLACE_VOID(0x52BFC0, 8, ZenGarden_FreePot, eax, s0, s1)

}  // namespace pvzre
