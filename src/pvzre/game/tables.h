#pragma once
// The original's own variables and property tables, at their addresses (re/tables.md). For the standalone program they become ours.
#include "game/records.h"

namespace pvzre {
struct ZombieRow { ZombieKind type; int animation; int points; int firstLevel; int firstWave; int weight; const char* name; };
struct PlantRow { PlantKind type; void* picture; int animation; int packet; int cost; int recharge; int shoots; int interval; const char* name; };
struct ShotRow { ShotKind type; int pictureRow; int damage; };
struct AllowedRow { ZombieKind type; int inLevel[50]; };
static_assert(sizeof(ZombieRow) == 28 && sizeof(PlantRow) == 36 && sizeof(AllowedRow) == 204);

inline App*& g_app = *reinterpret_cast<App**>(0x731C50);
inline App*& g_newRecordsApp = *reinterpret_cast<App**>(0x731CDC);  // the same application, as new records take it
inline ZombieRow (&g_zombieRows)[34] = *reinterpret_cast<ZombieRow (*)[34]>(0x723B18);
inline PlantRow (&g_plantRows)[53] = *reinterpret_cast<PlantRow (*)[53]>(0x726978);
inline ShotRow (&g_shotRows)[14] = *reinterpret_cast<ShotRow (*)[14]>(0x726888);
inline AllowedRow (&g_allowed)[34] = *reinterpret_cast<AllowedRow (*)[34]>(0x72AD80);

inline Effects*& g_effects = *reinterpret_cast<Effects**>(0x731C48);
inline bool (&g_zombiesMet)[34] = *reinterpret_cast<bool (*)[34]>(0x72EB18);  // kinds that fell since the start: the almanac knows them

struct PotPlace { int x, y, column, row; };
inline PotPlace (&g_greenhousePots)[32] = *reinterpret_cast<PotPlace (*)[32]>(0x725120);
inline PotPlace (&g_mushroomPots)[8] = *reinterpret_cast<PotPlace (*)[8]>(0x725320);
inline int& g_soundChocolate = *reinterpret_cast<int*>(0x72F7FC);
inline PotPlace (&g_aquariumPots)[8] = *reinterpret_cast<PotPlace (*)[8]>(0x7253A0);

// The global random numbers: 624 words and the place of the next.
inline std::uint32_t (&g_randomState)[625] = *reinterpret_cast<std::uint32_t (*)[625]>(0x7E2E00);

// Pictures that take another's place when a plant is worn: 1 below two thirds of its health, 2 below one third.
inline void*& g_pictureWallNutWorn1 = *reinterpret_cast<void**>(0x72ED24);
inline void*& g_pictureChooser = *reinterpret_cast<void**>(0x72EF38);
inline void*& g_pictureLawnDay = *reinterpret_cast<void**>(0x72F3FC);
inline void*& g_pictureLawnNight = *reinterpret_cast<void**>(0x72F874);
inline void*& g_pictureLawnPool = *reinterpret_cast<void**>(0x72EB68);
inline void*& g_pictureLawnFog = *reinterpret_cast<void**>(0x72F0B8);
inline void*& g_pictureLawnRoof = *reinterpret_cast<void**>(0x72F2FC);
inline void*& g_pictureLawnBoss = *reinterpret_cast<void**>(0x72F234);
inline void*& g_pictureLawnMushrooms = *reinterpret_cast<void**>(0x72F0EC);
inline void*& g_pictureLawnGreenhouse = *reinterpret_cast<void**>(0x72F854);
inline void*& g_pictureLawnAquarium = *reinterpret_cast<void**>(0x72EF44);
inline void*& g_pictureBareEarth = *reinterpret_cast<void**>(0x72ED8C);
inline void*& g_pictureGrassOneRow = *reinterpret_cast<void**>(0x72F5DC);
inline void*& g_pictureGrassThreeRows = *reinterpret_cast<void**>(0x72EC9C);
inline void*& g_pictureNightGrave = *reinterpret_cast<void**>(0x72F070);
inline void*& g_pictureLargeMoneyBag = *reinterpret_cast<void**>(0x72F360);
inline void*& g_pictureLargeTrophy = *reinterpret_cast<void**>(0x72EB4C);
inline void*& g_pictureFog = *reinterpret_cast<void**>(0x72F020);
inline void*& g_pictureFogPlain = *reinterpret_cast<void**>(0x72F0B4);
inline void*& g_pictureShovelBank = *reinterpret_cast<void**>(0x72EB7C);
inline void*& g_pictureWaterSide = *reinterpret_cast<void**>(0x72EC3C);
inline void*& g_pictureWaterMiddle = *reinterpret_cast<void**>(0x72F828);
inline void*& g_pictureGreenhouseLight = *reinterpret_cast<void**>(0x72F8E4);
inline void*& g_pictureMoneyBank = *reinterpret_cast<void**>(0x72F70C);
inline void*& g_picturePrizeGlow = *reinterpret_cast<void**>(0x72EEA0);
inline void*& g_pictureCoinGlow = *reinterpret_cast<void**>(0x72F884);
inline void*& g_pictureSilverCoin = *reinterpret_cast<void**>(0x72ED28);
inline void*& g_pictureGoldCoin = *reinterpret_cast<void**>(0x72F5C8);
inline void*& g_picturePresentOpen = *reinterpret_cast<void**>(0x72F240);
inline void*& g_pictureLargeShovel = *reinterpret_cast<void**>(0x72EDC0);
inline void*& g_pictureSunBank = *reinterpret_cast<void**>(0x72F43C);
inline void*& g_pictureBeltBack = *reinterpret_cast<void**>(0x72F214);
inline void*& g_pictureBelt = *reinterpret_cast<void**>(0x72EE40);
inline void*& g_pictureSlotMachine = *reinterpret_cast<void**>(0x72F4F4);
inline void*& g_fontMoney = *reinterpret_cast<void**>(0x72EDE4);
inline void*& g_pictureBrain = *reinterpret_cast<void**>(0x72F4E4);
inline void*& g_pictureGraves = *reinterpret_cast<void**>(0x72EC24);
inline void*& g_pictureGraveEarth = *reinterpret_cast<void**>(0x72F1D4);
inline void*& g_pictureCrater = *reinterpret_cast<void**>(0x72F894);
inline void*& g_pictureCraterPoolNight = *reinterpret_cast<void**>(0x72F1F8);
inline void*& g_pictureCraterPool = *reinterpret_cast<void**>(0x72F578);
inline void*& g_pictureCraterRoofLeft = *reinterpret_cast<void**>(0x72F3EC);
inline void*& g_pictureCraterRoof = *reinterpret_cast<void**>(0x72F888);
inline void*& g_pictureCraterFading = *reinterpret_cast<void**>(0x72EBFC);
inline void*& g_pictureShadowNight = *reinterpret_cast<void**>(0x72EDB0);
inline void*& g_pictureShadow = *reinterpret_cast<void**>(0x72F574);
inline void*& g_pictureIce = *reinterpret_cast<void**>(0x72F3A0);
inline void*& g_pictureIceEnd = *reinterpret_cast<void**>(0x72F68C);
inline void** const g_pictureDoorways[4] = {reinterpret_cast<void**>(0x72F0AC), reinterpret_cast<void**>(0x72ED54), reinterpret_cast<void**>(0x72F7D8), reinterpret_cast<void**>(0x72F5EC)};  // the room behind the door, by scene
inline void** const g_pictureHouseDoors[6] = {reinterpret_cast<void**>(0x72EC60), reinterpret_cast<void**>(0x72F3C4), reinterpret_cast<void**>(0x72EF58), reinterpret_cast<void**>(0x72EBE4), reinterpret_cast<void**>(0x72EF00), reinterpret_cast<void**>(0x72EB84)};
inline void*& g_pictureWallNutWorn2 = *reinterpret_cast<void**>(0x72F078);
inline void*& g_pictureTallNutWorn1 = *reinterpret_cast<void**>(0x72EBC0);
inline void*& g_pictureTallNutWorn2 = *reinterpret_cast<void**>(0x72F414);
inline void*& g_pictureGarlicWorn1 = *reinterpret_cast<void**>(0x72EFA0);
inline void*& g_pictureGarlicWorn2 = *reinterpret_cast<void**>(0x72EE1C);
inline void*& g_pictureCob = *reinterpret_cast<void**>(0x72F210);
// What a magnet pulls off, as it lies on the plant.
inline void*& g_pictureBucket = *reinterpret_cast<void**>(0x72EE2C);
inline void*& g_pictureScreenDoor = *reinterpret_cast<void**>(0x72EE0C);
inline void*& g_pictureLadder = *reinterpret_cast<void**>(0x72F174);
inline void*& g_picturePogoStick = *reinterpret_cast<void**>(0x72F558);
inline void*& g_pictureMusicBox = *reinterpret_cast<void**>(0x72F194);
inline void*& g_picturePickaxe = *reinterpret_cast<void**>(0x72EE78);
inline Colour& g_colourPlain = *reinterpret_cast<Colour*>(0x7AACA8);  // what a part is drawn with that has no colour of its own
inline void*& g_picturePumpkinWorn1 = *reinterpret_cast<void**>(0x72F6D4);
inline void*& g_picturePumpkinWorn2 = *reinterpret_cast<void**>(0x72F5A4);

// Sounds, as the program numbers them once they are loaded.
inline int& g_soundThrow = *reinterpret_cast<int*>(0x72F290);
inline int& g_soundBlover = *reinterpret_cast<int*>(0x72F648);
inline int& g_soundIntoWater = *reinterpret_cast<int*>(0x72F820);
inline int& g_soundDoom = *reinterpret_cast<int*>(0x72F51C);
inline int& g_soundLantern = *reinterpret_cast<int*>(0x72F188);
inline int& g_soundMine = *reinterpret_cast<int*>(0x72ED10);
inline int& g_soundNutBlast = *reinterpret_cast<int*>(0x72F6EC);
inline int& g_soundBuzzer = *reinterpret_cast<int*>(0x72F8F0);

struct SoundKind { int kind; float pitchRange; int samples[10]; int flags; };
static_assert(sizeof(SoundKind) == 0x34);
inline SoundKind*& g_soundKinds = *reinterpret_cast<SoundKind**>(0x731C90);

inline int& g_soundBoing = *reinterpret_cast<int*>(0x72EC6C);
inline int& g_soundDiamond = *reinterpret_cast<int*>(0x72F2E0);
inline int& g_soundPacketTaken = *reinterpret_cast<int*>(0x72F484);
inline int& g_soundTap2 = *reinterpret_cast<int*>(0x72F54C);
inline int& g_soundShovel = *reinterpret_cast<int*>(0x72F7F8);
inline Colour& g_white = *reinterpret_cast<Colour*>(0x7AACA8);
inline int& g_soundFirstWave = *reinterpret_cast<int*>(0x72F0CC);
inline int& g_soundSiren = *reinterpret_cast<int*>(0x72F598);
inline int& g_soundLastWave = *reinterpret_cast<int*>(0x72F160);
inline int& g_soundGulp = *reinterpret_cast<int*>(0x72F3C0);
inline int& g_soundBonk = *reinterpret_cast<int*>(0x72F5C4);
inline int& g_soundTap = *reinterpret_cast<int*>(0x72F65C);
// The plants of the three pictures to be planted, by row and column; -1: any.
using LawnPicture = PlantKind[6][9];
inline const LawnPicture& g_lawnPicture2 = *reinterpret_cast<const LawnPicture*>(0x72AA30);
inline const LawnPicture& g_lawnPicture3 = *reinterpret_cast<const LawnPicture*>(0x72AB08);
inline const LawnPicture& g_lawnPicture1 = *reinterpret_cast<const LawnPicture*>(0x72ABE0);
inline void*& g_pictureBowlingLine = *reinterpret_cast<void**>(0x72EEBC);
inline void*& g_pictureRain = *reinterpret_cast<void**>(0x72F01C);
inline void*& g_pictureNeeds = *reinterpret_cast<void**>(0x72F05C);
inline void*& g_pictureWaterDrop = *reinterpret_cast<void**>(0x72F5A0);
inline void*& g_pictureTurnRing = *reinterpret_cast<void**>(0x72F710);
inline void*& g_picturePlantSpeech = *reinterpret_cast<void**>(0x72F7F4);
inline void*& g_pictureWateredPot = *reinterpret_cast<void**>(0x72F220);
inline int& g_soundSlotMachine = *reinterpret_cast<int*>(0x72EE20);
inline int& g_soundTapGlass = *reinterpret_cast<int*>(0x72EF28);
inline int& g_soundSprout = *reinterpret_cast<int*>(0x72F274);
inline int& g_soundBigWave = *reinterpret_cast<int*>(0x72EFD4);
inline const char* const g_textVasesEndless = reinterpret_cast<const char*>(0x6EBDA0);
inline const char* const g_textVasesDone = reinterpret_cast<const char*>(0x6EBDBC);
inline const char* const g_textPuzzleEndless = reinterpret_cast<const char*>(0x6EBDD0);
inline const char* const g_textMoreZombies = reinterpret_cast<const char*>(0x6EBDE8);
inline const char* const g_textNumberMark = reinterpret_cast<const char*>(0x6EBD94);
inline const char* const g_textClickSun = reinterpret_cast<const char*>(0x6EBE00);
inline const char* const g_textSunAdds = reinterpret_cast<const char*>(0x6EDC7C);
inline const char* const g_textMoreFlowers = reinterpret_cast<const char*>(0x6EC7B4);
inline const char* const g_textBigWave = reinterpret_cast<const char*>(0x6EC64C);
inline int& g_soundMowerSinks = *reinterpret_cast<int*>(0x72F0C8);
inline const char* const g_partMowerNormal = reinterpret_cast<const char*>(0x6F20DC);
inline const char* const g_partMowerLand = reinterpret_cast<const char*>(0x6F20E8);
inline const char* const g_partMowerWater = reinterpret_cast<const char*>(0x6F20F4);
inline const char* const g_partMowerSucksWater = reinterpret_cast<const char*>(0x6F2100);
inline const char* const g_partMowerSucks = reinterpret_cast<const char*>(0x6F210C);
inline const char* const g_partMowerTricked = reinterpret_cast<const char*>(0x6F211C);
inline int& g_soundLevelOver = *reinterpret_cast<int*>(0x72F170);
inline int& g_soundPause = *reinterpret_cast<int*>(0x72EB44);
inline int& g_soundBowling = *reinterpret_cast<int*>(0x72F7B8);
inline int& g_soundGraveButton = *reinterpret_cast<int*>(0x72F258);
inline const char* const g_textWaterPlant = reinterpret_cast<const char*>(0x6EC578);  // the garden's lesson
inline int& g_soundMowerPays = *reinterpret_cast<int*>(0x72F3D0);
inline const int* const g_wavesOfLevel = reinterpret_cast<const int*>(0x72ACB8);  // adventure, 50 levels
inline const char* const g_partFlameEnds = reinterpret_cast<const char*>(0x6ECC50);
inline const char* const g_partFlame = reinterpret_cast<const char*>(0x6ECC44);
// Pictures of the board, its coins and its bank.
inline void*& g_pictureTrophy = *reinterpret_cast<void**>(0x72EB78);
inline void*& g_pictureWateringCan = *reinterpret_cast<void**>(0x72ECD8);
inline void*& g_picturePackets = *reinterpret_cast<void**>(0x72EE64);
inline void*& g_pictureFlowerTrophy = *reinterpret_cast<void**>(0x72EF4C);
inline void*& g_pictureChocolate = *reinterpret_cast<void**>(0x72F060);
inline void*& g_pictureTaco = *reinterpret_cast<void**>(0x72F0C0);
inline void*& g_pictureSmallNote = *reinterpret_cast<void**>(0x72F340);
inline void*& g_pictureMoneyBag = *reinterpret_cast<void**>(0x72F424);
inline void*& g_pictureAlmanac = *reinterpret_cast<void**>(0x72F5E0);
inline void*& g_pictureShovel = *reinterpret_cast<void**>(0x72F5E8);
inline void*& g_pictureCarKeys = *reinterpret_cast<void**>(0x72F5F0);
inline void*& g_pictureBank = *reinterpret_cast<void**>(0x72F618);
inline void*& g_picturePresent = *reinterpret_cast<void**>(0x72F71C);
inline void*& g_pictureVase = *reinterpret_cast<void**>(0x72F810);
// Keys of texts shown when something is picked up.
inline const char* const g_textFullGarden = reinterpret_cast<const char*>(0x6EDC10);
inline const char* const g_textFoundPlant = reinterpret_cast<const char*>(0x6EDC2C);
inline const char* const g_textFoundChocolate = reinterpret_cast<const char*>(0x6EDC44);
inline const char* const g_textFirstMoney = reinterpret_cast<const char*>(0x6EDC60);
inline const char* const g_textMoreGames = reinterpret_cast<const char*>(0x6EDBC4);
inline const char* const g_textMorePuzzles = reinterpret_cast<const char*>(0x6EDBDC);
inline const char* const g_textMoreSurvival = reinterpret_cast<const char*>(0x6EDBF4);

// The program, its screens and its sound.
struct ModeRow { Mode mode; int picture, page, row, column; const char* name; };  // page 0 survival, 1 mini-games, 2 hidden, 3 puzzles
inline ModeRow (&g_modeRows)[72] = *reinterpret_cast<ModeRow (*)[72]>(0x72A370);
inline int& g_animationCount = *reinterpret_cast<int*>(0x731C74);
inline void*& g_animationFiles = *reinterpret_cast<void**>(0x731C80);     // one per kind: name of the file, flags
inline int& g_animationFileCount = *reinterpret_cast<int*>(0x731C7C);
inline char*& g_particleData = *reinterpret_cast<char**>(0x731C9C);           // by kind, 8 bytes each
inline const void* const g_animationLayout = reinterpret_cast<const void*>(0x72687C);
inline AnimationData*& g_animationData = *reinterpret_cast<AnimationData**>(0x731C78);  // by kind, 16 bytes each
inline void*& g_scorePlayer = *reinterpret_cast<void**>(0x731D84);  // the library for music, a table of its functions
inline int& g_soundKindCount = *reinterpret_cast<int*>(0x731C94);
inline int& g_lostAt = *reinterpret_cast<int*>(0x73210C);  // when the intro of a lost level is over
inline int& g_soundTap3 = *reinterpret_cast<int*>(0x72F0E8);  // a button
inline int& g_soundLost = *reinterpret_cast<int*>(0x72EDD0);
inline int& g_soundTypedGroans = *reinterpret_cast<int*>(0x72F2F0);
inline int (&g_colourOfLost)[4] = *reinterpret_cast<int (*)[4]>(0x7AACB8);  // of the letters when a level is lost
struct AchievementRow { const char* serviceName; int name, description; };
inline AchievementRow (&g_achievementRows)[20] = *reinterpret_cast<AchievementRow (*)[20]>(0x7290D8);
inline void*& g_fontMessage = *reinterpret_cast<void**>(0x72F2EC);
inline void*& g_fontMessageBig = *reinterpret_cast<void**>(0x72EF94);
inline const char* const g_argumentTod = reinterpret_cast<const char*>(0x6F14AC);
inline const char* const g_nameOfLevelFile = reinterpret_cast<const char*>(0x6F1B98);
inline const char* const g_textWarning = reinterpret_cast<const char*>(0x6F22A4);
inline const char* const g_textChooseAgain = reinterpret_cast<const char*>(0x6F8F50);
inline const char* const g_textYes = reinterpret_cast<const char*>(0x6EEB98);
// Times of the introduction, in its thousandths of a second; set when the program starts (re/intro.md).
inline int& g_introPause = *reinterpret_cast<int*>(0x72CAB8);
inline int& g_introChoice = *reinterpret_cast<int*>(0x7320A8);     // the choice of plants is there, and the clock stands
inline int& g_introEnd = *reinterpret_cast<int*>(0x7320F8);
inline int& g_introLostEnd = *reinterpret_cast<int*>(0x73210C);
// The course of the introduction in thousandths of a second (re/intro.md); the neighbour's time comes in front of most of them.
inline int& g_introNeighbourComes = *reinterpret_cast<int*>(0x72CABC);  // only when he has something to say
inline int& g_introNeighbourTalks = *reinterpret_cast<int*>(0x732098);  // his first line
inline int& g_introNeighbourDone = *reinterpret_cast<int*>(0x7320A0);  // 1,500 more than what he adds
inline int& g_introChoiceUp = *reinterpret_cast<int*>(0x7320A4);  // the choice of plants begins to come
inline int& g_introChoiceDown = *reinterpret_cast<int*>(0x7320AC);  // and to go
inline int& g_introChoiceGone = *reinterpret_cast<int*>(0x7320B0);
inline int& g_introBankDown = *reinterpret_cast<int*>(0x7320B4);  // the bank begins to come, without a choice later
inline int& g_introBankThere = *reinterpret_cast<int*>(0x7320B8);
inline int& g_introBack = *reinterpret_cast<int*>(0x7320BC);  // the view begins to go back to the lawn
inline int& g_introAtLawn = *reinterpret_cast<int*>(0x7320C0);
inline int& g_introBankAside = *reinterpret_cast<int*>(0x7320C4);  // the bank moves to its place
inline int& g_introBankPlaced = *reinterpret_cast<int*>(0x7320C8);
inline int& g_introSods = *reinterpret_cast<int*>(0x7320CC);  // new grass is rolled out
inline int& g_introSodsDone = *reinterpret_cast<int*>(0x7320D0);
inline int& g_introGraves = *reinterpret_cast<int*>(0x7320D4);  // graves rise
inline int& g_introGravesDone = *reinterpret_cast<int*>(0x7320D8);
inline int& g_introReady = *reinterpret_cast<int*>(0x7320DC);  // the starting words
inline int& g_introReadyDone = *reinterpret_cast<int*>(0x7320E0);
inline int& g_introFog = *reinterpret_cast<int*>(0x7320E4);  // the fog rolls in
inline bool& g_moreFlowersAsked = *reinterpret_cast<bool*>(0x731C38);  // the lesson of levels 3 to 7, once
inline int (&g_introMowers)[6] = *reinterpret_cast<int (*)[6]>(0x732124);    // by row
inline int& g_lostViewDone = *reinterpret_cast<int*>(0x72CAC0);  // after a lost level: the view has reached the house
inline int& g_lostPicture = *reinterpret_cast<int*>(0x7320FC);  // the large letters come
inline int& g_lostShakes = *reinterpret_cast<int*>(0x732100);
inline int& g_lostShakesDone = *reinterpret_cast<int*>(0x732104);
inline int& g_lostPictureStays = *reinterpret_cast<int*>(0x732108);
// What the neighbour does while he talks, by words in his lines (re/intro.md), and the texts of his shop, the choice of plants and the achievements.
inline const char* const g_wordHolds = reinterpret_cast<const char*>(0x6F1764);
inline const char* const g_wordQuiet = reinterpret_cast<const char*>(0x6F1770);
inline const char* const g_wordShort = reinterpret_cast<const char*>(0x6F1790);
inline const char* const g_wordScream = reinterpret_cast<const char*>(0x6F17A0);
inline const char* const g_wordShake = reinterpret_cast<const char*>(0x6F17AC);
inline const char* const g_wordScreamLow = reinterpret_cast<const char*>(0x6F17D0);
inline const char* const g_wordShowsNut = reinterpret_cast<const char*>(0x6F17EC);
inline const char* const g_wordShowsHammer = reinterpret_cast<const char*>(0x6F17FC);
inline const char* const g_wordShowsFertiliser = reinterpret_cast<const char*>(0x6F180C);
inline const char* const g_wordShowsTreeFood = reinterpret_cast<const char*>(0x6F1824);
inline const char* const g_wordShowsMoney = reinterpret_cast<const char*>(0x6F1838);
inline const char* const g_wordDelay = reinterpret_cast<const char*>(0x6EE438);
inline const char* const g_wordTime = reinterpret_cast<const char*>(0x6EE444);
inline const char* const g_wordEnds = reinterpret_cast<const char*>(0x6EE440);
inline const char* const g_partTalksHolding = reinterpret_cast<const char*>(0x6F177C);
inline const char* const g_partShakes = reinterpret_cast<const char*>(0x6F17B4);
inline const char* const g_partTalksShort = reinterpret_cast<const char*>(0x6F17C0);
inline const char* const g_partTalksMiddle = reinterpret_cast<const char*>(0x6F17DC);
inline const char* const g_partTalksLong = reinterpret_cast<const char*>(0x6F1848);
inline const char* const g_partBag = reinterpret_cast<const char*>(0x6F1820);
inline const char* const g_partHammerHits = reinterpret_cast<const char*>(0x6EE19C);
inline const char* const g_askTooDear = reinterpret_cast<const char*>(0x6F9604);
inline const char* const g_headingTooDear = reinterpret_cast<const char*>(0x6F961C);
inline const char* const g_askBuy = reinterpret_cast<const char*>(0x6F9630);
inline const char* const g_headingBuy = reinterpret_cast<const char*>(0x6F963C);
inline const char* const g_textNo = reinterpret_cast<const char*>(0x6EEB84);
inline const char* const g_textSlotsNow = reinterpret_cast<const char*>(0x6F9650);
inline const char* const g_headingSlotsNow = reinterpret_cast<const char*>(0x6F9670);
inline const char* const g_askVisitTree = reinterpret_cast<const char*>(0x6F9680);
inline const char* const g_headingVisitTree = reinterpret_cast<const char*>(0x6F9694);
inline const char* const g_fileMainMusic = reinterpret_cast<const char*>(0x6F2138);
inline const char* const g_textAchieved = reinterpret_cast<const char*>(0x6F19B4);
inline const char* const g_wordAchievement = reinterpret_cast<const char*>(0x6EB840);
inline int& g_soundAchievement = *reinterpret_cast<int*>(0x72F538);
inline bool& g_serviceRuns = *reinterpret_cast<bool*>(0x731C85);
inline void* (*&g_achievementService)() = *reinterpret_cast<void* (**)()>(0x6D5484);  // of Steam: keeps the achievements
inline const char* const g_textClickGoesOn = reinterpret_cast<const char*>(0x6F18C8);
inline const char* const g_tipNotNow = reinterpret_cast<const char*>(0x6F8E98);
inline const char* const g_tipFullOnly = reinterpret_cast<const char*>(0x6F90E0);
inline const char* const g_tipDaveWants = reinterpret_cast<const char*>(0x6F90F4);
inline const char* const g_tipSleeps = reinterpret_cast<const char*>(0x6F8EB4);
inline const char* const g_tipNotUseful = reinterpret_cast<const char*>(0x6F8EC8);
inline const char* const g_askFullChoice = reinterpret_cast<const char*>(0x6F9148);
// The main menu: parts of its movement, texts and pictures (re/screens_detail.md), named by what the button opens; the original's pictures are called otherwise.
inline const char* const g_menuAdventure = reinterpret_cast<const char*>(0x6EEAD8);
inline const char* const g_menuStart = reinterpret_cast<const char*>(0x6EEAF8);
inline const char* const g_menuGames = reinterpret_cast<const char*>(0x6EE96C);
inline const char* const g_menuPuzzles = reinterpret_cast<const char*>(0x6EE98C);
inline const char* const g_menuSurvival = reinterpret_cast<const char*>(0x6EE9B0);
inline const char* const g_menuPrefixAdventure = reinterpret_cast<const char*>(0x6EE9D0);
inline const char* const g_menuPrefixStart = reinterpret_cast<const char*>(0x6EE9EC);
inline const char* const g_menuShadow = reinterpret_cast<const char*>(0x6EE958);
inline const char* const g_menuRight = reinterpret_cast<const char*>(0x6EE934);
inline const char* const g_menuLeft = reinterpret_cast<const char*>(0x6EEA68);
inline const char* const g_menuSignPlayer = reinterpret_cast<const char*>(0x6EEB6C);
inline const char* const g_menuSignMaker = reinterpret_cast<const char*>(0x6EEB78);
inline const char* const g_partSignFalls = reinterpret_cast<const char*>(0x6EE908);
inline const char* const g_partGrass = reinterpret_cast<const char*>(0x6EE94C);
inline const char* const g_partRock = reinterpret_cast<const char*>(0x6EEBD8);
inline const char* const g_textLoading = reinterpret_cast<const char*>(0x6EEA0C);
inline const char* const g_tipGold = reinterpret_cast<const char*>(0x6EEAA0);
inline const char* const g_tipGoldMany = reinterpret_cast<const char*>(0x6EEA80);
inline const char* const g_tipSilver = reinterpret_cast<const char*>(0x6EEABC);
inline const char* const g_askReplay = reinterpret_cast<const char*>(0x6EEBAC);
inline const char* const g_headingReplay = reinterpret_cast<const char*>(0x6EEBC0);
inline const char* const g_textAdventureDone = reinterpret_cast<const char*>(0x6EEB34);
inline const char* const g_headingAdventureDone = reinterpret_cast<const char*>(0x6EEB50);
inline const char* const g_headingLocked = reinterpret_cast<const char*>(0x6EEBFC);
inline const char* const g_textPuzzlesLocked = reinterpret_cast<const char*>(0x6EEC0C);
inline const char* const g_textGamesLocked = reinterpret_cast<const char*>(0x6EEBE0);
inline const char* const g_textSurvivalLocked = reinterpret_cast<const char*>(0x6EEC24);
inline void*& g_menuGamesLit = *reinterpret_cast<void**>(0x72F284);
inline void*& g_menuPuzzlesLit = *reinterpret_cast<void**>(0x72EBE0);
inline void*& g_menuSurvivalLit = *reinterpret_cast<void**>(0x72ED90);
inline void*& g_menuAlmanacShadow = *reinterpret_cast<void**>(0x72F75C);
inline void*& g_menuKeyShadow = *reinterpret_cast<void**>(0x72EE98);
inline void*& g_menuStartPicture = *reinterpret_cast<void**>(0x72F8C0);
inline void*& g_menuStartLit = *reinterpret_cast<void**>(0x72EF64);
inline void*& g_menuAdventurePicture = *reinterpret_cast<void**>(0x72F814);
inline void*& g_menuAdventureLit = *reinterpret_cast<void**>(0x72F744);
inline void*& g_menuSignPlayerDown = *reinterpret_cast<void**>(0x72F348);
inline void*& g_menuSignMakerDown = *reinterpret_cast<void**>(0x72EFCC);
inline int& g_soundLaugh = *reinterpret_cast<int*>(0x72ECE8);
inline bool& g_developer = *reinterpret_cast<bool*>(0x731C39);
inline int& g_secondAdventureLevel = *reinterpret_cast<int*>(0x723D38);
struct MenuFlower { float x, y; };
inline MenuFlower (&g_menuFlowers)[3] = *reinterpret_cast<MenuFlower (*)[3]>(0x6EB1A8);
inline int& g_bankStartX = *reinterpret_cast<int*>(0x731C3C);  // where the bank stands before the level begins
inline int& g_soundReady = *reinterpret_cast<int*>(0x72ECC8);
inline int& g_soundBossTakesNeighbour = *reinterpret_cast<int*>(0x72F0D8);
inline const char* const g_partDaveUp = reinterpret_cast<const char*>(0x6EE390);
inline const char* const g_partDaveTaken = reinterpret_cast<const char*>(0x6EE3C8);
inline const char* const g_partLostStays = reinterpret_cast<const char*>(0x6EC640);
inline const char* const g_partLostComes = reinterpret_cast<const char*>(0x6EE3A0);
inline const char* const g_trackWholeScreen = reinterpret_cast<const char*>(0x6EC634);
inline const char* const g_textHouse = reinterpret_cast<const char*>(0x6EE350);
inline const char* const g_textBackyard = reinterpret_cast<const char*>(0x6EE360);
inline const char* const g_textRoof = reinterpret_cast<const char*>(0x6EE374);
inline const char* const g_wordThePlayer = reinterpret_cast<const char*>(0x6EE384);
inline const char* const g_askSlot = reinterpret_cast<const char*>(0x6EE3DC);
inline const char* const g_wordSlots = reinterpret_cast<const char*>(0x6EE3D4);
inline const char* const g_textNothing = reinterpret_cast<const char*>(0x6EB2E8);
inline const char* const g_textFlags = reinterpret_cast<const char*>(0x6EC5B8);
inline const char* const g_textOneFlag = reinterpret_cast<const char*>(0x6EC5C8);
inline const char* const g_textSurvivalLost = reinterpret_cast<const char*>(0x6EE3AC);
inline const char* const g_wordFlags = reinterpret_cast<const char*>(0x6EC5D4);
inline const char* const g_textToMenu = reinterpret_cast<const char*>(0x6EB7AC);
inline const char* const g_textGoOn = reinterpret_cast<const char*>(0x6EE3F4);
inline const char* const g_askAdvertPaused = reinterpret_cast<const char*>(0x6EE40C);
inline const char* const g_headingAdvertPaused = reinterpret_cast<const char*>(0x6EE420);
inline const char* const g_groupOfRing = reinterpret_cast<const char*>(0x6EE33C);
// The neighbour: his parts and tracks, and the words in braces of his lines.
inline const char* const g_trackDaveMouth = reinterpret_cast<const char*>(0x6F1758);
inline const char* const g_partDaveHolds = reinterpret_cast<const char*>(0x6F172C);
inline const char* const g_partDaveStands = reinterpret_cast<const char*>(0x6EDFD8);
inline const char* const g_partDaveEnters = reinterpret_cast<const char*>(0x6F1740);
inline const char* const g_partDaveLeaves = reinterpret_cast<const char*>(0x6F174C);
inline const char* const g_trackDaveHand = reinterpret_cast<const char*>(0x6EE44C);
inline const char* const g_trackDaveHead = reinterpret_cast<const char*>(0x6F18A4);
inline const char* const g_trackDaveEyes = reinterpret_cast<const char*>(0x6F18B0);
inline const char* const g_partBlink = reinterpret_cast<const char*>(0x6EDFCC);
inline const char* const g_lineName = reinterpret_cast<const char*>(0x6F16F4);
inline const char* const g_wordPlayer = reinterpret_cast<const char*>(0x6F1704);
inline const char* const g_wordMoney = reinterpret_cast<const char*>(0x6F1714);
inline const char* const g_wordSlotPrice = reinterpret_cast<const char*>(0x6F171C);
inline const char* const g_wordMouthBigSmile = reinterpret_cast<const char*>(0x6F1858);
inline const char* const g_wordMouthSmallSmile = reinterpret_cast<const char*>(0x6F186C);
inline const char* const g_wordMouthBigRound = reinterpret_cast<const char*>(0x6F1880);
inline const char* const g_wordMouthSmallRound = reinterpret_cast<const char*>(0x6F1890);
inline const char* const g_patternLevel = reinterpret_cast<const char*>(0x6EDB48);
struct AchievementText { const char* name; const char* description; const char* serviceName; };
inline AchievementText (&g_achievementTexts)[20] = *reinterpret_cast<AchievementText (*)[20]>(0x7290D0);
inline const char* const g_titlePicture = reinterpret_cast<const char*>(0x6F157C);
inline const char* const g_patternNumber = reinterpret_cast<const char*>(0x6EDB50);
// An amount of money: the names of the sign and of the pattern in the table of texts, and the words in braces of the pattern.
inline const char* const g_nameCurrency = reinterpret_cast<const char*>(0x6F1908);
inline const char* const g_nameMoneyPattern = reinterpret_cast<const char*>(0x6F1930);
inline const char* const g_wordCurrency = reinterpret_cast<const char*>(0x6F191C);
inline const char* const g_wordAmount = reinterpret_cast<const char*>(0x6F1944);
inline const char* const g_wordCount = reinterpret_cast<const char*>(0x6F18DC);
inline void*& g_optionsPicture = *reinterpret_cast<void**>(0x72ED7C);
inline const char* const g_askUpgradeNeeds = reinterpret_cast<const char*>(0x6F8F60);
inline const char* const g_wordUpgrade = reinterpret_cast<const char*>(0x6F8F80);
inline const char* const g_wordUpgradeOf = reinterpret_cast<const char*>(0x6F8F90);
inline const char* const g_storeBackWord = reinterpret_cast<const char*>(0x6ED324);
inline const char* const g_askStoreHeading = reinterpret_cast<const char*>(0x6F9160);
inline const char* const g_askStoreHidden = reinterpret_cast<const char*>(0x6F96A8);
inline const char* const g_askOk = reinterpret_cast<const char*>(0x6EEB20);
inline const char* const g_noText = reinterpret_cast<const char*>(0x6EB2E8);
inline const char* const g_askFullHeading = reinterpret_cast<const char*>(0x6F96D0);
inline const char* const g_askFullWords = reinterpret_cast<const char*>(0x6F96C0);
inline const char* const g_askFullYes = reinterpret_cast<const char*>(0x6F9128);
inline const char* const g_askFullNo = reinterpret_cast<const char*>(0x6F9108);
inline int& g_soundAlmanacZombies = *reinterpret_cast<int*>(0x72F258);
inline const char* const g_nextLevelButton = reinterpret_cast<const char*>(0x6F96E0);
inline void*& g_mouthBigSmile = *reinterpret_cast<void**>(0x72F010);
inline void*& g_mouthSmallSmile = *reinterpret_cast<void**>(0x72F178);
inline void*& g_mouthBigRound = *reinterpret_cast<void**>(0x72EC14);
inline void*& g_mouthSmallRound = *reinterpret_cast<void**>(0x72EC98);
inline int& g_soundLidOpens = *reinterpret_cast<int*>(0x72EB70);
inline int& g_soundLidCloses = *reinterpret_cast<int*>(0x72EC10);
// Questions before a level starts, when something is missing among the plants chosen.
inline const char* const g_askPictureNeedsStar = reinterpret_cast<const char*>(0x6F8FA0);
inline const char* const g_askNeedPuffShroom = reinterpret_cast<const char*>(0x6F8FC4);
inline const char* const g_askNeedSunLevel11 = reinterpret_cast<const char*>(0x6F8FE8);
inline const char* const g_askNeedSun = reinterpret_cast<const char*>(0x6F900C);
inline const char* const g_askNeedLilyLevel21 = reinterpret_cast<const char*>(0x6F9028);
inline const char* const g_askNeedPoolPlant = reinterpret_cast<const char*>(0x6F9044);
inline const char* const g_askNeedPot = reinterpret_cast<const char*>(0x6F9060);
inline const char* const g_askPictureNeedsNut = reinterpret_cast<const char*>(0x6F907C);
inline const char* const g_askPictureNeedsThree = reinterpret_cast<const char*>(0x6F90A0);
inline const char* const g_askNeedAgainstFlying = reinterpret_cast<const char*>(0x6F90C0);

// A function out of a library's table, by its place in bytes.
template <class Result, class... Arguments> Result CallLibrary(void* table, int place, Arguments... arguments) {
    using Function = Result(__stdcall*)(Arguments...);
    return (*reinterpret_cast<Function*>(static_cast<char*>(table) + place))(arguments...);
}
// A function out of an object's table of virtual functions, by its place in bytes.
template <class Result, class... Arguments> Result CallVirtual(void* object, int place, Arguments... arguments) {
    using Function = Result(__thiscall*)(void*, Arguments...);
    return (*reinterpret_cast<Function**>(object))[place / 4](object, arguments...);
}
inline void PlaySample(App* app, int sound) { CallVirtual<void>(app, 0xD8, sound); }
}  // namespace pvzre
