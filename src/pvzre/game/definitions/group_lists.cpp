// The program has a variable for every entry of the resource list. Once a group is loaded its variables are filled, by the group's own list (re/resources.md, "Groups").
#include <string_view>

#include "framework/tables/file_tables.h"
#include "game_data.h"
#include "game/definitions/group_lists.h"
#include "game/definitions/group_shared.h"

namespace pvzre {
namespace definitions {
namespace {
inline bool& g_numbersOutdated = GameVariable<bool>(0x731C84);  // a table from picture to number has to be made anew

// What an entry is, the beginning of its name says.
std::uint32_t Ask(ResourceManager* manager, std::string_view id) {
    const OwnText name(id.data());
    if (id.starts_with("SOUND_")) return CallVirtual<std::uint32_t>(manager, &ResourceManagerTable::GetSoundThrow, &name);
    if (id.starts_with("FONT_") && !id.starts_with("FONT_IMAGE_")) return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(CallVirtual(manager, &ResourceManagerTable::GetFontThrow, &name)));  // the letters of some fonts are pictures of the list
    PictureHold picture;
    const PictureRef* const found = CallVirtual<const PictureRef*>(manager, &ResourceManagerTable::GetImageThrow, &picture.shared, &name);
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(SharedImageRef_GetAsMemoryImage(found)));
}
template <std::size_t count> bool FillVariables(ResourceManager* manager, const ResourceVariable (&entries)[count]) {
    g_numbersOutdated = true;
    try {
        for (const ResourceVariable& entry : entries) GameVariable<std::uint32_t>(entry.variable) = Ask(manager, GameText(entry.name));
    } catch (...) {  // like the original: whatever went wrong, the group is not there
        return false;
    }
    return true;
}
}  // namespace

bool Resources_Load_Zombatar(ResourceManager* manager) { return FillVariables(manager, variables::kZombatar); }
REPLACE(0x47CFA0, 0, Resources_Load_Zombatar, ecx)
bool Resources_Load_Almanac(ResourceManager* manager) { return FillVariables(manager, variables::kAlmanac); }
REPLACE(0x480C30, 0, Resources_Load_Almanac, ecx)
bool Resources_Load_AwardScreen(ResourceManager* manager) { return FillVariables(manager, variables::kAwardScreen); }
REPLACE(0x4812A0, 0, Resources_Load_AwardScreen, ecx)
bool Resources_Load_Background1(ResourceManager* manager) { return FillVariables(manager, variables::kBackground1); }
REPLACE(0x481360, 0, Resources_Load_Background1, ecx)
bool Resources_Load_Background2(ResourceManager* manager) { return FillVariables(manager, variables::kBackground2); }
REPLACE(0x4814D0, 0, Resources_Load_Background2, ecx)
bool Resources_Load_Background3(ResourceManager* manager) { return FillVariables(manager, variables::kBackground3); }
REPLACE(0x481640, 0, Resources_Load_Background3, ecx)
bool Resources_Load_Background4(ResourceManager* manager) { return FillVariables(manager, variables::kBackground4); }
REPLACE(0x4817B0, 0, Resources_Load_Background4, ecx)
bool Resources_Load_Background5(ResourceManager* manager) { return FillVariables(manager, variables::kBackground5); }
REPLACE(0x4819D0, 0, Resources_Load_Background5, ecx)
bool Resources_Load_Background6(ResourceManager* manager) { return FillVariables(manager, variables::kBackground6); }
REPLACE(0x481AE0, 0, Resources_Load_Background6, ecx)
bool Resources_Load_BackgroundUnsodded(ResourceManager* manager) { return FillVariables(manager, variables::kBackgroundUnsodded); }
REPLACE(0x481BF0, 0, Resources_Load_BackgroundUnsodded, ecx)
bool Resources_Load_ChallengeScreen(ResourceManager* manager) { return FillVariables(manager, variables::kChallengeScreen); }
REPLACE(0x481D50, 0, Resources_Load_ChallengeScreen, ecx)
bool Resources_Load_Credits(ResourceManager* manager) { return FillVariables(manager, variables::kCredits); }
REPLACE(0x482060, 0, Resources_Load_Credits, ecx)
bool Resources_Load_GreenHouseGarden(ResourceManager* manager) { return FillVariables(manager, variables::kGreenHouseGarden); }
REPLACE(0x4824A0, 0, Resources_Load_GreenHouseGarden, ecx)
bool Resources_Load_GreenHouseOverlay(ResourceManager* manager) { return FillVariables(manager, variables::kGreenHouseOverlay); }
REPLACE(0x482560, 0, Resources_Load_GreenHouseOverlay, ecx)
bool Resources_Load_MushroomGarden(ResourceManager* manager) { return FillVariables(manager, variables::kMushroomGarden); }
REPLACE(0x482620, 0, Resources_Load_MushroomGarden, ecx)
bool Resources_Load_Store(ResourceManager* manager) { return FillVariables(manager, variables::kStore); }
REPLACE(0x4826E0, 0, Resources_Load_Store, ecx)
bool Resources_Load_TreeOfWisdom(ResourceManager* /* manager */) { return g_numbersOutdated = true; }  // nothing in it
REPLACE(0x482F50, 0, Resources_Load_TreeOfWisdom, ecx)
bool Resources_Load_ZombieFinalNote(ResourceManager* manager) { return FillVariables(manager, variables::kZombieFinalNote); }
REPLACE(0x482F60, 0, Resources_Load_ZombieFinalNote, ecx)
bool Resources_Load_ZombieNote(ResourceManager* manager) { return FillVariables(manager, variables::kZombieNote); }
REPLACE(0x483020, 0, Resources_Load_ZombieNote, ecx)
bool Resources_Load_ZombieNote1(ResourceManager* manager) { return FillVariables(manager, variables::kZombieNote1); }
REPLACE(0x4830E0, 0, Resources_Load_ZombieNote1, ecx)
bool Resources_Load_ZombieNote2(ResourceManager* manager) { return FillVariables(manager, variables::kZombieNote2); }
REPLACE(0x4831A0, 0, Resources_Load_ZombieNote2, ecx)
bool Resources_Load_ZombieNote3(ResourceManager* manager) { return FillVariables(manager, variables::kZombieNote3); }
REPLACE(0x483260, 0, Resources_Load_ZombieNote3, ecx)
bool Resources_Load_ZombieNote4(ResourceManager* manager) { return FillVariables(manager, variables::kZombieNote4); }
REPLACE(0x483320, 0, Resources_Load_ZombieNote4, ecx)
bool Resources_Load_ZombieNoteHelp(ResourceManager* manager) { return FillVariables(manager, variables::kZombieNoteHelp); }
REPLACE(0x4833E0, 0, Resources_Load_ZombieNoteHelp, ecx)
bool Resources_Load_Zombiquarium(ResourceManager* manager) { return FillVariables(manager, variables::kZombiquarium); }
REPLACE(0x4834A0, 0, Resources_Load_Zombiquarium, ecx)
bool Resources_Load_Init(ResourceManager* manager) { return FillVariables(manager, variables::kInit); }
REPLACE(0x483610, 0, Resources_Load_Init, ecx)
bool Resources_Load_LoaderBar(ResourceManager* manager) { return FillVariables(manager, variables::kLoaderBar); }
REPLACE(0x483780, 0, Resources_Load_LoaderBar, ecx)
bool Resources_Load_LoadingFonts(ResourceManager* manager) { return FillVariables(manager, variables::kLoadingFonts); }
REPLACE(0x483AA0, 0, Resources_Load_LoadingFonts, ecx)
bool Resources_Load_LoadingImages(ResourceManager* manager) { return FillVariables(manager, variables::kLoadingImages); }
REPLACE(0x484000, 0, Resources_Load_LoadingImages, ecx)
bool Resources_Load_LoadingSounds(ResourceManager* manager) { return FillVariables(manager, variables::kLoadingSounds); }
REPLACE(0x48BEC0, 0, Resources_Load_LoadingSounds, ecx)

