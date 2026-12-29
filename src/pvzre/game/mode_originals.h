#pragma once
// Functions of the original that the special modes and the garden call and that are not rewritten yet, or are being rewritten elsewhere.
// When all areas are together, tools/settle.py makes plain declarations of those that somebody has written.
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
struct Weighted { std::uintptr_t value; int weight; };
struct WeightedSquare { int column, row, weight; };
struct Hit { void* what; int kind; };
struct CalendarTime { int second, minute, hour, day, month, year, weekDay, yearDay, summer; };

// The original's own names of texts and of parts of animations.
namespace names {
#define NAME(place, name) inline const char* const name = reinterpret_cast<const char*>(place);
NAME(0x6ECE18, matchDrag) NAME(0x6ECE84, matchUpgrades) NAME(0x6ECEA8, matchGoal) NAME(0x6ECEA0, matchGoalPlace) NAME(0x6ECEC4, matchNearlyDone)
NAME(0x6ECF0C, matchBuyRepair) NAME(0x6ED070, matchNoMoves) NAME(0x6ED08C, matchCrater)
NAME(0x6ED150, vasesShovel) NAME(0x6ED17C, vasesUseHammer) NAME(0x6ED1F4, brainsGoal)
NAME(0x6ED218, animalWasZombie) NAME(0x6ED24C, animalsLeftOne) NAME(0x6ED234, animalsLeftSeveral)
NAME(0x6ED268, standStart) NAME(0x6ED27C, standGoOn)
NAME(0x6FA2EC, gardenKeepWatering) NAME(0x6FA408, gardenTakeCan)
NAME(0x6FA310, partPot) NAME(0x6FA390, partSnailWakes) NAME(0x6FA39C, partSnailSleep) NAME(0x6FA3A4, partSnailGoesIn)
NAME(0x6EC1B4, notEnoughSun) NAME(0x6ECEE4, slotMachineTip) NAME(0x6ED0C8, gatesMoveSoon) NAME(0x6ED0AC, bungeesCome)
NAME(0x6FA37C, partSnailCrawls) NAME(0x6FA3AC, gardenWakeSnail) NAME(0x6EB7C0, gardenLeave) NAME(0x6ED310, partTreeAtHeight)
NAME(0x6EEDBC, partGateOpens) NAME(0x6ED1A4, brainsRopeOnPlants) NAME(0x6ED1C4, brainsBeyondLine) NAME(0x6FA328, gardenLessonOver) NAME(0x6FA350, gardenBuyFood)
NAME(0x6EB2E8, emptyText) NAME(0x6F2F80, attacher) NAME(0x6F28D4, partGround) NAME(0x6F2928, partGlow) NAME(0x6FBA1C, partSecondWheelie) NAME(0x6F2E88, emitterFadeOut)
NAME(0x6ED324, shopBack) NAME(0x6EC4C8, gardenOnlyInWater) NAME(0x6FA42C, gardenFeedNow) NAME(0x6FA3CC, gardenGoToShop)
NAME(0x6ED294, roundsDone) NAME(0x6EC5C8, flagsOne) NAME(0x6EC5B8, flagsSeveral) NAME(0x6EC5D4, flagsPlace)
NAME(0x6ED2E4, treeGroup1) NAME(0x6ED2E8, treeGroup2) NAME(0x6ED2F0, treeGroup3) NAME(0x6ED2F8, treeGroup4a) NAME(0x6ED300, treeGroup4b) NAME(0x6ED308, treeGroup4c) NAME(0x6ED31C, partCloud)
NAME(0x6F2EA0, partPotWithWater) NAME(0x6EE4CC, partPotPlain) NAME(0x6F2EC8, partSproutOfOther) NAME(0x6F2EB4, partInAquarium)
NAME(0x6ED0E4, swimmersGoal) NAME(0x6ECF2C, almostThere) NAME(0x6ED108, swimmersBuySnorkel) NAME(0x6ED12C, swimmersBuyTrophy)
NAME(0x6FA388, partSnailTurns) NAME(0x6FA3C8, partSleepingLetter) NAME(0x6EDFD8, partSnailLooks) NAME(0x6FA318, partGoldenCan) NAME(0x6F20F4, partCan)
NAME(0x6EBD78, picturesMushrooms) NAME(0x6EBD28, picturesGreenhouse) NAME(0x6EBD44, picturesOfGardens) NAME(0x6EBD60, picturesAquarium) NAME(0x6FA3EC, gardenNeedsWheelbarrow)
NAME(0x6ECF44, slotsGoal) NAME(0x6ECF68, slotsPull) NAME(0x6ECF8C, partPullBack) NAME(0x6ECF98, slotsThreeDiamonds) NAME(0x6ECFC0, slotsThreeSuns) NAME(0x6ECFE4, slotsThreePlants)
NAME(0x6ED008, slotsTwoDiamonds) NAME(0x6ED02C, slotsTwoSuns) NAME(0x6ED04C, slotsTwoPlants)
NAME(0x6ECD94, surviveFlags) NAME(0x6ECDAC, surviveEndless) NAME(0x6ECDC8, picture2Goal) NAME(0x6ECDE4, picture3Goal) NAME(0x6ECDFC, pictureGoal)
NAME(0x6ECE3C, matchTurn) NAME(0x6ECE60, swimmersFeed)
NAME(0x6FA290, sellTitle) NAME(0x6FA2A4, sellQuestion) NAME(0x6FA2B8, placeOfPrice) NAME(0x6FA2C8, marigoldSprout) NAME(0x6FA2DC, placeOfPlant) NAME(0x6F1848, partDaveTalks)
NAME(0x6ECF00, partPull) NAME(0x6ED16C, partOpenVase) NAME(0x6ED1E8, partArmed)
#undef NAME
}  // namespace names

