#pragma once
// The groups of the resource list and the variables that get their pictures, sounds and fonts (re/resources.md, "Groups").
#include <cstdint>

namespace pvzre {
namespace definitions {
struct ResourceVariable { std::uint32_t name, variable; };  // where the original has the entry's name, and the place for it

namespace variables {
extern const ResourceVariable kZombatar[220];
extern const ResourceVariable kAlmanac[18];
extern const ResourceVariable kAwardScreen[1];
extern const ResourceVariable kBackground1[3];
extern const ResourceVariable kBackground2[3];
extern const ResourceVariable kBackground3[3];
extern const ResourceVariable kBackground4[5];
extern const ResourceVariable kBackground5[2];
extern const ResourceVariable kBackground6[2];
extern const ResourceVariable kBackgroundUnsodded[3];
extern const ResourceVariable kChallengeScreen[8];
extern const ResourceVariable kCredits[12];
extern const ResourceVariable kGreenHouseGarden[1];
extern const ResourceVariable kGreenHouseOverlay[1];
extern const ResourceVariable kMushroomGarden[1];
extern const ResourceVariable kStore[24];
extern const ResourceVariable kZombieFinalNote[1];
extern const ResourceVariable kZombieNote[1];
extern const ResourceVariable kZombieNote1[1];
extern const ResourceVariable kZombieNote2[1];
extern const ResourceVariable kZombieNote3[1];
extern const ResourceVariable kZombieNote4[1];
extern const ResourceVariable kZombieNoteHelp[1];
extern const ResourceVariable kZombiquarium[3];
extern const ResourceVariable kInit[3];
extern const ResourceVariable kLoaderBar[9];
extern const ResourceVariable kLoadingFonts[18];
extern const ResourceVariable kLoadingImages[367];
extern const ResourceVariable kLoadingSounds[165];
}  // namespace variables
}  // namespace definitions
}  // namespace pvzre