// False for a name that is no group.
bool Resources_LoadGroupByName(ResourceManager* manager, const char* group) {
    static constexpr struct { std::string_view name; bool (*load)(ResourceManager*); } kGroups[] = {
        {"DelayLoad_Almanac", Resources_Load_Almanac},
        {"DelayLoad_AwardScreen", Resources_Load_AwardScreen},
        {"DelayLoad_Background1", Resources_Load_Background1},
        {"DelayLoad_Background2", Resources_Load_Background2},
        {"DelayLoad_Background3", Resources_Load_Background3},
        {"DelayLoad_Background4", Resources_Load_Background4},
        {"DelayLoad_Background5", Resources_Load_Background5},
        {"DelayLoad_Background6", Resources_Load_Background6},
        {"DelayLoad_BackgroundUnsodded", Resources_Load_BackgroundUnsodded},
        {"DelayLoad_ChallengeScreen", Resources_Load_ChallengeScreen},
        {"DelayLoad_Credits", Resources_Load_Credits},
        {"DelayLoad_GreenHouseGarden", Resources_Load_GreenHouseGarden},
        {"DelayLoad_GreenHouseOverlay", Resources_Load_GreenHouseOverlay},
        {"DelayLoad_MushroomGarden", Resources_Load_MushroomGarden},
        {"DelayLoad_Store", Resources_Load_Store},
        {"DelayLoad_TreeOfWisdom", Resources_Load_TreeOfWisdom},
        {"DelayLoad_Zombatar", Resources_Load_Zombatar},
        {"DelayLoad_ZombieFinalNote", Resources_Load_ZombieFinalNote},
        {"DelayLoad_ZombieNote", Resources_Load_ZombieNote},
        {"DelayLoad_ZombieNote1", Resources_Load_ZombieNote1},
        {"DelayLoad_ZombieNote2", Resources_Load_ZombieNote2},
        {"DelayLoad_ZombieNote3", Resources_Load_ZombieNote3},
        {"DelayLoad_ZombieNote4", Resources_Load_ZombieNote4},
        {"DelayLoad_ZombieNoteHelp", Resources_Load_ZombieNoteHelp},
        {"DelayLoad_Zombiquarium", Resources_Load_Zombiquarium},
        {"Init", Resources_Load_Init},
        {"LoaderBar", Resources_Load_LoaderBar},
        {"LoadingFonts", Resources_Load_LoadingFonts},
        {"LoadingImages", Resources_Load_LoadingImages},
        {"LoadingSounds", Resources_Load_LoadingSounds},
    };
    for (const auto& one : kGroups) if (one.name == group) return one.load(manager);
    return false;
}
REPLACE(0x47C7D0, 0, Resources_LoadGroupByName, s0, s1)
}  // namespace definitions
}  // namespace pvzre
