#pragma once
// What the files of the garden share (re/garden.md, re/garden_life.md).
#include "framework/library.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
constexpr int kInGreenhouse = 0, kInWheelbarrow = 2, kInAquarium = 3;  // PottedPlant::garden
constexpr int kFullGrown = 3;                                          // PottedPlant::age
constexpr int kHour = 3600, kChocolateLasts = 300;                     // seconds
enum Need { kNeedsNothing = 0, kNeedsWater = 1, kNeedsFood = 2, kNeedsSpray = 3, kNeedsMusic = 4 };

inline PottedPlant& PotOf(Garden* garden, const Plant* plant) { return garden->app->player->pots[plant->pot]; }
inline std::int64_t SecondsSince(std::int64_t moment) { return Library_LongSeconds(nullptr) - moment; }
inline bool HasChocolate(const PottedPlant& pot) { return SecondsSince(pot.chocolateAt) < kChocolateLasts; }

inline bool GrowsAtNight(PlantKind t) {
    return IsOneOf(t, PlantKind::PuffShroom, PlantKind::SeaShroom, PlantKind::SunShroom, PlantKind::FumeShroom, PlantKind::HypnoShroom, PlantKind::DoomShroom,
                   PlantKind::IceShroom, PlantKind::MagnetShroom, PlantKind::ScaredyShroom, PlantKind::GloomShroom);
}
inline bool GrowsInWater(PlantKind t) { return IsOneOf(t, PlantKind::LilyPad, PlantKind::TangleKelp, PlantKind::SeaShroom, PlantKind::Cattail); }

// The flower pot under a plant of the garden.
inline Plant* PotUnder(Board* board, int column, int row) {
    if (static_cast<unsigned>(column) > 8 || static_cast<unsigned>(row) > 5) return nullptr;
    if (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro)) return nullptr;
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    return on.under;
}
inline void ShowLongAdvice(Board* board, const char* name) {
    constexpr int kUntilNext = 17;
    NamedText text(name);
    Message_Show(board->message, &text, kUntilNext);
    board->advice = -1;
}
}  // namespace pvzre
