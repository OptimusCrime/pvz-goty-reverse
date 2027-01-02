#pragma once
// The original's own variables and property tables, at their addresses (re/tables.md). For the standalone program they become ours.
#include "framework/tables/program_table.h"
#include "layout.h"
#include "game_data.h"
#include "game_text.h"
#include "game/records.h"
#include "system_call.h"

namespace pvzre {
struct Picture;
struct ZombieRow { ZombieKind type; int animation; int points; int firstLevel; int firstWave; int weight; const char* name; };
struct PlantRow { PlantKind type; void* picture; int animation; int packet; int cost; int recharge; int shoots; int interval; const char* name; };
struct ShotRow { ShotKind type; int pictureRow; int damage; };
struct AllowedRow { ZombieKind type; int inLevel[50]; };
static_assert(In32Bits(sizeof(ZombieRow) == 28 && sizeof(PlantRow) == 36 && sizeof(AllowedRow) == 204));

inline App*& g_app = GameVariable<App*>(0x731C50);
inline App*& g_newRecordsApp = GameVariable<App*>(0x731CDC);  // the same application, as new records take it
inline ZombieRow (&g_zombieRows)[34] = GameVariable<ZombieRow[34]>(0x723B18);
inline PlantRow (&g_plantRows)[53] = GameVariable<PlantRow[53]>(0x726978);
inline ShotRow (&g_shotRows)[14] = GameVariable<ShotRow[14]>(0x726888);
inline AllowedRow (&g_allowed)[34] = GameVariable<AllowedRow[34]>(0x72AD80);

inline Effects*& g_effects = GameVariable<Effects*>(0x731C48);
inline bool (&g_zombiesMet)[34] = GameVariable<bool[34]>(0x72EB18);  // kinds that fell since the start: the almanac knows them

struct PotPlace { int x, y, column, row; };
inline PotPlace (&g_greenhousePots)[32] = GameVariable<PotPlace[32]>(0x725120);
inline PotPlace (&g_mushroomPots)[8] = GameVariable<PotPlace[8]>(0x725320);
inline int& g_soundChocolate = GameVariable<int>(0x72F7FC);
inline PotPlace (&g_aquariumPots)[8] = GameVariable<PotPlace[8]>(0x7253A0);

// The global random numbers: 624 words and the place of the next.
inline std::uint32_t (&g_randomState)[625] = GameVariable<std::uint32_t[625]>(0x7E2E00);

// Pictures that take another's place when a plant is worn: 1 below two thirds of its health, 2 below one third.
inline void*& g_pictureWallNutWorn1 = GameVariable<void*>(0x72ED24);
inline void*& g_pictureChooser = GameVariable<void*>(0x72EF38);
inline void*& g_pictureLawnDay = GameVariable<void*>(0x72F3FC);
inline void*& g_pictureLawnNight = GameVariable<void*>(0x72F874);
inline void*& g_pictureLawnPool = GameVariable<void*>(0x72EB68);
inline void*& g_pictureLawnFog = GameVariable<void*>(0x72F0B8);
inline void*& g_pictureLawnRoof = GameVariable<void*>(0x72F2FC);
inline void*& g_pictureLawnBoss = GameVariable<void*>(0x72F234);
inline void*& g_pictureLawnMushrooms = GameVariable<void*>(0x72F0EC);
inline void*& g_pictureLawnGreenhouse = GameVariable<void*>(0x72F854);
inline void*& g_pictureLawnAquarium = GameVariable<void*>(0x72EF44);
inline void*& g_pictureBareEarth = GameVariable<void*>(0x72ED8C);
inline void*& g_pictureGrassOneRow = GameVariable<void*>(0x72F5DC);
inline void*& g_pictureGrassThreeRows = GameVariable<void*>(0x72EC9C);
inline void*& g_pictureNightGrave = GameVariable<void*>(0x72F070);
inline void*& g_pictureLargeMoneyBag = GameVariable<void*>(0x72F360);
inline void*& g_pictureLargeTrophy = GameVariable<void*>(0x72EB4C);
inline void*& g_pictureFog = GameVariable<void*>(0x72F020);
inline void*& g_pictureFogPlain = GameVariable<void*>(0x72F0B4);
inline void*& g_pictureShovelBank = GameVariable<void*>(0x72EB7C);
inline void*& g_pictureWaterSide = GameVariable<void*>(0x72EC3C);
inline void*& g_pictureWaterMiddle = GameVariable<void*>(0x72F828);
inline void*& g_pictureGreenhouseLight = GameVariable<void*>(0x72F8E4);
inline void*& g_pictureMoneyBank = GameVariable<void*>(0x72F70C);
inline void*& g_picturePrizeGlow = GameVariable<void*>(0x72EEA0);
inline void*& g_pictureCoinGlow = GameVariable<void*>(0x72F884);
inline void*& g_pictureSilverCoin = GameVariable<void*>(0x72ED28);
inline void*& g_pictureGoldCoin = GameVariable<void*>(0x72F5C8);
inline void*& g_picturePresentOpen = GameVariable<void*>(0x72F240);
inline void*& g_pictureLargeShovel = GameVariable<void*>(0x72EDC0);
inline void*& g_pictureSunBank = GameVariable<void*>(0x72F43C);
inline void*& g_pictureBeltBack = GameVariable<void*>(0x72F214);
inline void*& g_pictureBelt = GameVariable<void*>(0x72EE40);
inline void*& g_pictureSlotMachine = GameVariable<void*>(0x72F4F4);
inline void*& g_fontMoney = GameVariable<void*>(0x72EDE4);
inline void*& g_pictureBrain = GameVariable<void*>(0x72F4E4);
inline void*& g_pictureGraves = GameVariable<void*>(0x72EC24);
inline void*& g_pictureGraveEarth = GameVariable<void*>(0x72F1D4);
inline void*& g_pictureCrater = GameVariable<void*>(0x72F894);
inline void*& g_pictureCraterPoolNight = GameVariable<void*>(0x72F1F8);
inline void*& g_pictureCraterPool = GameVariable<void*>(0x72F578);
inline void*& g_pictureCraterRoofLeft = GameVariable<void*>(0x72F3EC);
inline void*& g_pictureCraterRoof = GameVariable<void*>(0x72F888);
inline void*& g_pictureCraterFading = GameVariable<void*>(0x72EBFC);
inline void*& g_pictureShadowNight = GameVariable<void*>(0x72EDB0);
inline void*& g_pictureShadow = GameVariable<void*>(0x72F574);
inline void*& g_pictureIce = GameVariable<void*>(0x72F3A0);
inline void*& g_pictureIceEnd = GameVariable<void*>(0x72F68C);
inline constexpr GamePlace<void*> g_pictureDoorways[4] = {0x72F0AC, 0x72ED54, 0x72F7D8, 0x72F5EC};  // the room behind the door, by scene
inline constexpr GamePlace<void*> g_pictureHouseDoors[6] = {0x72EC60, 0x72F3C4, 0x72EF58, 0x72EBE4, 0x72EF00, 0x72EB84};
inline void*& g_pictureWallNutWorn2 = GameVariable<void*>(0x72F078);
inline void*& g_pictureTallNutWorn1 = GameVariable<void*>(0x72EBC0);
inline void*& g_pictureTallNutWorn2 = GameVariable<void*>(0x72F414);
inline void*& g_pictureGarlicWorn1 = GameVariable<void*>(0x72EFA0);
inline void*& g_pictureGarlicWorn2 = GameVariable<void*>(0x72EE1C);
inline void*& g_pictureCob = GameVariable<void*>(0x72F210);
// What a magnet pulls off, as it lies on the plant.
inline void*& g_pictureBucket = GameVariable<void*>(0x72EE2C);
inline void*& g_pictureScreenDoor = GameVariable<void*>(0x72EE0C);
inline void*& g_pictureLadder = GameVariable<void*>(0x72F174);
inline void*& g_picturePogoStick = GameVariable<void*>(0x72F558);
inline void*& g_pictureMusicBox = GameVariable<void*>(0x72F194);
inline void*& g_picturePickaxe = GameVariable<void*>(0x72EE78);
inline Colour& g_colourPlain = GameVariable<Colour>(0x7AACA8);  // what a part is drawn with that has no colour of its own
inline void*& g_picturePumpkinWorn1 = GameVariable<void*>(0x72F6D4);
inline void*& g_picturePumpkinWorn2 = GameVariable<void*>(0x72F5A4);

// Sounds, as the program numbers them once they are loaded.
inline int& g_soundThrow = GameVariable<int>(0x72F290);
inline int& g_soundBlover = GameVariable<int>(0x72F648);
inline int& g_soundIntoWater = GameVariable<int>(0x72F820);
inline int& g_soundDoom = GameVariable<int>(0x72F51C);
inline int& g_soundLantern = GameVariable<int>(0x72F188);
inline int& g_soundMine = GameVariable<int>(0x72ED10);
inline int& g_soundNutBlast = GameVariable<int>(0x72F6EC);
inline int& g_soundBuzzer = GameVariable<int>(0x72F8F0);

struct SoundKind { int kind; float pitchRange; int samples[10]; int flags; };
static_assert(sizeof(SoundKind) == 0x34);
inline SoundKind*& g_soundKinds = GameVariable<SoundKind*>(0x731C90);

inline int& g_soundBoing = GameVariable<int>(0x72EC6C);
inline int& g_soundDiamond = GameVariable<int>(0x72F2E0);
inline int& g_soundPacketTaken = GameVariable<int>(0x72F484);
inline int& g_soundTap2 = GameVariable<int>(0x72F54C);
inline int& g_soundShovel = GameVariable<int>(0x72F7F8);
inline Colour& g_white = GameVariable<Colour>(0x7AACA8);
inline int& g_soundFirstWave = GameVariable<int>(0x72F0CC);
inline int& g_soundSiren = GameVariable<int>(0x72F598);
inline int& g_soundLastWave = GameVariable<int>(0x72F160);
inline int& g_soundGulp = GameVariable<int>(0x72F3C0);
inline int& g_soundBonk = GameVariable<int>(0x72F5C4);
inline int& g_soundTap = GameVariable<int>(0x72F65C);
// The plants of the three pictures to be planted, by row and column; -1: any.
using LawnPicture = PlantKind[6][9];
inline const LawnPicture& g_lawnPicture2 = GameVariable<const LawnPicture>(0x72AA30);
inline const LawnPicture& g_lawnPicture3 = GameVariable<const LawnPicture>(0x72AB08);
inline const LawnPicture& g_lawnPicture1 = GameVariable<const LawnPicture>(0x72ABE0);
inline void*& g_pictureBowlingLine = GameVariable<void*>(0x72EEBC);
inline void*& g_pictureRain = GameVariable<void*>(0x72F01C);
inline void*& g_pictureNeeds = GameVariable<void*>(0x72F05C);
inline void*& g_pictureWaterDrop = GameVariable<void*>(0x72F5A0);
inline void*& g_pictureTurnRing = GameVariable<void*>(0x72F710);
inline void*& g_picturePlantSpeech = GameVariable<void*>(0x72F7F4);
inline void*& g_pictureWateredPot = GameVariable<void*>(0x72F220);
inline int& g_soundSlotMachine = GameVariable<int>(0x72EE20);
inline int& g_soundTapGlass = GameVariable<int>(0x72EF28);
inline int& g_soundSprout = GameVariable<int>(0x72F274);
inline int& g_soundBigWave = GameVariable<int>(0x72EFD4);
inline constexpr GameTextAt g_textVasesEndless{0x6EBDA0};
inline constexpr GameTextAt g_textVasesDone{0x6EBDBC};
inline constexpr GameTextAt g_textPuzzleEndless{0x6EBDD0};
inline constexpr GameTextAt g_textMoreZombies{0x6EBDE8};
inline constexpr GameTextAt g_textNumberMark{0x6EBD94};
inline constexpr GameTextAt g_textClickSun{0x6EBE00};
inline constexpr GameTextAt g_textSunAdds{0x6EDC7C};
inline constexpr GameTextAt g_textMoreFlowers{0x6EC7B4};
inline constexpr GameTextAt g_textBigWave{0x6EC64C};
inline int& g_soundMowerSinks = GameVariable<int>(0x72F0C8);
inline constexpr GameTextAt g_partMowerNormal{0x6F20DC};
inline constexpr GameTextAt g_partMowerLand{0x6F20E8};
inline constexpr GameTextAt g_partMowerWater{0x6F20F4};
inline constexpr GameTextAt g_partMowerSucksWater{0x6F2100};
inline constexpr GameTextAt g_partMowerSucks{0x6F210C};
inline constexpr GameTextAt g_partMowerTricked{0x6F211C};
inline int& g_soundLevelOver = GameVariable<int>(0x72F170);
inline int& g_soundPause = GameVariable<int>(0x72EB44);
inline int& g_soundBowling = GameVariable<int>(0x72F7B8);
inline int& g_soundGraveButton = GameVariable<int>(0x72F258);
inline constexpr GameTextAt g_textWaterPlant{0x6EC578};  // the garden's lesson
inline int& g_soundMowerPays = GameVariable<int>(0x72F3D0);
inline constexpr GamePlace<const int> g_wavesOfLevel{0x72ACB8};  // adventure, 50 levels
inline constexpr GameTextAt g_partFlameEnds{0x6ECC50};
inline constexpr GameTextAt g_partFlame{0x6ECC44};
// Pictures of the board, its coins and its bank.
inline void*& g_pictureTrophy = GameVariable<void*>(0x72EB78);
inline void*& g_pictureWateringCan = GameVariable<void*>(0x72ECD8);
inline void*& g_picturePackets = GameVariable<void*>(0x72EE64);
inline void*& g_pictureFlowerTrophy = GameVariable<void*>(0x72EF4C);
inline void*& g_pictureChocolate = GameVariable<void*>(0x72F060);
inline void*& g_pictureTaco = GameVariable<void*>(0x72F0C0);
inline void*& g_pictureSmallNote = GameVariable<void*>(0x72F340);
inline void*& g_pictureMoneyBag = GameVariable<void*>(0x72F424);
inline void*& g_pictureAlmanac = GameVariable<void*>(0x72F5E0);
inline void*& g_pictureShovel = GameVariable<void*>(0x72F5E8);
inline void*& g_pictureCarKeys = GameVariable<void*>(0x72F5F0);
inline void*& g_pictureBank = GameVariable<void*>(0x72F618);
inline void*& g_picturePresent = GameVariable<void*>(0x72F71C);
inline void*& g_pictureVase = GameVariable<void*>(0x72F810);
// Keys of texts shown when something is picked up.
inline constexpr GameTextAt g_textFullGarden{0x6EDC10};
inline constexpr GameTextAt g_textFoundPlant{0x6EDC2C};
inline constexpr GameTextAt g_textFoundChocolate{0x6EDC44};
inline constexpr GameTextAt g_textFirstMoney{0x6EDC60};
inline constexpr GameTextAt g_textMoreGames{0x6EDBC4};
inline constexpr GameTextAt g_textMorePuzzles{0x6EDBDC};
inline constexpr GameTextAt g_textMoreSurvival{0x6EDBF4};

// The program, its screens and its sound.
struct ModeRow { Mode mode; int picture, page, row, column; const char* name; };  // page 0 survival, 1 mini-games, 2 hidden, 3 puzzles
inline ModeRow (&g_modeRows)[72] = GameVariable<ModeRow[72]>(0x72A370);
inline int& g_animationCount = GameVariable<int>(0x731C74);
inline void*& g_animationFiles = GameVariable<void*>(0x731C80);     // one per kind: name of the file, flags
inline int& g_animationFileCount = GameVariable<int>(0x731C7C);
inline constexpr GamePlace<const void> g_animationLayout{0x72687C};
inline AnimationData*& g_animationData = GameVariable<AnimationData*>(0x731C78);  // by kind, 16 bytes each
inline void*& g_scorePlayer = GameVariable<void*>(0x731D84);  // the library for music, a table of its functions
inline int& g_soundKindCount = GameVariable<int>(0x731C94);
inline int& g_lostAt = GameVariable<int>(0x73210C);  // when the intro of a lost level is over
inline int& g_soundTap3 = GameVariable<int>(0x72F0E8);  // a button
inline int& g_soundLost = GameVariable<int>(0x72EDD0);
inline int& g_soundTypedGroans = GameVariable<int>(0x72F2F0);
inline int (&g_colourOfLost)[4] = GameVariable<int[4]>(0x7AACB8);  // of the letters when a level is lost
inline void*& g_fontMessage = GameVariable<void*>(0x72F2EC);
inline void*& g_fontMessageBig = GameVariable<void*>(0x72EF94);
inline constexpr GameTextAt g_argumentTod{0x6F14AC};
inline constexpr GameTextAt g_nameOfLevelFile{0x6F1B98};
inline constexpr GameTextAt g_textWarning{0x6F22A4};
inline constexpr GameTextAt g_textChooseAgain{0x6F8F50};
inline constexpr GameTextAt g_textYes{0x6EEB98};
// Times of the introduction, in its thousandths of a second; set when the program starts (re/intro.md).
inline int& g_introPause = GameVariable<int>(0x72CAB8);
inline int& g_introChoice = GameVariable<int>(0x7320A8);     // the choice of plants is there, and the clock stands
inline int& g_introEnd = GameVariable<int>(0x7320F8);
inline int& g_introLostEnd = GameVariable<int>(0x73210C);
// The course of the introduction in thousandths of a second (re/intro.md); the neighbour's time comes in front of most of them.
inline int& g_introNeighbourComes = GameVariable<int>(0x72CABC);  // only when he has something to say
inline int& g_introNeighbourTalks = GameVariable<int>(0x732098);  // his first line
inline int& g_introNeighbourDone = GameVariable<int>(0x7320A0);  // 1,500 more than what he adds
inline int& g_introChoiceUp = GameVariable<int>(0x7320A4);  // the choice of plants begins to come
inline int& g_introChoiceDown = GameVariable<int>(0x7320AC);  // and to go
inline int& g_introChoiceGone = GameVariable<int>(0x7320B0);
inline int& g_introBankDown = GameVariable<int>(0x7320B4);  // the bank begins to come, without a choice later
inline int& g_introBankThere = GameVariable<int>(0x7320B8);
inline int& g_introBack = GameVariable<int>(0x7320BC);  // the view begins to go back to the lawn
inline int& g_introAtLawn = GameVariable<int>(0x7320C0);
inline int& g_introBankAside = GameVariable<int>(0x7320C4);  // the bank moves to its place
inline int& g_introBankPlaced = GameVariable<int>(0x7320C8);
inline int& g_introSods = GameVariable<int>(0x7320CC);  // new grass is rolled out
inline int& g_introSodsDone = GameVariable<int>(0x7320D0);
inline int& g_introGraves = GameVariable<int>(0x7320D4);  // graves rise
inline int& g_introGravesDone = GameVariable<int>(0x7320D8);
inline int& g_introReady = GameVariable<int>(0x7320DC);  // the starting words
inline int& g_introReadyDone = GameVariable<int>(0x7320E0);
inline int& g_introFog = GameVariable<int>(0x7320E4);  // the fog rolls in
inline bool& g_moreFlowersAsked = GameVariable<bool>(0x731C38);  // the lesson of levels 3 to 7, once
inline int (&g_introMowers)[6] = GameVariable<int[6]>(0x732124);    // by row
inline int& g_lostViewDone = GameVariable<int>(0x72CAC0);  // after a lost level: the view has reached the house
inline int& g_lostPicture = GameVariable<int>(0x7320FC);  // the large letters come
inline int& g_lostShakes = GameVariable<int>(0x732100);
inline int& g_lostShakesDone = GameVariable<int>(0x732104);
inline int& g_lostPictureStays = GameVariable<int>(0x732108);
// What the neighbour does while he talks, by words in his lines (re/intro.md), and the texts of his shop, the choice of plants and the achievements.
inline constexpr GameTextAt g_wordHolds{0x6F1764};
inline constexpr GameTextAt g_wordQuiet{0x6F1770};
inline constexpr GameTextAt g_wordShort{0x6F1790};
inline constexpr GameTextAt g_wordScream{0x6F17A0};
inline constexpr GameTextAt g_wordShake{0x6F17AC};
inline constexpr GameTextAt g_wordScreamLow{0x6F17D0};
inline constexpr GameTextAt g_wordShowsNut{0x6F17EC};
inline constexpr GameTextAt g_wordShowsHammer{0x6F17FC};
inline constexpr GameTextAt g_wordShowsFertiliser{0x6F180C};
inline constexpr GameTextAt g_wordShowsTreeFood{0x6F1824};
inline constexpr GameTextAt g_wordShowsMoney{0x6F1838};
inline constexpr GameTextAt g_wordDelay{0x6EE438};
inline constexpr GameTextAt g_wordTime{0x6EE444};
inline constexpr GameTextAt g_wordEnds{0x6EE440};
inline constexpr GameTextAt g_partTalksHolding{0x6F177C};
inline constexpr GameTextAt g_partShakes{0x6F17B4};
inline constexpr GameTextAt g_partTalksShort{0x6F17C0};
inline constexpr GameTextAt g_partTalksMiddle{0x6F17DC};
inline constexpr GameTextAt g_partTalksLong{0x6F1848};
inline constexpr GameTextAt g_partBag{0x6F1820};
inline constexpr GameTextAt g_partHammerHits{0x6EE19C};
inline constexpr GameTextAt g_askTooDear{0x6F9604};
inline constexpr GameTextAt g_headingTooDear{0x6F961C};
inline constexpr GameTextAt g_askBuy{0x6F9630};
inline constexpr GameTextAt g_headingBuy{0x6F963C};
inline constexpr GameTextAt g_textNo{0x6EEB84};
inline constexpr GameTextAt g_textSlotsNow{0x6F9650};
inline constexpr GameTextAt g_headingSlotsNow{0x6F9670};
inline constexpr GameTextAt g_askVisitTree{0x6F9680};
inline constexpr GameTextAt g_headingVisitTree{0x6F9694};
inline constexpr GameTextAt g_fileMainMusic{0x6F2138};
inline constexpr GameTextAt g_textAchieved{0x6F19B4};
inline constexpr GameTextAt g_wordAchievement{0x6EB840};
inline int& g_soundAchievement = GameVariable<int>(0x72F538);
inline bool& g_serviceRuns = GameVariable<bool>(0x731C85);
inline void* (*&g_achievementService)() = GameVariable<void* (*)()>(0x6D5484);  // of Steam: keeps the achievements
inline constexpr GameTextAt g_textClickGoesOn{0x6F18C8};
inline constexpr GameTextAt g_tipNotNow{0x6F8E98};
inline constexpr GameTextAt g_tipFullOnly{0x6F90E0};
inline constexpr GameTextAt g_tipDaveWants{0x6F90F4};
inline constexpr GameTextAt g_tipSleeps{0x6F8EB4};
inline constexpr GameTextAt g_tipNotUseful{0x6F8EC8};
inline constexpr GameTextAt g_askFullChoice{0x6F9148};
// The main menu: parts of its movement, texts and pictures (re/screens_detail.md), named by what the button opens; the original's pictures are called otherwise.
inline constexpr GameTextAt g_menuAdventure{0x6EEAD8};
inline constexpr GameTextAt g_menuStart{0x6EEAF8};
inline constexpr GameTextAt g_menuGames{0x6EE96C};
inline constexpr GameTextAt g_menuPuzzles{0x6EE98C};
inline constexpr GameTextAt g_menuSurvival{0x6EE9B0};
inline constexpr GameTextAt g_menuPrefixAdventure{0x6EE9D0};
inline constexpr GameTextAt g_menuPrefixStart{0x6EE9EC};
inline constexpr GameTextAt g_menuShadow{0x6EE958};
inline constexpr GameTextAt g_menuRight{0x6EE934};
inline constexpr GameTextAt g_menuLeft{0x6EEA68};
inline constexpr GameTextAt g_menuSignPlayer{0x6EEB6C};
inline constexpr GameTextAt g_menuSignMaker{0x6EEB78};
inline constexpr GameTextAt g_partSignFalls{0x6EE908};
inline constexpr GameTextAt g_partGrass{0x6EE94C};
inline constexpr GameTextAt g_partRock{0x6EEBD8};
inline constexpr GameTextAt g_textLoading{0x6EEA0C};
inline constexpr GameTextAt g_tipGold{0x6EEAA0};
inline constexpr GameTextAt g_tipGoldMany{0x6EEA80};
inline constexpr GameTextAt g_tipSilver{0x6EEABC};
inline constexpr GameTextAt g_askReplay{0x6EEBAC};
inline constexpr GameTextAt g_headingReplay{0x6EEBC0};
inline constexpr GameTextAt g_textAdventureDone{0x6EEB34};
inline constexpr GameTextAt g_headingAdventureDone{0x6EEB50};
inline constexpr GameTextAt g_headingLocked{0x6EEBFC};
inline constexpr GameTextAt g_textPuzzlesLocked{0x6EEC0C};
inline constexpr GameTextAt g_textGamesLocked{0x6EEBE0};
inline constexpr GameTextAt g_textSurvivalLocked{0x6EEC24};
inline Picture*& g_menuGamesLit = GameVariable<Picture*>(0x72F284);
inline Picture*& g_menuPuzzlesLit = GameVariable<Picture*>(0x72EBE0);
inline Picture*& g_menuSurvivalLit = GameVariable<Picture*>(0x72ED90);
inline void*& g_menuAlmanacShadow = GameVariable<void*>(0x72F75C);
inline void*& g_menuKeyShadow = GameVariable<void*>(0x72EE98);
inline Picture*& g_menuStartPicture = GameVariable<Picture*>(0x72F8C0);
inline Picture*& g_menuStartLit = GameVariable<Picture*>(0x72EF64);
inline Picture*& g_menuAdventurePicture = GameVariable<Picture*>(0x72F814);
inline Picture*& g_menuAdventureLit = GameVariable<Picture*>(0x72F744);
inline void*& g_menuSignPlayerDown = GameVariable<void*>(0x72F348);
inline void*& g_menuSignMakerDown = GameVariable<void*>(0x72EFCC);
inline int& g_soundLaugh = GameVariable<int>(0x72ECE8);
inline bool& g_developer = GameVariable<bool>(0x731C39);
inline int& g_secondAdventureLevel = g_zombieRows[static_cast<int>(ZombieKind::Yeti)].firstLevel;
struct MenuFlower { float x, y; };
inline MenuFlower (&g_menuFlowers)[3] = GameVariable<MenuFlower[3]>(0x6EB1A8);
inline int& g_bankStartX = GameVariable<int>(0x731C3C);  // where the bank stands before the level begins
inline int& g_soundReady = GameVariable<int>(0x72ECC8);
inline int& g_soundBossTakesNeighbour = GameVariable<int>(0x72F0D8);
inline constexpr GameTextAt g_partDaveUp{0x6EE390};
inline constexpr GameTextAt g_partDaveTaken{0x6EE3C8};
inline constexpr GameTextAt g_partLostStays{0x6EC640};
inline constexpr GameTextAt g_partLostComes{0x6EE3A0};
inline constexpr GameTextAt g_trackWholeScreen{0x6EC634};
inline constexpr GameTextAt g_textHouse{0x6EE350};
inline constexpr GameTextAt g_textBackyard{0x6EE360};
inline constexpr GameTextAt g_textRoof{0x6EE374};
inline constexpr GameTextAt g_wordThePlayer{0x6EE384};
inline constexpr GameTextAt g_askSlot{0x6EE3DC};
inline constexpr GameTextAt g_wordSlots{0x6EE3D4};
inline constexpr GameTextAt g_textNothing{0x6EB2E8};
inline constexpr GameTextAt g_textFlags{0x6EC5B8};
inline constexpr GameTextAt g_textOneFlag{0x6EC5C8};
inline constexpr GameTextAt g_textSurvivalLost{0x6EE3AC};
inline constexpr GameTextAt g_wordFlags{0x6EC5D4};
inline constexpr GameTextAt g_textToMenu{0x6EB7AC};
inline constexpr GameTextAt g_textGoOn{0x6EE3F4};
inline constexpr GameTextAt g_askAdvertPaused{0x6EE40C};
inline constexpr GameTextAt g_headingAdvertPaused{0x6EE420};
inline constexpr GameTextAt g_groupOfRing{0x6EE33C};
// The neighbour: his parts and tracks, and the words in braces of his lines.
inline constexpr GameTextAt g_trackDaveMouth{0x6F1758};
inline constexpr GameTextAt g_partDaveHolds{0x6F172C};
inline constexpr GameTextAt g_partDaveStands{0x6EDFD8};
inline constexpr GameTextAt g_partDaveEnters{0x6F1740};
inline constexpr GameTextAt g_partDaveLeaves{0x6F174C};
inline constexpr GameTextAt g_trackDaveHand{0x6EE44C};
inline constexpr GameTextAt g_trackDaveHead{0x6F18A4};
inline constexpr GameTextAt g_trackDaveEyes{0x6F18B0};
inline constexpr GameTextAt g_partBlink{0x6EDFCC};
inline constexpr GameTextAt g_lineName{0x6F16F4};
inline constexpr GameTextAt g_wordPlayer{0x6F1704};
inline constexpr GameTextAt g_wordMoney{0x6F1714};
inline constexpr GameTextAt g_wordSlotPrice{0x6F171C};
inline constexpr GameTextAt g_wordMouthBigSmile{0x6F1858};
inline constexpr GameTextAt g_wordMouthSmallSmile{0x6F186C};
inline constexpr GameTextAt g_wordMouthBigRound{0x6F1880};
inline constexpr GameTextAt g_wordMouthSmallRound{0x6F1890};
inline constexpr GameTextAt g_patternLevel{0x6EDB48};
struct AchievementText { const char* name; const char* description; const char* serviceName; };
inline AchievementText (&g_achievementTexts)[21] = GameVariable<AchievementText[21]>(0x7290D0);
inline constexpr GameTextAt g_titlePicture{0x6F157C};
inline constexpr GameTextAt g_patternNumber{0x6EDB50};
// An amount of money: the names of the sign and of the pattern in the table of texts, and the words in braces of the pattern.
inline constexpr GameTextAt g_nameCurrency{0x6F1908};
inline constexpr GameTextAt g_nameMoneyPattern{0x6F1930};
inline constexpr GameTextAt g_wordCurrency{0x6F191C};
inline constexpr GameTextAt g_wordAmount{0x6F1944};
inline constexpr GameTextAt g_wordCount{0x6F18DC};
inline void*& g_optionsPicture = GameVariable<void*>(0x72ED7C);
inline constexpr GameTextAt g_askUpgradeNeeds{0x6F8F60};
inline constexpr GameTextAt g_wordUpgrade{0x6F8F80};
inline constexpr GameTextAt g_wordUpgradeOf{0x6F8F90};
inline constexpr GameTextAt g_storeBackWord{0x6ED324};
inline constexpr GameTextAt g_askStoreHeading{0x6F9160};
inline constexpr GameTextAt g_askStoreHidden{0x6F96A8};
inline constexpr GameTextAt g_askOk{0x6EEB20};
inline constexpr GameTextAt g_noText{0x6EB2E8};
inline constexpr GameTextAt g_askFullHeading{0x6F96D0};
inline constexpr GameTextAt g_askFullWords{0x6F96C0};
inline constexpr GameTextAt g_askFullYes{0x6F9128};
inline constexpr GameTextAt g_askFullNo{0x6F9108};
inline int& g_soundAlmanacZombies = GameVariable<int>(0x72F258);
inline constexpr GameTextAt g_nextLevelButton{0x6F96E0};
inline void*& g_mouthBigSmile = GameVariable<void*>(0x72F010);
inline void*& g_mouthSmallSmile = GameVariable<void*>(0x72F178);
inline void*& g_mouthBigRound = GameVariable<void*>(0x72EC14);
inline void*& g_mouthSmallRound = GameVariable<void*>(0x72EC98);
inline int& g_soundLidOpens = GameVariable<int>(0x72EB70);
inline int& g_soundLidCloses = GameVariable<int>(0x72EC10);
// Questions before a level starts, when something is missing among the plants chosen.
inline constexpr GameTextAt g_askPictureNeedsStar{0x6F8FA0};
inline constexpr GameTextAt g_askNeedPuffShroom{0x6F8FC4};
inline constexpr GameTextAt g_askNeedSunLevel11{0x6F8FE8};
inline constexpr GameTextAt g_askNeedSun{0x6F900C};
inline constexpr GameTextAt g_askNeedLilyLevel21{0x6F9028};
inline constexpr GameTextAt g_askNeedPoolPlant{0x6F9044};
inline constexpr GameTextAt g_askNeedPot{0x6F9060};
inline constexpr GameTextAt g_askPictureNeedsNut{0x6F907C};
inline constexpr GameTextAt g_askPictureNeedsThree{0x6F90A0};
inline constexpr GameTextAt g_askNeedAgainstFlying{0x6F90C0};

// What a function of somebody else takes: in 64 bits a whole number goes over as wide as an address, because there may stand one in its place (0 for none), and only its lower half would be set.
template <class Value> auto AsWideAsAnAddress(Value value) {
    if constexpr (sizeof(void*) > sizeof(int) && (std::is_integral_v<Value> || std::is_enum_v<Value>) && sizeof(Value) < sizeof(void*)) return static_cast<std::intptr_t>(value);
    else return value;
}
template <class Value> using Wide = decltype(AsWideAsAnAddress(std::declval<Value>()));
// A function out of a library's table, by its place in bytes where an address has 4.
constexpr int kOldAddress = 4;
template <class Result, class... Arguments> Result CallLibrary(void* table, int place, Arguments... arguments) {
    using Function = Result(PVZRE_SYSTEM_CALL*)(Wide<Arguments>...);
    return static_cast<Function*>(table)[place / kOldAddress](AsWideAsAnAddress(arguments)...);
}
// A function out of the table of an object that somebody else's library made (Steam, DirectDraw), by its place in bytes. For our own kinds: CallVirtual (framework/tables/virtual_call.h).
template <class Result, class... Arguments> Result CallForeign(void* object, int place, Arguments... arguments) {
    using Function = Result(PVZRE_TABLE_CALL*)(void*, Wide<Arguments>...);
    return (*static_cast<Function**>(object))[place / kOldAddress](object, AsWideAsAnAddress(arguments)...);
}
inline void PlaySample(App* app, int sound) { CallVirtual(app, &ProgramTable::PlaySample, sound); }
}  // namespace pvzre
