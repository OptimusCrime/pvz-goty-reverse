#pragma once
// Functions of the original that the plants and shots need and that are not rewritten yet. When one is, its line goes and ours is declared instead.
#include "game/definitions/definitions.h"
#include "game/effects/effects.h"
#include "framework/graphics/drawing.h"
#include "game/originals.h"
#include "game/tables.h"

namespace pvzre {

// Animations. "Play" mixes from the pose before for so many updates, "SetPart" starts a named part at its beginning.
void Reanim_PlayTrack(Animation* animation, int mixing);
void Reanim_SetPart(Animation* animation, const char* track);
void Reanim_SetTrackRange(Animation* animation, const char* name, int* first, int* count);
bool Reanim_HasTrack(Animation* animation, const char* track);
int Reanim_TrackNumber(Animation* animation, const char* track);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group);
void Reanim_SetTrackGroup(Animation* animation, const char* track, int group);
bool Reanim_PassedTime(Animation* animation, float time);
void Reanim_Free(Animation* animation);
void Reanim_ShowOnlyGlow(Animation* animation);
void Reanim_KeepUntilGone(Animation* animation, const char* maybe);
void Reanim_AttachTo(Animation* child, Animation* owner, const char* track);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
void App_FreeReanim(App* app, std::uint32_t id);

// Particles and what hangs on something.
Particles* App_AddParticles(App* app, float x, float y, int order, int kind);
void Attachment_Free(Attachment* attachment);

// Sounds and curves.
void App_PlaySoundGroup(App* app, int kind);
float Curve_SCurve(float at);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);

// The level and its mode.
bool App_IsZombiePuzzle(App* app);
bool App_IsNutLevel(App* app);
bool App_IsVasePuzzle(App* app);
bool Board_IsEnding(Board* board);
bool Board_CannonFitsAt(Board* board, int column, int row);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
Coin* Board_AddCoin(Board* board, int x, int y, CoinKind type, int way);
void Board_DropReward(Board* board, int x, int y, int times);
float Board_GroundHeight(Board* board, int row, float x);
void GridItem_Remove(GridItem* item);
bool Portal_TargetInReach(Challenge* challenge, Plant* plant, Zombie* zombie);
void IZombie_SunForPlant(Challenge* challenge, Plant* plant);
bool Seed_IsZombiePacket(PlantKind type);
bool Rect_NearCircle(const Rect* rect, int x, int y, int radius);

Plant* Board_PotAt(Board* board, int column, int row);
Plant* Board_AddPlantWithEffects(Board* board, int column, int row, PlantKind type, PlantKind copied);
Colour* Colour_Flash(Colour* result, int period, int now);
int Board_KillInRadius(Board* board, int row, int x, int y, int radius, int rows, bool burn, int flags);
void Board_BurnRow(Board* board, int row);
GridItem* Board_AddCrater(Board* board, int column, int row);
bool Board_UnlockAchievement(Board* board, int which);
bool Achievements_Unlock(const int* which, App* app, const bool* show);
Plant* Board_UmbrellaAt(Board* board, int column, int row);
int Board_CountGargantuars(Board* board);
Projectile* Board_AddProjectile(Board* board, int x, int y, int order, int row, ShotKind type);
bool App_IsFirstAdventure(App* app);
AttachedPart* Attachment_AddReanim(std::uint32_t* attached, Animation* animation, float x, float y);
AttachedPart* Attachment_AddParticles(std::uint32_t* attached, Particles* maybe, float x, float y);
void Attachment_UpdateAtPlace(std::uint32_t* attached, float x, float y);
void Attachment_Detach(Attachment* attachment);
void Attachment_FadeOutParticles(Attachment* attachment);
float Reanim_GroundSpeed(Animation* animation);
void Reanim_Update(Animation* animation);
Animation* Reanim_AddToPool(Pool<Animation>* pool, int kind, float x, float y, int drawOrder);
void Reanim_PlayAndStart(Animation* animation, const char* track, int loop, int mixing, float rate);
void Reanim_ColourAttached(Animation* animation);
Animation* Attachment_FirstReanim(std::uint32_t* attached);
float ZenGarden_PlantOffset(PlantKind type, float size);
PlantKind Board_PointerSeed(Board* board);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);

// Zombies.
Rect* Zombie_HitBox(Rect* box, Zombie* zombie);
bool Zombie_CanBeTarget(Zombie* zombie, int flags);
bool Zombie_IsPulledUnder(Zombie* zombie);
float Zombie_XAfter(Zombie* zombie, float updates);
void Zombie_Splash(Zombie* zombie, bool goesIn);
Animation* Zombie_AttachReanim(Zombie* zombie, int kind, int x, int y);
void Zombie_StopEating(Zombie* zombie);
void Zombie_Remove(Zombie* zombie);
void Zombie_DropLoot(Zombie* zombie);
void Zombie_TakeDamage(Zombie* zombie, int flags, int damage);
void Zombie_DieWithLoot(Zombie* zombie);
void Zombie_Freeze(Zombie* zombie);
void Zombie_EndFreeze(Zombie* zombie);
void Zombie_SetAnimationSpeed(Zombie* zombie);
void Zombie_Burn(Zombie* zombie);
void Boss_PutOutFireBall(Zombie* boss);
void Boss_MeltIceBall(Zombie* boss);
void Zombie_EndSlowDown(Zombie* zombie);
void Zombie_Hold(Zombie* zombie);
Particles* Zombie_AttachParticles(Zombie* zombie, int x, int y, int kind);
int Zombie_DamageShield(Zombie* zombie, int damage, int flags);
int Zombie_DamageHeadItem(Zombie* zombie, int damage, int flags);
void Zombie_ClearShield(Zombie* zombie);
void Zombie_HideTrack(Zombie* zombie, const char* track, int group);
void Zombie_SetTrackPicture(Zombie* zombie, const char* track);
void Zombie_ChooseWalkAnimation(Zombie* zombie, int mixing);
void Zombie_StartWalkAnimation(Zombie* zombie);
void Zombie_TrackPosition(Zombie* zombie, const char* track, float* x, float* y);
void Zombie_LosePogo(Zombie* zombie, int flags);
void Zombie_LosePickaxe(Zombie* zombie);
void Zombie_Release(Zombie* zombie);
}  // namespace pvzre
