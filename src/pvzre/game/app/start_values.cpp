// What the game's own tables and times hold before anything runs: the original fills them one by one, from the same list that builds its global objects.
#include "framework/containers/container_functions.h"
#include "framework/misc/file_libraries.h"
#include "game/app/start_values.h"
#include "game/screens/face_screen.h"
#include "game_data.h"

namespace pvzre {
namespace {
constexpr int kOpaque = 255;

// The introduction of a level, in thousandths of a second. Most times follow from the one before (re/intro.md).
void SetTimesOfIntro() {
    constexpr int kStep = 250, kWay = 1500, kSods = 2000, kGraves = 1000, kReady = 1830, kFogBefore = 50;
    constexpr int kLongStep = 500, kLongFade = 1000;
    const int inStreet = g_introPause + kLongStep;
    const auto set = [](std::uint32_t place, int time) { GameVariable<int>(place) = time; };

    g_introNeighbourTalks = g_introNeighbourComes + 750;
    set(0x73209C, g_introNeighbourTalks + 500);
    g_introNeighbourDone = g_introNeighbourTalks + 1250;

    g_introChoiceUp = g_introBankDown = inStreet;
    g_introChoice = g_introBankThere = inStreet + kStep;
    g_introChoiceDown = g_introBack = inStreet + 2 * kStep;
    g_introChoiceGone = g_introBankAside = inStreet + 3 * kStep;
    const int atLawn = g_introBack + kWay;
    g_introAtLawn = g_introBankPlaced = g_introSods = g_introGraves = g_introReady = g_introEnd = atLawn;
    g_introSodsDone = atLawn + kSods;
    g_introGravesDone = atLawn + kGraves;
    g_introReadyDone = atLawn + kReady;
    g_introFog = atLawn - kFogBefore;
    constexpr int kFirstMowerAfter = 300, kMowerAfterMower = 50;
    for (int row = 0; int& mower : g_introMowers) mower = atLawn + kFirstMowerAfter - kMowerAfterMower * row++;

    // Nobody reads these four.
    set(0x7320E8, atLawn + 500);
    set(0x7320EC, atLawn + 1250);
    set(0x7320F0, atLawn + 1750);
    set(0x7320F4, atLawn + 2500);

    // After a lost level.
    g_lostPicture = atLawn;
    g_lostShakes = atLawn + 1000;
    g_lostShakesDone = atLawn + 2000;
    g_lostPictureStays = g_introLostEnd = atLawn + 5000;

    // The opening of the song at the end.
    constexpr int kWave = 5900, kSlidesDone = 11890;
    set(0x732110, kWave);
    set(0x732114, kSlidesDone);
    set(0x732118, kSlidesDone - kLongFade);
    set(0x73211C, kSlidesDone);
    set(0x732120, kSlidesDone + 4 * kLongStep);
}

// Words in braces that change how a text goes on (app_texts.cpp). A colour of nothing and a font of nothing leave what was there.
struct TextMark { const char* name; void** font; Colour colour; int lineChange, flags; };
void SetTextMarks() {
    constexpr Colour kNight{40, 50, 90, kOpaque}, kBrown{143, 67, 27, kOpaque}, kPurple{136, 50, 170, kOpaque}, kBlue{11, 161, 219, kOpaque}, kRed{204, 36, 29, kOpaque}, kSame{0, 0, 0, 0};
    struct Mark { std::uint32_t name; Colour colour; int lineChange, flags; };
    constexpr Mark kMarks[] = {
        {0x6F1240, kNight, 0, 0}, {0x6F1238, kBrown, 0, 1}, {0x6F1230, kBrown, 0, 0}, {0x6F1224, kPurple, 0, 0}, {0x6F121C, kBlue, 0, 0}, {0x6F1214, kRed, 0, 0},
        {0x6F120C, kRed, 0, 2},   {0x6F1200, kBrown, 0, 2}, {0x6F11F4, kSame, -9, 0}, {0x6F11E4, kSame, -14, 0}, {0x6F11D8, kSame, 3, 0},  {0x6F11CC, kSame, 2, 0},
    };
    auto* mark = &GameVariable<TextMark>(0x72CB48);
    for (const Mark& from : kMarks) *mark++ = {&GameVariable<const char>(from.name), nullptr, from.colour, from.lineChange, from.flags};
}

// The colours of a zombie of one's own (re/almanac.md): twelve for the skin, eighteen bright ones, eighteen for hair.
constexpr ColourRGB kFaceColours[] = {
    {134, 147, 122}, {79, 135, 94}, {127, 135, 94}, {120, 130, 50}, {156, 163, 105}, {96, 151, 11},
    {147, 184, 77}, {82, 143, 54}, {121, 168, 99}, {65, 156, 74}, {107, 178, 114}, {104, 121, 90},
    {151, 33, 33}, {199, 53, 53}, {220, 112, 47}, {251, 251, 172}, {240, 210, 87}, {165, 126, 65},
    {106, 72, 32}, {72, 35, 5}, {50, 56, 61}, {0, 0, 10}, {197, 239, 239}, {63, 109, 242},
    {13, 202, 151}, {158, 183, 19}, {30, 210, 64}, {225, 65, 230}, {128, 47, 204}, {255, 255, 255},
    {238, 19, 24}, {247, 89, 215}, {239, 198, 253}, {160, 56, 241}, {86, 74, 241}, {74, 160, 241},
    {199, 244, 251}, {49, 238, 237}, {16, 194, 66}, {112, 192, 33}, {16, 145, 52}, {248, 247, 41},
    {227, 180, 20}, {241, 115, 25}, {248, 247, 175}, {103, 85, 54}, {159, 17, 20}, {255, 255, 255},
};
static_assert(std::size(kFaceColours) == kPlainColour + 1);
}  // namespace

void SetStartValues() {
    SetTimesOfIntro();
    SetTextMarks();
    for (int i = 0; const ColourRGB& colour : kFaceColours) FaceColour(i++) = {colour.red, colour.green, colour.blue, kOpaque};
    GameVariable<Colour>(0x7AABD8) = {128, 64, 192, kOpaque};  // of zombies that a plant has turned

    // Changed pictures, one map for each way to change them (game/effects/filter_colours.cpp).
    constexpr int kFilters = 3;
    for (containers::NumberMap& map : GameVariable<containers::NumberMap[kFilters]>(0x732640)) containers::GameNumberMap_ConstructAgain(&map);

    // Saved levels belong to one build: the number comes from the date and time at which the original was made, so that its files are ours too.
    constexpr std::uint32_t kDateAndTime = 0x6F8E6C;
    constexpr int kDateAndTimeLength = 19;
    GameVariable<std::uint32_t>(0x7327D0) = Zlib_Crc32(0, GameAddress(kDateAndTime), kDateAndTimeLength);
}
}  // namespace pvzre
