#pragma once
// Functions of the original that the board's files call and that are not rewritten yet.
#include "game/tables.h"
#include "game/originals.h"

namespace pvzre {
struct Random;  // a generator of random numbers with a start of its own
struct WavePlan { int placed, points; int counts[34], total[34]; };  // what has been put into a wave, and by kind into this one and all
struct WeightedSquare { int column, row, weight; };
struct Weighted { std::uintptr_t value; int weight; };
struct Hit { void* what; int kind; };  // what is under the pointer (re/playing.md)

// memory
ORIGINAL(0x6A00DB, void, FreeMemory, (void* block), STACK(0))
ORIGINAL(0x5FD860, int, Random_Below, (Random* random, int limit), STACK(1) REG(ecx, 0))
// texts, sounds, music
ORIGINAL(0x405F00, void, String_FromC, (Text* text, const char* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x401AE0, void, String_Free, (Text* text), REG(ecx, 0))
void Message_Show(Message* message, const Text* text, int style);
void Sound_Play(SoundVoices* sounds, int kind, float pitch);
void App_PlaySoundGroup(App* app, int kind);
void Sound_Release(SoundVoices* sounds, int kind);
void Sound_PauseAll(SoundVoices* sounds, bool pause);
void Music_Pause(Music* music, bool pause);
void Music_Play(Music* music, int tune, int place, int drumPlace);
ORIGINAL(0x418160, void, Tutorial_SetState, (Board* board, int state), STACK(1) STACK(0))
ORIGINAL(0x45BC00, bool, Achievements_Unlock, (const int* which, App* app, const bool* show), STACK(2) STACK(1) REG(ecx, 0))
// effects and animations
ORIGINAL(0x524840, void, ParticleSystem_End, (Particles* system), STACK(0))
ORIGINAL(0x525AF0, void, Particles_UpdateSystem, (Particles* system), STACK(0))
ORIGINAL(0x5271E0, Particles*, Effects_AddParticles, (ParticlePools* pools, float x, float y, int order, int kind), STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
void Attachment_Free(Attachment* attachment);
void Reanim_Free(Animation* animation);
void Reanim_Update(Animation* animation);
bool Reanim_PassedTime(Animation* animation, float time);
void Reanim_SetTrackRange(Animation* animation, const char* name, int* first, int* count);
ORIGINAL(0x449CA0, void, Effects_FreeAll, (Effects* effects), STACK(0))
ORIGINAL(0x5A12C0, int, Image_GetWidth, (void* picture), REG(ecx, 0))
ORIGINAL(0x5A1320, int, Image_CellWidth, (void* picture), REG(ecx, 0))
ORIGINAL(0x5A1300, int, Image_CellHeight, (void* picture), REG(ecx, 0))
ORIGINAL(0x5E0E00, bool, App_Is3D, (App* app), REG(ecx, 0))
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
Particles* App_AddParticles(App* app, float x, float y, int order, int kind);
AttachedPart* Attachment_AddReanim(std::uint32_t* attached, Animation* animation, float x, float y);
AttachedPart* Attachment_AddParticles(std::uint32_t* attached, Particles* maybe, float x, float y);
void Attachment_UpdateAtPlace(std::uint32_t* attached, float x, float y);
void Attachment_SetColour(Attachment* attachment, const int* colour);
void Attachment_SetScale(Attachment* attachment, float size);
void Attachment_EndParticlesOfKind(std::uint32_t* attached, int kind);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
float Curve_SCurve(float at);
float Random_Between(float from, float to);
Coin* Board_AddCoin(Board* board, int x, int y, int type, int way);
ORIGINAL(0x51F8B0, WeightedSquare*, WeightedPick_Grid, (WeightedSquare* list, int count), REG(edi, 1) STACK(0))
ORIGINAL(0x51FB50, void, WeightedRow_Taken, (RowPick* rows, int row), REG(ecx, 0) REG(edx, 1))
ORIGINAL(0x51FA20, int, WeightedRow_Pick, (RowPick* rows), REG(edi, 0))
void Music_StartBurst(Music* music);
void Reanim_PlayAndStart(Animation* animation, const char* track, int loop, int mixing, float rate);
void Reanim_SetPart(Animation* animation, const char* track);
void Reanim_PlayTrack(Animation* animation, int mixing);
float Curve_BetweenTimes(int start, int end, int now, float from, float to, CurveKind curve);
Text* Text_ReplaceNumber(Text* result, const Text* in, const char* name, int number);
void Music_Stop(Music* music);
ORIGINAL(0x526BC0, void, ParticleSystem_SetPosition, (Particles* system, float x, float y), STACK(2) STACK(1) REG(edi, 0))
ORIGINAL(0x526CE0, void, ParticleSystem_SetColour, (Particles* system, const char* emitter, const Colour* colour), STACK(2) STACK(0) REG(ebx, 1))
void Music_PlayForLevel(Music* music);
void GameApp_ShowSeedChooser(App* app);
ORIGINAL(0x43EE90, void, Intro_Start, (Intro* intro), STACK(0))
Text* App_SavedLevelName(Text* result, int player, Mode mode);
ORIGINAL(0x5D3FC0, bool, App_EraseFile, (App* app, const Text* name), STACK(1) REG(ecx, 0))
ORIGINAL(0x5FD530, Random*, Random_ConstructSeeded, (Random* random, unsigned seed), STACK(1) REG(ecx, 0))
ORIGINAL(0x550990, void, Widget_Update, (Board* widget), REG(ecx, 0))
ORIGINAL(0x44C830, void, Button_UpdateMouse, (Button* button), REG(esi, 0))
ORIGINAL(0x449F40, void, Effects_Update, (Effects* effects), REG(edi, 0))
void Message_Update(Message* message);
ORIGINAL(0x40D5A0, void, Board_LoadScenePictures, (Board* board), REG(esi, 0))
void Board_UpdateMouse(Board* board);
ORIGINAL(0x4179D0, void, Tutorial_Update, (Board* board), STACK(0))
void Intro_Update(Intro* intro);
bool Intro_IsNextRound(Intro* intro);
// plants, zombies, shots
void Plant_Update(Plant* plant);
void Zombie_Update(Zombie* zombie);
void Projectile_Update(Projectile* shot);
void Zombie_Burn(Zombie* zombie);
bool Zombie_IsPulledUnder(Zombie* zombie);
void Zombie_MowDown(Zombie* zombie);
void Zombie_DropLoot(Zombie* zombie);
void Zombie_Initialise(Zombie* zombie, int row, ZombieKind type, bool otherFace, Zombie* parent, int wave);
void Zombie_RiseFromGrave(Zombie* zombie, int column, int row);
void Zombie_BungeeCarry(Zombie* zombie, int column, int row, Zombie* carried);
bool Zombie_FitsWaterRow(ZombieKind type);
ORIGINAL(0x420400, bool, Rect_NearCircle, (const Rect* rect, int x, int y, int radius), STACK(3) REG(edx, 2) REG(ecx, 1) REG(eax, 0))
Plant* PlantPool_Allocate(Pool<Plant>* pool);
Projectile* ProjectilePool_Allocate(Pool<Projectile>* pool);
ORIGINAL(0x4219D0, Zombie*, ZombiePool_Allocate, (Pool<Zombie>* pool), REG(esi, 0))
void Plant_Initialise(Plant* plant, int column, int row, PlantKind type, PlantKind copied);
void Projectile_Initialise(Projectile* shot, int x, int y, int order, int row, ShotKind type);
void Plant_Remove(Plant* plant);
void Zombie_Release(Zombie* zombie);
void Zombie_Remove(Zombie* zombie);
void Zombie_ShowGlasses(Zombie* zombie, bool on);
Rect* Zombie_HitBox(Rect* box, Zombie* zombie);
bool Zombie_CanBeTarget(Zombie* zombie, int flags);
void Zombie_TakeDamage(Zombie* zombie, int flags, int damage);
bool Plant_IsUpgradeOver(Plant* plant, PlantKind type);
ORIGINAL(0x51F840, Weighted*, WeightedPick, (Weighted* list, int count), REG(edi, 1) STACK(0))
void Board_UpdateToolTip(Board* board);
void Board_ClearPointer(Board* board);
// garden, tree, neighbour, modes
float Portal_RowWeight(Challenge* challenge, int row);
void Challenge_WaveStarted(Challenge* challenge);
bool Challenge_HoldsWaves(Challenge* challenge);
int Challenge_MayPlant(Challenge* challenge, int column, int row, PlantKind type);
int App_SeedsKnown(App* app);
int Level_AwardPlant(int level);
ORIGINAL(0x470EB0, void, PottedPlant_New, (PottedPlant* pot, PlantKind type), STACK(1) REG(esi, 0))
PlantKind ZenGarden_RandomPlant();
void ZenGarden_PlacePot(Garden* garden, PottedPlant* plant);
void Board_LevelWon(Board* board);
ORIGINAL(0x40C110, void, Board_TrySave, (Board* board), STACK(0))
bool App_AfterLevelDone(App* app);
ORIGINAL(0x5E0480, void, App_SetCursor, (App* app, int kind), STACK(1) REG(ecx, 0))
int App_CountTrophies(App* app, int page);
void CrazyDave_Enter(App* app);
void CrazyDave_Say(App* app, int line);
bool VaseBreaker_LastRound(Board* board);
void Challenge_ClearForNextRound(Challenge* challenge);
void Challenge_PlaceVases(Challenge* challenge);
void Challenge_PlacePuzzlePlants(Challenge* challenge);
void Challenge_PicturePlantPlaced(Challenge* challenge, Plant* plant);
void Survival_NextRound(Challenge* challenge);
void Challenge_SaveRecord(Board* board);
PottedPlant* ZenGarden_InWheelbarrow(Garden* garden);
void ZenGarden_LeaveGarden(Garden* garden);
void TreeOfWisdom_TakeFood(Challenge* challenge);
void CrazyDave_Free(App* app);
void Challenge_InitLevel(Challenge* challenge);
void Challenge_PointerCleared(Challenge* challenge);
bool ZenGarden_IsFull(Garden* garden, bool withPlantsLyingAbout);
void Challenge_Start(Challenge* challenge);
void Challenge_Update(Challenge* challenge);
void ZenGarden_Update(Garden* garden);
void CrazyDave_Update(App* app);
void Challenge_SetAllowedZombies(Challenge* challenge);

// under the pointer and at a click
void ZenGarden_UseHeldTool(Garden* garden, int tool, int x, int y);
bool ZenGarden_PlantThirsty(Garden* garden, Plant* plant);
bool ZenGarden_WantsChocolate(Garden* garden, Plant* plant);
GridItem* ZenGarden_FindSnail(Garden* garden);
bool ZenGarden_SnailHasChocolate(Garden* garden);
void ZenGarden_OpenStore(Garden* garden);
void TreeOfWisdom_Click(Challenge* challenge, int x, int y);
bool TreeOfWisdom_HitTest(Challenge* challenge, int x, int y, Hit* hit);
bool TreeOfWisdom_CanFeed(Challenge* challenge);
void TreeOfWisdom_OpenStore(Challenge* challenge);
void Challenge_SlotHandle(Rect* handle, Challenge* challenge);
bool Beghouled_EndDrag(Challenge* challenge);
bool Challenge_MouseMove(Challenge* challenge, int x, int y);
void Plant_LaunchCob(Plant* plant, int x, int y);
void Zombie_ShowMustache(Zombie* zombie, bool on);
bool Zombie_SpeedNow(Zombie* zombie);
void Zombie_ChooseWalkAnimation(Zombie* zombie, int mixing);
void App_RemoveBoard(App* app);
void App_StartMode(App* app, Mode mode, bool looksForSaved);
void GameApp_ShowOptionsDialog(App* app, bool fromMenu);
void App_LeaveToMenu(App* app);
ORIGINAL(0x45B550, void, App_ReportIngame, (App* app), REG(eax, 0))
ORIGINAL(0x550B00, void, Widget_MouseUpCounted, (Board* board, int x, int y, int clicks), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x550B90, void, Widget_MouseMove, (Board* board, int x, int y), STACK(2) STACK(1) REG(ecx, 0))
void PlantPool_Clear(Pool<Plant>* pool);
void ProjectilePool_Clear(Pool<Projectile>* pool);
ORIGINAL(0x550A80, void, Widget_MouseDownCounted, (Board* board, int x, int y, int clicks), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
bool Challenge_Click(Challenge* challenge, Hit* hit, int x, int y, int clicks);
void SeedChooser_EndLawnView(SeedChooser* chooser);
void Intro_AfterLost(Intro* intro);
ORIGINAL(0x441370, void, Intro_MouseDown, (Intro* intro), STACK(0))
ORIGINAL(0x4417F0, void, Intro_KeyDown, (Intro* intro, int key), STACK(1) STACK(0))
void Board_ClickWithPlant(Board* board, int x, int y, int button);
void SeedPacket_Click(Packet* packet);
void Board_AimCannon(Plant* cannon, int x, int y);
void ZenGarden_NextGarden(Garden* garden);
void TreeOfWisdom_Leave(Challenge* challenge);
void VaseBreaker_TalkBetweenRounds(Challenge* challenge);
void ZenGarden_ClickDave(Garden* garden);
bool App_CanPause(App* app);
ORIGINAL(0x455330, void, PauseDialog_Show, (App* app), STACK(0))
void Board_TypedCheat(Board* board, int key);
PlantKind Challenge_ArtPlant(Challenge* challenge, int row, int column);
void IZombie_ClickWithZombie(Challenge* challenge, int x, int y, int clicks);
void Zombiquarium_ClickPacket(Challenge* challenge, Packet* packet);
void Beghouled_ClickUpgrade(Challenge* challenge, Packet* packet);
Text* Plant_Name(Text* result, PlantKind type, PlantKind copied);
Text* Text_ReplaceName(Text* result, const Text* in, const char* name, const Text* by);
void ZenGarden_MovePlant(Garden* garden, Plant* plant, int column, int row);
void ZenGarden_PlacePottedPlant(Garden* garden, int x, int y);
void Plant_SetAsleep(Plant* plant, bool asleep);
ORIGINAL(0x5A12E0, int, Image_GetHeight, (void* picture), REG(ecx, 0))
bool Input_TypedMatches(TypedWord* word, char key);
bool App_Tree1000(App* app);
bool App_Tree500(App* app);
bool App_Tree100(App* app);
void Zombie_WalkIntoHouse(Zombie* zombie);
void Intro_StartLosing(Intro* intro);
ORIGINAL(0x470430, void, Player_Save, (Player* player), STACK(0))
Text* Text_FormatCount(Text* result, int count, const char* one, const char* many);
ORIGINAL(0x69FD92, void*, Memory_New, (unsigned size), STACK(0))
ORIGINAL(0x45DDF0, void*, GameOverDialog_Construct, (void* dialog, Text* text, int hasButton), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x47B660, void, Reanim_EnsureLoaded, (int kind, int early), STACK(1) STACK(0))
int Reanim_TrackNumber(Animation* animation, const char* track);
void ToolTip_SetBody(ToolTip* tip, const Text* text);
void ToolTip_SetHeading(ToolTip* tip, const Text* text);
void ToolTip_SetWarning(ToolTip* tip, const Text* text);
ORIGINAL(0x528E00, void, ToolTip_CalculateSize, (ToolTip* tip), REG(ecx, 0))
bool Challenge_ToolTip(Challenge* challenge, int x, int y);
bool Button_IsUsable(Button* button);
bool App_KnowsAlmanac(App* app);
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatWord, (Text* result, const char* pattern, const char* word), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x422110, void, ZombiePool_Clear, (Pool<Zombie>* pool), REG(edi, 0))

// One sound of a group, a little higher or lower each time where the group says so.
inline void PlayGroup(const App& app, int group) {
    if (app.mute) return;
    const float range = g_soundKinds[group].pitchRange;
    Sound_Play(app.sounds, group, range != 0 ? RandomFloatBelow(range) : 0.0f);
}
}  // namespace pvzre