Plant* Board_AddPlantWithEffects(Board* board, int column, int row, PlantKind type, PlantKind copied);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
void Plant_Remove(Plant* plant);
void Plant_Initialise(Plant* plant, int column, int row, PlantKind type, PlantKind copied);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_UpdateAnimation(Plant* plant);
void Plant_AddParticle(Plant* plant, int x, int y, int order, int kind);
void Zombie_Initialise(Zombie* zombie, int row, ZombieKind type, bool otherFace, Zombie* parent, int wave);
Rect* Zombie_BiteBox(Rect* box, Zombie* zombie);
bool Zombie_WalksRight(Zombie* zombie);
void Zombie_StartEating(Zombie* zombie);
Plant* PlantPool_Allocate(Pool<Plant>* pool);
ORIGINAL(0x4219D0, Zombie*, ZombiePool_Allocate, (Pool<Zombie>* pool), REG(esi, 0))
GridItem* GridItemPool_Allocate(Pool<GridItem>* pool);
void GridItem_Remove(GridItem* item);
bool Board_EnemyWithHeadLeft(Board* board);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);
Coin* Board_AddCoin(Board* board, int x, int y, int type, int way);
bool Board_SpendSun(Board* board, int cost);
int Board_FlagsDone(Board* board);
bool Board_HitTest(Board* board, int x, int y, Hit* hit);
void Board_DropReward(Board* board, int x, int y, int times);
void Board_PlantingEffects(Board* board, int column, int row, Plant* plant);
ORIGINAL(0x418160, void, Tutorial_SetState, (Board* board, int step), STACK(1) STACK(0))
ORIGINAL(0x470430, void, Player_Save, (Player* player), STACK(0))
void Sound_Play(SoundVoices* sounds, int kind, float pitch);
ORIGINAL(0x51F840, Weighted*, WeightedPick, (Weighted* list, int count), REG(edi, 1) STACK(0))
ORIGINAL(0x51F8B0, WeightedSquare*, WeightedPick_Grid, (WeightedSquare* list, int count), REG(edi, 1) STACK(0))
ORIGINAL(0x5271E0, void*, Effects_AddParticles, (void* particles, float x, float y, int drawOrder, int kind), STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x524840, void, ParticleSystem_End, (Particles* particles), STACK(0))
void Music_PlayForLevel(Music* music);
bool Plant_SleepsByDay(PlantKind type);
bool Plant_FloatsOnWater(PlantKind type);
// texts and messages
ORIGINAL(0x405F00, void, String_FromC, (Text* text, const char* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x401AE0, void, String_Free, (Text* text), REG(ecx, 0))
void Message_Show(Message* message, const Text* text, int style);
Text* Text_ReplaceNumber(Text* result, const Text* in, const char* name, int number);
Text* Text_FormatCount(Text* result, int count, const char* one, const char* many);
// packets, prices, the neighbour, ends of levels
void SeedPacket_Set(Packet* packet, PlantKind type, PlantKind copied);
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied);
void Board_DropPacketBack(Board* board);
void Board_LevelWon(Board* board);
void Board_ZombieGotThrough(Board* board, Zombie* zombie);
bool Board_NextParticleSystem(Board* board, Particles** at);
void Board_PlaceRake(Board* board);
Zombie* Board_AddZombie(Board* board, ZombieKind type, int row, int wave);
int App_CountTrophies(App* app, int page);
bool App_ModeWon(App* app, Mode mode);
bool CrazyDave_NextLine(App* app);
void CrazyDave_Leave(App* app);
void Coin_Collect(Coin* coin);
void Coin_PlayPickUpSound(Coin* coin);
void Coin_Remove(Coin* coin);
void Zombie_Remove(Zombie* zombie);
void Zombie_TakeDamage(Zombie* zombie, int flags, int damage);
void Zombie_StartWalkAnimation(Zombie* zombie);
float Zombie_PosYForRow(Zombie* zombie, int row);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
ORIGINAL(0x422D30, float, Math_Sin, (float angle), STACK(0))
void Reanim_PlayAndStart(Animation* animation, const char* track, int loop, int mixing, float rate);
int Reanim_TrackNumber(Animation* animation, const char* track);
void Reanim_SetPictureOfTrack(Animation* animation, const char* track, void* picture);
Animation* Attachment_FirstReanim(std::uint32_t* attached);
void Reanim_Free(Animation* animation);
// lessons, levels, tools
bool Board_ShovelLesson(Intro* intro);
void App_RemoveBoard(App* app);
Text* App_SavedLevelName(Text* result, int player, Mode mode);
ORIGINAL(0x5D3FC0, bool, App_EraseFile, (App* app, Text* name), STACK(1) REG(ecx, 0))
void App_NewLevel(App* app);
Rect* Board_HasShovel(Board* board, Rect* place);
bool Board_ToolUnlocked(Board* board, int tool);
void Tutorial_ShowArrow(Board* board, int x, int y);
void Board_ClearPointer(Board* board);
void Plant_SetAsleep(Plant* plant, bool asleep);
ORIGINAL(0x470EB0, void, PottedPlant_New, (PottedPlant* pot, PlantKind type), STACK(1) REG(esi, 0))
ORIGINAL(0x42F270, bool, Seed_IsZombiePacket, (PlantKind type), REG(eax, 0))
bool Board_CanAddGrave(Board* board, int column, int row);
void Board_PlaceGrave(Challenge* challenge, int column, int row);
void GridItem_ClosePortal(GridItem* gate);
void ToolTip_SetWarning(ToolTip* tip, const Text* text);
void ToolTip_SetBody(ToolTip* tip, const Text* text);
// waves, the hammer, attachments
struct Generator { char state[2500]; };  // a generator of random numbers with a start of its own
ORIGINAL(0x5FD530, void, Random_ConstructSeeded, (Generator* generator, int seed), STACK(1) REG(ecx, 0))
ORIGINAL(0x5FD860, int, Random_NextBelowPublic, (Generator* generator, int limit), STACK(1) REG(ecx, 0))
bool Board_IsBigWave(Board* board, int wave);
void Board_SpawnHidden(Board* board);
int Board_CountGraves(Board* board);
int Board_PlantFitsScene(Board* board, PlantKind type);
bool App_HasSeed(App* app, PlantKind plant);
int Board_LevelSeed(Board* board);
bool Board_IsPlainNight(Board* board);
Rect* Zombie_HitBox(Rect* box, Zombie* zombie);
Rect* Projectile_HitBox(Rect* box, Projectile* shot);
void LawnMower_Update(Mower* mower);
ORIGINAL(0x420400, bool, Rect_NearCircle, (const Rect* rect, int x, int y, int radius), STACK(3) REG(edx, 2) REG(ecx, 1) REG(eax, 0))
int Zombie_DamageHeadItem(Zombie* zombie, int damage, int flags);
void Zombie_DropLoot(Zombie* zombie);
ORIGINAL(0x45BC00, bool, Achievements_Unlock, (const int* which, App* app, const bool* show), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
void Reanim_Update(Animation* animation);
ORIGINAL(0x414480, Plant*, Hit_AsPlant, (Hit* hit, Board* board), REG(eax, 0) REG(ecx, 1))
AttachedPart* Attachment_Create(std::uint32_t* attached, int kind, std::uint32_t id, float x, float y);
void CrazyDave_Enter(App* app);
void CrazyDave_Say(App* app, int line);
// clicks and the start of a level
void Board_EndAdvice(Board* board);
void Board_ShowAdviceOnce(int which, Board* board, int style, Text* text);
int Board_CountZombies(Board* board);
void Board_ClearAdvice(int which, Board* board);
void Board_StopTutorialArrow(Board* board);
bool Board_ShowsVaseNext(Board* board);
void SeedPacket_RollSlot(Packet* packet);
int Board_RowUnderTool(Board* board, PlantKind type, int x, int y);
void SeedPacket_WasPlanted(Packet* packet);
bool Board_HasBelt(Board* board);
ORIGINAL(0x5A12E0, int, Image_GetHeight, (void* picture), REG(ecx, 0))
void Board_UpdateLevel(Board* board);
void SeedBank_AddToBelt(Bank* bank, PlantKind type);
bool Board_TopPlantAt(Board* board, Plant* plant, int x, int y);
// animations and what hangs on them
struct BlockPool { void* free; void* blocks; int perBlock, used, size; };
struct FloatNode { float time, low, high; CurveKind onward, spread; };
struct FloatTrack { FloatNode* nodes; int count; };
struct Point { float x, y; };
struct Trail { union { char all[0xEC];
    AT(0xA4, bool, gone);
    AT(0xCC, float, shiftX);
    AT(0xD0, float, shiftY);
    AT(0xD4, bool, hanging);
    AT(0xE8, std::uint32_t, id);
}; };
ORIGINAL(0x521950, BlockPool*, Pool_521950, (int size), REG(edi, 0))
ORIGINAL(0x5212B0, void, Matrix_Multiply, (float* out, const float* left, const float* right), STACK(0) REG(ecx, 1) REG(eax, 2))
ORIGINAL(0x521180, void, Matrix_Invert, (float* out, const float* matrix), STACK(0) REG(eax, 1))
ORIGINAL(0x447E90, void, Pool_Grow, (BlockPool* pool), REG(esi, 0))
ORIGINAL(0x6A00DB, void, Crt_Free, (void* block), STACK(0))
ORIGINAL(0x69FD0A, void, Crt_Delete, (void* block), STACK(0))
ORIGINAL(0x448FF0, void, Definition_Free, (const void* layout, void* definition), STACK(1) STACK(0))
ORIGINAL(0x47C750, Animation*, Effects_AddReanim, (Pool<Animation>* animations), REG(edi, 0))
ORIGINAL(0x407170, Attachment*, Pool_AddAttachment, (Pool<Attachment>* attachments), REG(esi, 0))
ORIGINAL(0x4799E0, void, Animation_EnsureAtlas, (int kind, AnimationData* data), REG(eax, 0) REG(esi, 1))
ORIGINAL(0x47C130, void, Attacher_Update, (Animation* animation, int track), STACK(1) STACK(0))
ORIGINAL(0x526F00, void, Particles_CrossFadeSystem, (Particles* system, const char* emitter), STACK(0) REG(eax, 1))
ORIGINAL(0x526DB0, void, Particles_ScaleAll, (Particles* particles, float size), STACK(1) REG(edx, 0))
ORIGINAL(0x526CE0, void, ParticleSystem_SetColour, (Particles* particles, const int* colour, const char* emitter), STACK(1) STACK(0) REG(ebx, 2))
ORIGINAL(0x526BC0, void, ParticleSystem_SetPosition, (Particles* system, float x, float y), STACK(2) STACK(1) REG(edi, 0))
ORIGINAL(0x526D50, void, Particles_SetExtraDraw, (Particles* particles, int on), REG(esi, 0) REG(edx, 1))
ORIGINAL(0x525AF0, void, Particles_UpdateSystem, (Particles* system), STACK(0))
ORIGINAL(0x52A430, void, Trail_Update, (Trail* trail), REG(eax, 0))
ORIGINAL(0x52A360, void, Trail_AddPoint, (Trail* trail, float x, float y), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x47B660, void, Reanim_EnsureLoaded, (int kind, int early), STACK(1) STACK(0))
void Challenge_UpdateConveyor(Challenge* challenge);
void Challenge_UpdateSlotMachine(Challenge* challenge);
void Challenge_UpdateRain(Challenge* challenge);
void Zombiquarium_Update(Challenge* challenge);
void Challenge_PlacePuzzlePlants(Challenge* challenge);
void TreeOfWisdom_Construct(Challenge* challenge);
bool ZenGarden_Click(Garden* garden, int x, int y, int clicks, Hit* hit);
void PlantImage_Create(Animation* body, int variant);
Rect* Board_FirstTool(Rect* place, Board* board, int tool);
void CrazyDave_Update(App* app);
void Coin_AddWorth(Coin* coin);
void ZenGarden_UpdateSnail(Garden* garden, GridItem* snail);
void SeedBank_RefreshAll(Bank* bank);
void Board_PrepareWaves(Board* board);
Text* Text_ReplaceName(Text* result, const Text* in, const char* name, const Text* by);
int Board_PickRow(Board* board, ZombieKind type);
void Board_ScatterGraves(Challenge* challenge, int count);
void Board_WaveSounds(Board* board);
void Zombie_RiseFromGrave(Zombie* zombie, int column, int row);
void Zombie_SetAnimationSpeed(Zombie* zombie);
void PlantPool_Clear(Pool<Plant>* pool);
void CoinPool_Clear(Pool<Coin>* pool);
ORIGINAL(0x449CA0, void, Effects_FreeAll, (Effects* effects), STACK(0))
ORIGINAL(0x5215C0, void, Pictures_LoadGroup, (void* resources, Text* name), REG(eax, 0) REG(edi, 1))
int SeedBank_PacketsUsed(Bank* bank);
void SeedBank_MoveBelt(Bank* bank);
int Board_CountPlants(Board* board, PlantKind type);
int Board_CountUpgradeable(Board* board, PlantKind type);
Zombie* Board_FindBoss(Board* board);
Text* Text_Translate(Text* result, const char* name);
ORIGINAL(0x405A10, void, String_AssignPart, (Text* text, const Text* from, int start, int length), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x606380, Text*, String_WithThousands, (Text* result, int number), STACK(1) STACK(0))
Text* Plant_Name(Text* result, PlantKind type, PlantKind copied);
Text* CrazyDave_StartLine(App* app, Text* words, int line);
ORIGINAL(0x459DB0, void, CrazyDave_UpdateTalk, (App* app, Text* said), STACK(1) STACK(0))
// the shop and its music
StoreScreen* GameApp_ShowStoreScreen(App* app);
void StoreScreen_StartWithLine(StoreScreen* store, int line);
ORIGINAL(0x44CA60, void, Button_SetText, (void* button, const Text* text), STACK(0) REG(edx, 1))
void Music_Stop(Music* music);
void Music_Play(Music* music, int tune, int place, int drumPlace);
void App_StartMode(App* app, Mode mode, bool looksForSaved);
// The clock of the C library: seconds since 1970, and as a date of the place.
ORIGINAL(0x6A05C2, int, SecondsNow, (int* unused), STACK(0))
ORIGINAL(0x6A209A, std::int64_t, SecondsNowLong, (std::int64_t* unused), STACK(0))
ORIGINAL(0x6A211F, int, LocalDate, (CalendarTime* date, const std::int64_t* seconds), STACK(1) STACK(0))
// Of this area, not rewritten yet.
void Challenge_PlaceVases(Challenge* challenge);
void Challenge_UpdateHammerZombies(Challenge* challenge);
void ZenGarden_UseTool(Garden* garden, int x, int y, int tool);
void ZenGarden_PlacePottedPlant(Garden* garden, int x, int y);
void ZenGarden_SellPlant(Garden* garden, Plant* plant);
void ZenGarden_SnailThink(Garden* garden, GridItem* snail);
Plant* ZenGarden_CreatePlant(Garden* garden, int number);
void ZenGarden_ToolLands(Garden* garden, int x, int y, int tool);
}  // namespace pvzre
