#pragma once
// What the files about zombies share: functions of the original that they call and that are not rewritten yet (in a namespace of their own),
// our own ones by name, and small helpers.
#include "game/board_walk.h"
#include "game/tables.h"
#include "replace.h"
#include <initializer_list>

namespace pvzre {
// Where the parts of a zombie are drawn, seen from its place.
struct BodyPlace { int headX, headY, neckY; float bodyY, x, y, clip; };  // clip: below this it is cut off, kNoClip nowhere
constexpr float kNoClip = -200;
struct FacePart;      // zombie_face.cpp
struct WeightedSpot { int column, row, weight; };
struct SoundRow { int sound; float pitch; int rest[11]; };
static_assert(sizeof(SoundRow) == 0x34);
inline SoundRow*& g_soundRows = *reinterpret_cast<SoundRow**>(0x731C90);
struct TrackFrame { float x, y; float rest[9]; };
struct TrackData { const char* name; TrackFrame* frames; int count; };

namespace zombies {
// Random numbers, sound, particles
ORIGINAL(0x6052F0, int, RandomBelow, (int limit), STACK(0))
ORIGINAL(0x605310, float, RandomFloatBelow, (float limit), STACK(0))
ORIGINAL(0x5271E0, Particles*, Effects_AddParticles, (void* particles, float x, float y, int drawOrder, int kind), STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x526DB0, void, Particles_ScaleAll, (Particles* particles, float size), STACK(1) REG(edx, 0))
ORIGINAL(0x526CE0, void, ParticleSystem_SetColour, (Particles* particles, const int* colour, const char* emitter), STACK(1) STACK(0) REG(ebx, 2))
ORIGINAL(0x526D50, void, Particles_SetExtraDraw, (Particles* particles, int on), REG(esi, 0) REG(edx, 1))
// Animations
ORIGINAL(0x47ABA0, void, Reanim_TrackPictureMatrix, (Animation* animation, int track, float* matrix), STACK(2) STACK(0) REG(eax, 1))
ORIGINAL(0x526D80, void, Particles_SetImage, (Particles* particles, void* picture), REG(edx, 0) REG(esi, 1))
// Board and other areas
ORIGINAL(0x45BC00, bool, Achievements_Unlock, (const int* which, App* app, const bool* show), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x405F00, void, String_FromC, (Text* text, const char* from), STACK(1) REG(ecx, 0))
ORIGINAL(0x401AE0, void, String_Free, (Text* text), REG(ecx, 0))
ORIGINAL(0x4219D0, Zombie*, ZombiePool_Allocate, (Pool<Zombie>* pool), REG(esi, 0))
ORIGINAL(0x46E890, float, Math_Atan2, (float y, float x), STACK(1) STACK(0))
ORIGINAL(0x59FBE0, void, Graphics_ClipRect, (Graphics* g, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x47B660, void, Reanim_EnsureLoaded, (int kind, int early), STACK(1) STACK(0))
ORIGINAL(0x405DD0, void, String_AssignLetters, (Text* text, const char* letters, int length), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x422000, void, String_AppendLetters, (Text* text, const char* letters, int length), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x69FD0A, void, Crt_Delete, (void* block), STACK(0))
ORIGINAL(0x533DC0, FacePart*, Zombatar_ChosenPart, (const int* face, const int* choice), REG(ecx, 0) REG(eax, 1))
ORIGINAL(0x5209C0, void, Matrix_FromScaleAngle, (float* matrix, float x, float y, float angle, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x520D90, void, Image_DrawScaled, (void* picture, Graphics* g, float x, float y, float scaleX, float scaleY), STACK(5) STACK(4) STACK(3) STACK(2) REG(edi, 0) REG(esi, 1))
ORIGINAL(0x51F8B0, WeightedSpot*, WeightedPick_Grid, (WeightedSpot* list, int count), REG(edi, 1) STACK(0))
}  // namespace zombies
// Written elsewhere.
void Sound_Play(SoundVoices* sounds, int kind, float pitch);
void Sound_Release(SoundVoices* sounds, int kind);
void App_PlaySoundGroup(App* app, int kind);
void App_PlaySound(App* app, int kind, float pitch);
Particles* App_AddParticles(App* app, float x, float y, int order, int kind);
void Board_StopEffects(Board* board, int kind);
void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group);
void Reanim_SetTrackGroup(Animation* animation, const char* track, int group);
bool Reanim_HasTrack(Animation* animation, const char* track);
int Reanim_TrackNumber(Animation* animation, const char* track);
void Reanim_SetTrackRange(Animation* animation, const char* name, int* first, int* count);
bool Reanim_PassedTime(Animation* animation, float time);
void Reanim_PlayAndStart(Animation* animation, const char* track, int loop, int mixing, float rate);
void Reanim_Free(Animation* animation);
float Reanim_GroundSpeed(Animation* animation);
Animation* Attachment_FirstReanim(std::uint32_t* attached);
void Attachment_Free(Attachment* attachment);
void Attachment_UpdateAtPlace(std::uint32_t* attached, float x, float y);
void Reanim_SetPart(Animation* animation, const char* track);
bool Reanim_ShowsTrack(Animation* animation, const char* track);
bool Reanim_Wheelie2Shown(Animation* animation);
AttachedPart* Reanim_AttachParticles(Animation* animation, const char* track, Particles* maybe, float x, float y);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
void App_FreeReanim(App* app, std::uint32_t id);
AttachedPart* Attachment_Create(std::uint32_t* attached, int kind, std::uint32_t id, float x, float y);
AttachedPart* Attachment_AddParticles(std::uint32_t* attached, Particles* maybe, float x, float y);
void Attachment_EndParticlesOfKind(std::uint32_t* attached, int kind);
void Attachment_FreeKind115(std::uint32_t* attached);
bool Board_MowersPay(Board* board);
void Board_DropReward(Board* board, int x, int y, int times);
Coin* Board_AddCoin(Board* board, int x, int y, int type, int way);
bool Board_IsPlainNight(Board* board);
bool Board_EnemyWithHeadLeft(Board* board);
void Board_RemoveAllOtherZombies(Board* board);
void Board_LevelWon(Board* board);
bool VaseBreaker_LastRound(Board* board);
bool VaseBreaker_AllDone(Challenge* challenge);
void Challenge_RoundPresent(Challenge* challenge, int column, int row);
bool App_ModeWon(App* app, Mode mode);
int App_TrophiesMissing(App* app);
float Board_GroundHeight(Board* board, int row, float x);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
void Plant_Remove(Plant* plant);
void Plant_Squish(Plant* plant);
bool Board_IsEnding(Board* board);
void Board_ZombieGotThrough(Board* board, Zombie* zombie);
GridItem* IZombie_ZombieAtBrain(Challenge* challenge, Zombie* zombie);
void IZombie_FlattenBrain(Challenge* challenge, GridItem* brain);
bool IZombie_EatBrain(Challenge* challenge, Zombie* zombie);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
Plant* Board_PotAt(Board* board, int column, int row);
bool Board_ShovelLesson(Intro* intro);
void Plant_DoSpecial(Plant* plant);
void Beghouled_PlantEaten(Challenge* challenge, Plant* plant);
void Message_Show(Message* message, const Text* text, int style);
void Board_KillPlantsInRadius(Board* board, int x, int y);
int Board_KillInRadius(Board* board, int row, int x, int y, int radius, int rows, bool burn, int flags);
void Board_BurnRow(Board* board, int row);
GridItem* Board_AddLadder(Board* board, int column, int row);
int Board_PickRow(Board* board, ZombieKind type);
Plant* Board_AddPlant(Board* board, int column, int row, PlantKind type, PlantKind copied);
bool Board_BungeeAt(Board* board, int column, int row);
Plant* Board_UmbrellaAt(Board* board, int column, int row);
Projectile* Board_AddProjectile(Board* board, int x, int y, int order, int row, ShotKind type);
Projectile* ProjectilePool_Allocate(Pool<Projectile>* pool);
void Projectile_Initialise(Projectile* shot, int x, int y, int order, int row, ShotKind type);
void Plant_SpikesWear(Plant* plant);
void GridItem_Remove(GridItem* item);
Zombie* Board_AddZombie(Board* board, ZombieKind type, int row, int wave);
void LawnMower_Crush(Mower* mower);
void Reanim_Update(Animation* animation);
void Reanim_SetPictureOfTrack(Animation* animation, const char* track, void* picture);
void Reanim_ColourAttached(Animation* animation);
void Reanim_AttachMatrix(Animation* animation, float* matrix, int track);
void Reanim_AttachTo(Animation* child, Animation* owner, const char* track);
AttachedPart* Attachment_AddReanim(std::uint32_t* attached, Animation* animation, float x, float y);
float Curve_BetweenF(CurveKind curve, float start, float end, float now, float from, float to);
bool Board_IsBigWave(Board* board, int wave);
void IZombie_SunForPlant(Challenge* challenge, Plant* plant);
void VaseBreaker_OpenVase(Challenge* challenge, GridItem* vase);
void VaseBreaker_OpenNearby(Challenge* challenge, int x, int y);
float Curve_BetweenTimes(int start, int end, int now, float from, float to, CurveKind curve);
void Reanim_PlayTrack(Animation* animation, int mixing);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void Attachment_DetachById(std::uint32_t* attached);
using namespace zombies;

// zombie_basics.cpp and other files that were there before
float Random_Between(float from, float to);
int Board_CountZombies(Board* board);
int Board_CountSunPlants(Board* board);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
bool Board_SurvivalGoesOn(Board* board);
bool Board_LastStandGoesOn(Board* board);
bool Board_HasRoof(Board* board);
int Board_PixelToColumn(Board* board, int x, int y);
int Board_PixelToColumnMin0(Board* board, int x, int y);
bool Board_RowInUse(Board* board, int row);
bool Board_IsWater(Board* board, int column, int row);
GridItem* Board_GridItemAt(Board* board, int type, int column, int row);
Rect* Plant_HitBox(Rect* box, Plant* plant);
bool Zombie_DancersMissing(Zombie* zombie);
bool Zombie_IsBouncing(Zombie* zombie);
bool Zombie_IsFlying(Zombie* zombie);
bool Zombie_IsDying(Zombie* zombie);
bool Zombie_IsOnBoard(Zombie* zombie);
bool Zombie_IsHeld(Zombie* zombie);
bool Zombie_IsSlowed(Zombie* zombie);
bool Zombie_WalksRight(Zombie* zombie);
bool Zombie_HasGarlicFace(Zombie* zombie);
int Zombie_BobsledPosition(Zombie* zombie);
void Zombie_UpdateClimb(Zombie* zombie);
int Zombie_BodyStage(Zombie* zombie);
int Zombie_ShieldStage(Zombie* zombie);
int Zombie_HeadItemStage(Zombie* zombie);
int Zombie_DanceFrame(Zombie* zombie);
bool Zombie_FitsWaterRow(ZombieKind type);
// zombie_tracks.cpp
void Zombie_HideTrack(Zombie* zombie, const char* track, int group);
void Zombie_SetTrackPicture(Zombie* zombie, const char* track);
void Zombie_ShowArms(Animation* animation, bool behindDoor);
void Zombie_RestoreArm(Zombie* zombie, bool behindDoor);
void Zombie_ShowWater(Zombie* zombie, const char* track, bool on);
void Zombie_SetSpeedOfAnimation(Zombie* zombie, float rate);
void Zombie_SetReanimSpeed(Zombie* zombie, float rate);
void Zombie_SetAnimationSpeed(Zombie* zombie);
void Zombie_PlayTrack(Zombie* zombie, const char* track, int loop, int mixing, float rate);
void Zombie_StartWalkAnimation(Zombie* zombie);
void Zombie_ChooseWalkAnimation(Zombie* zombie, int mixing);
void Zombie_ShowGarlicFace(Zombie* zombie, bool on);
void Zombie_StopHatAnimation(Zombie* zombie, bool goOn);
void Zombie_ScaleParticles(Zombie* zombie, Particles* maybe);
void Zombie_CopyScale53e0c0(Zombie* zombie, Particles* maybe);
void Zombie_HideArms(Zombie* zombie);
void Zombie_HidePole(Zombie* zombie);
void Zombie_ClearShield(Zombie* zombie);
void Zombie_StartEating(Zombie* zombie);
void Zombie_StopEating(Zombie* zombie);
// zombie_places.cpp
bool Zombie_OnRaisedGround(Zombie* zombie);
float Zombie_PosYForRow(Zombie* zombie, int row);
void Zombie_PlaceEffects(BodyPlace* place, Zombie* zombie);
Rect* Zombie_HitBox(Rect* box, Zombie* zombie);
Rect* Zombie_BiteBox(Rect* box, Zombie* zombie);
bool Zombie_IsPulledUnder(Zombie* zombie);
bool Zombie_SpikeHeld(Zombie* zombie);
bool Zombie_SpeedNow(Zombie* zombie);
float Zombie_XAfter(Zombie* zombie, float updates);
bool Zombie_CanBeTarget(Zombie* zombie, int flags);
void Zombie_IntroRoofOffset(Zombie* zombie);
void Zombie_UpdateHeightState(Zombie* zombie);
void Zombie_UpdateFalling(Zombie* zombie);
void Zombie_UpdateFallingBodies(Zombie* zombie);
void Zombie_ClimbLadder(Zombie* zombie);
// zombie_conditions.cpp
bool Zombie_CanBeSlowed(Zombie* zombie);
bool Zombie_CanBeFrozen(Zombie* zombie);
void Zombie_SlowDown(Zombie* zombie, bool longer);
void Zombie_EndSlowDown(Zombie* zombie);
void Zombie_Freeze(Zombie* zombie);
void Zombie_EndFreeze(Zombie* zombie);
void Zombie_Hold(Zombie* zombie);
void Zombie_EndHold(Zombie* zombie);
void Zombie_StartLoop(Zombie* zombie);
void Zombie_Release(Zombie* zombie);
void Zombie_TakeDamage(Zombie* zombie, int flags, int damage);
// zombie_ends.cpp
void Zombie_RemoveBobsledTeam(Zombie* zombie);
void Zombie_BurnBobsledTeam(Zombie* zombie);
void Zombie_DropCarriedPlant(Zombie* zombie);
void Zombie_RemoveCarried(Zombie* zombie);
void Zombie_DieWithLoot(Zombie* zombie);
void Zombie_FreeWithAttachment(Zombie* zombie);
// zombie_damage.cpp
void Zombie_DropShield(Zombie* zombie, int flags);
int Zombie_DamageShield(Zombie* zombie, int damage, int flags);
void Zombie_DropHeadItem(Zombie* zombie, int flags);
int Zombie_DamageHeadItem(Zombie* zombie, int damage, int flags);
void Zombie_DamageBody(Zombie* zombie, int damage, int flags);
void Zombie_DieFromDamage(Zombie* zombie, int flags);
void Zombie_DropHead(Zombie* zombie, int flags);
void Zombie_DropArm(Zombie* zombie, int flags);
void Zombie_LosePogo(Zombie* zombie, int flags);
void Zombie_BobsledCrash(Zombie* zombie);
void Zombie_DestroyZamboni(Zombie* zombie, int flags);
void Zombie_DestroyCatapult(Zombie* zombie, int flags);
// zombie_dying.cpp
Particles* Zombie_AttachParticles(Zombie* zombie, int x, int y, int kind);
Animation* Zombie_AttachReanim(Zombie* zombie, int kind, int x, int y);
void Zombie_TrackPosition(Zombie* zombie, const char* track, float* x, float* y);
void Zombie_PlayDeath(Zombie* zombie, int flags);
void Zombie_MowDown(Zombie* zombie);
void Zombie_Burn(Zombie* zombie);
void Zombie_UpdateState3(Zombie* zombie);
void Zombie_UpdateDying(Zombie* zombie);
bool Zombie_DropFinalReward(Zombie* zombie);
void Zombie_DropLoot(Zombie* zombie);
void Zombie_Remove(Zombie* zombie);
void Zombie_DropFlowers(Zombie* zombie);
void Zombie_ShowShield(Zombie* zombie);
// zombie_eating.cpp; why it looks for a plant:
enum { kEats = 0, kCrushes = 1, kLeaps = 2, kSetsLadder = 3 };
bool Zombie_CanEatPlant(Zombie* zombie, Plant* plant, int why);
Plant* Zombie_FindPlantInFront(Zombie* zombie, int why);
Zombie* Zombie_FindZombieToEat(Zombie* zombie);
void Zombie_SquishAt(Zombie* zombie, int column, int row, int why);
void Zombie_CrushPlantAhead(Zombie* zombie);
void Zombie_UpdateEating(Zombie* zombie);
void Zombie_Splash(Zombie* zombie, bool goesIn);
void Zombie_CheckEating(Zombie* zombie);
void Zombie_TurnToOurSide(Zombie* zombie);
void Zombie_EatPlant(Plant* plant, Zombie* zombie);
void Zombie_BiteZombie(Zombie* zombie, Zombie* bitten);
void Zombie_Bite(Zombie* zombie);
void Zombie_ShowBite(Zombie* zombie);
// zombie_kinds.cpp: what each type does in an update
void Zombie_FlyingEnds(Zombie* zombie, int flags);
void Zombie_RiseStep(Zombie* zombie);
int Zombie_DanceTrack(Zombie* zombie);
void Zombie_UpdateNewspaper(Zombie* zombie);
void Zombie_UpdateLadder(Zombie* zombie);
void Zombie_UpdateBalloon(Zombie* zombie);
void Zombie_UpdateJackInTheBox(Zombie* zombie);
void Zombie_UpdateThrownImp(Zombie* zombie);
void Zombie_UpdateGargantuar(Zombie* zombie);
void Zombie_UpdateDigger(Zombie* zombie);
void Zombie_UpdatePoleVaulter(Zombie* zombie);
void Zombie_UpdateType18(Zombie* zombie);
// zombie_dancers.cpp
std::uint32_t Zombie_SummonBackupDancer(Zombie* zombie, int row, int x);
void Zombie_SummonBackupDancers(Zombie* zombie);
void Zombie_UpdateDancer(Zombie* zombie);
void Zombie_BackupDancerRises(Zombie* zombie);
// zombie_water.cpp
void Zombie_UpdateDolphinRider(Zombie* zombie);
void Zombie_UpdateSnorkel(Zombie* zombie);
bool Zombie_AquariumFindFood(Zombie* zombie);
void Zombie_UpdateAquarium(Zombie* zombie);
// zombie_vehicles.cpp
void* Zombie_CatapultPole(Animation* animation);
Plant* Zombie_CatapultFindTarget(Zombie* zombie);
void Zombie_CatapultThrow(Zombie* zombie, Plant* target);
void Zombie_UpdateCatapult(Zombie* zombie);
void Zombie_UpdateZamboni(Zombie* zombie);
void Zombie_UpdateBobsled(Zombie* zombie);
// zombie_heads.cpp
void Zombie_UpdatePeaHead(Zombie* zombie);
void Zombie_UpdateJalapenoHead(Zombie* zombie);
void Zombie_UpdateGatlingHead(Zombie* zombie);
void Zombie_UpdateSquashHead(Zombie* zombie);
// zombie_bungee.cpp
int Zombie_BungeeSquareTaken(Zombie* zombie);
void Zombie_BungeePickTarget(Zombie* zombie, int onlyColumn);
void Zombie_BungeeCarry(Zombie* zombie, int column, int row, Zombie* carried);
void Zombie_BungeeGrab(Zombie* zombie);
void Zombie_BungeeLiftPlant(Zombie* zombie);
void Zombie_BungeeLand(Zombie* zombie);
void Zombie_UpdateType20(Zombie* zombie);
// zombie_new.cpp
void Zombie_Initialise(Zombie* zombie, int row, ZombieKind type, bool otherFace, Zombie* parent, int wave);
// zombie_face.cpp
void Zombie_HideFaceTracks(Zombie* zombie, App* app);
void Zombie_ApplyZombatar(Zombie* zombie, App* app, const int* face);
// zombie_shape.cpp
void Zombie_UpdateAnimation(Zombie* zombie);
void Zombie_WalkIntoHouse(Zombie* zombie);
void Zombie_HideParts(Animation* animation, ZombieKind type);
void Zombie_SetUpReanim(Zombie* zombie);
Animation* Zombie_LoadReanim(Zombie* zombie, int kind);
void Zombie_PreloadReanim(ZombieKind type);
void Zombie_RiseFromGrave(Zombie* zombie, int column, int row);
void Zombie_HideWater538b50(Zombie* zombie);
void Zombie_SetTrackFlags(Zombie* zombie, const char* track);
void Zombie_HeadPosition(Zombie* zombie, const BodyPlace* place, Graphics* g);
// zombie_looks.cpp
void Zombie_ShowMustache(Zombie* zombie, bool on);
void Zombie_ShowGlasses(Zombie* zombie, bool on);
void Zombie_LosePickaxe(Zombie* zombie);
void Zombie_AppearSound(Zombie* zombie);
bool Zombie_HasShadow(Zombie* zombie);
bool Zombie_ClipAtDoor(Zombie* zombie, Graphics* g);
// boss_acts.cpp, boss_ball.cpp, boss_life.cpp
void Boss_StartWaiting(Zombie* boss);
void Boss_StartVan(Zombie* boss);
void Boss_VanHits(Zombie* boss);
void Boss_StartSpawn(Zombie* boss);
void Boss_AddZombieOnRow(Zombie* boss);
void Boss_Stomp(Zombie* boss);
bool Boss_StompArea(Zombie* boss, int row);
void Boss_StompHits(Zombie* boss);
void Boss_StartBungees(Zombie* boss);
void Boss_AddBungee(Zombie* boss);
void Boss_BungeesLeave(Zombie* boss);
bool Boss_BungeesGone(Zombie* boss);
void Boss_HeadEnter(Zombie* boss);
void Boss_ShootHead(Zombie* boss);
void Boss_MeltIceBall(Zombie* boss);
void Boss_PutOutFireBall(Zombie* boss);
void Boss_BreathEffect(Zombie* boss);
void Boss_MakeBall(Zombie* boss);
void Boss_RollBall(Zombie* boss);
void Boss_StartDefeat(Zombie* boss);
void Boss_Defeated(Zombie* boss);
void Boss_ShowDamage(Zombie* boss, bool on);
void Boss_Construct(Zombie* boss);
void Zombie_UpdateType25(Zombie* zombie);
// zombie_update.cpp
void Zombie_Walk(Zombie* zombie);
void Zombie_UpdateWalk(Zombie* zombie);
void Zombie_UpdateByType(Zombie* zombie);
void Zombie_UpdateAlive(Zombie* zombie);
void Zombie_UpdateFrame(Zombie* zombie);
void Zombie_UpdateGarlic(Zombie* zombie);
void Zombie_CheckGotThrough(Zombie* zombie);
void Zombie_TurnBackType19(Zombie* zombie);

// The zombie's own animation, if it is still there; Surely: without asking, where the original does not ask either.
inline Animation* BodyOf(const Zombie* zombie) { return FindAnimation(*zombie->app, zombie->animation); }
inline Animation* SurelyAnimation(const App* app, std::uint32_t id) { return &app->effects->animations->block[id & 0xFFFF]; }
inline Animation* SurelyBodyOf(const Zombie* zombie) { return SurelyAnimation(zombie->app, zombie->animation); }
inline AnimationTrack& TrackOf(Animation* animation, const char* name) { return animation->tracks[Reanim_TrackNumber(animation, name)]; }
// Track names do not mind upper and lower case.
inline bool SameName(const char* a, const char* b) {
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; };
    while (*a && lower(*a) == lower(*b)) ++a, ++b;
    return lower(*a) == lower(*b);
}
// What damage does besides hurting.
enum DamageFlags { kPastShield = 1, kThroughShield = 2, kChills = 4, kNoFlash = 8, kNothingFlies = 16, kPunctures = 32 };
inline bool IsGiant(ZombieKind type) { return type == ZombieKind::Giant || type == ZombieKind::RedEyedGiant; }
// Particles at a spot seen from a zombie's place, drawn above it.
inline Particles* ParticlesNear(Zombie* z, double x, double y, int kind) { return App_AddParticles(z->app, static_cast<float>(z->x + x), static_cast<float>(z->y + y), z->drawOrder + 1, kind); }
inline float FramesPerSecond(const Animation* a) { return a->data->rate; }
// A sound with its own small change of pitch.
inline void PlayVaried(const App* app, int kind) {
    if (app->mute) return;
    const float limit = g_soundRows[kind].pitch;
    Sound_Play(app->sounds, kind, limit != 0 ? RandomFloatBelow(limit) : 0.0f);
}
constexpr int kLayerZombies = 303004, kLayerInFront = 305000;  // drawing order within a row
inline int RowOrder(int row, int layer) { return row * 10000 + layer; }
inline void ShakeBoard(Board* board, int x, int y) { board->shakeTime = 12; board->shakeX = x; board->shakeY = y; }
// Out of the global random numbers: one in five gets the other face.
inline Zombie* NewZombieIn(Board* board, int row, ZombieKind type, int wave) {
    if (board->zombies.live >= board->zombies.capacity - 1) return nullptr;
    const bool otherFace = RandomBelow(5) == 0;
    Zombie* z = ZombiePool_Allocate(&board->zombies);
    Zombie_Initialise(z, row, type, otherFace, nullptr, wave);
    return z;
}
inline Zombie* NewZombie(Board* board, ZombieKind type, int wave) { return NewZombieIn(board, Board_PickRow(board, type), type, wave); }
inline bool IsRoof(const Board* board) { return board->scene == Scene::Roof || board->scene == Scene::RoofNight; }
// It can still be taken or shot at: a squash that leaps, a flat plant and one in the air can not.
inline bool StandsThere(const Plant& p) { return !(p.type == PlantKind::Squash && p.state >= 5 && p.state <= 7) && !p.flat && p.carried != 2 && !p.gone; }
// The plants of a square; none outside the lawn and in the bowling levels.
inline PlantsOn PlantsOf(Board* board, int column, int row) {
    PlantsOn on{};
    if (column >= 0 && column <= 8 && row >= 0 && row <= 5 && (!IsNutLevel(*board->app) || Board_ShovelLesson(board->intro))) Board_PlantsAt(&on, board, column, row);
    return on;
}
inline Plant* TopOf(const PlantsOn& on) { return on.over ? on.over : on.plant ? on.plant : on.around ? on.around : on.under; }
// From a zombie into the water: a splash of its own size, drops and a sound.
inline void SplashAt(const Zombie* z, int x, int dropsX) {
    constexpr int kSplash = 32, kDrops = 22;
    Animation* a = App_AddReanim(z->app, static_cast<float>(z->place.x + x), static_cast<float>(z->place.y + 73), z->drawOrder + 1, kSplash);
    a->scaleX = 1.2f;
    a->scaleY = 0.8f;
    App_AddParticles(z->app, static_cast<float>(z->place.x + dropsX), static_cast<float>(z->place.y + 115), z->drawOrder + 1, kDrops);
}
// Starts a part at once, without mixing.
inline void StartPart(Animation* a, const char* part, float rate, int loop = 3) {
    a->rate = rate;
    a->at = 0;
    a->lastTime = -1;
    a->loop = loop;
    a->loops = 0;
    Reanim_SetTrackRange(a, part, &a->firstFrame, &a->frameCount);
}
inline bool IsSpikes(PlantKind type) { return IsOneOf(type, PlantKind::Spikeweed, PlantKind::Spikerock); }
inline bool HasPlantHead(const Zombie* z) { return z->type >= ZombieKind::PeaHead && z->type <= ZombieKind::TallNutHead; }
}  // namespace pvzre
