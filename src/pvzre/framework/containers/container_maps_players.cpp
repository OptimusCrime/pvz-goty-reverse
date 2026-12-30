// The map of the players, in the order of their names; its records are so large that each copies itself.
#include "game_maps.h"

namespace pvzre::containers {
PlayerMap* GamePlayerMap_Construct(PlayerMap* map) { map->Construct(); return map; }
REPLACE(0x473CD0, 4, GamePlayerMap_Construct, s0)
PlayerMap::Node* GamePlayerMap_NewHead() { return PlayerMap::NewHead(); }
REPLACE(0x474540, 0, GamePlayerMap_NewHead, eax)
PlayerMap::Node* GamePlayerMap_NewNode(PlayerMap::Node* left, PlayerMap::Node* parent, PlayerMap::Node* right, const PlayerMap::Value* value) { return PlayerMap::NewNode(left, parent, right, *value, false); }
REPLACE(0x474430, 16, GamePlayerMap_NewNode, s0, s1, s2, s3)
void GamePlayerMap_FreeAll(PlayerMap* map) { map->FreeAll(); }
REPLACE_VOID(0x4742A0, 0, GamePlayerMap_FreeAll, esi)
void GamePlayerMap_Destruct(PlayerMap* map) { map->Destruct(); }
REPLACE_VOID(0x471C90, 4, GamePlayerMap_Destruct, s0)
void GamePlayerMap_FreeBelow(PlayerMap::Node* node) { PlayerMap::FreeBelow(node); }
REPLACE_VOID(0x473F70, 4, GamePlayerMap_FreeBelow, s0)
PlayerMap::Place* GamePlayerMap_Insert(PlayerMap* map, PlayerMap::Place* result, bool isLeft, PlayerMap::Node* where, const PlayerMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x473FF0, 12, GamePlayerMap_Insert, edi, s0, s1, ecx, s2)
PlayerMap::Added* GamePlayerMap_Add(PlayerMap* map, PlayerMap::Added* result, const PlayerMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x473490, 12, GamePlayerMap_Add, s0, s1, s2)
PlayerMap::Place* GamePlayerMap_AddNear(PlayerMap* map, PlayerMap::Place* result, PlayerMap::Place guess, const PlayerMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x473D50, 16, GamePlayerMap_AddNear, ebx, s0, s2, s3, s1)
PlayerMap::Place* GamePlayerMap_Find(PlayerMap* map, PlayerMap::Place* result, const PlayerMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x473970, 8, GamePlayerMap_Find, esi, s0, s1)
PlayerMap::Node* GamePlayerMap_LowerBound(PlayerMap* map, const PlayerMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x4743C0, 4, GamePlayerMap_LowerBound, eax, s0)
PlayerMap::Place* GamePlayerMap_Erase(PlayerMap* map, PlayerMap::Place* result, PlayerMap::Place place) { return map->Erase(result, place); }
REPLACE(0x4735E0, 16, GamePlayerMap_Erase, s0, s1, s2, s3)
PlayerMap::Place* GamePlayerMap_EraseRange(PlayerMap* map, PlayerMap::Place* result, PlayerMap::Place first, PlayerMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x4742E0, 20, GamePlayerMap_EraseRange, eax, s0, s1, s2, s3, s4)
void GamePlayerMap_Next(PlayerMap::Place* place) { place->Next(); }
REPLACE_VOID(0x4744D0, 0, GamePlayerMap_Next, esi)
void GamePlayerMap_Previous(PlayerMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x474580, 0, GamePlayerMap_Previous, esi)
void GamePlayerMap_RotateLeft(PlayerMap* map, PlayerMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x4741B0, 4, GamePlayerMap_RotateLeft, s0, ecx)
void GamePlayerMap_RotateRight(PlayerMap* map, PlayerMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x474240, 4, GamePlayerMap_RotateRight, s0, ecx)
PlayerMap::Node* GamePlayerMap_FirstBelow(PlayerMap::Node* node) { return FirstBelow(node); }
REPLACE(0x474220, 0, GamePlayerMap_FirstBelow, eax)
PlayerMap::Node* GamePlayerMap_LastBelow(PlayerMap::Node* node) { return LastBelow(node); }
REPLACE(0x474200, 0, GamePlayerMap_LastBelow, eax)

PlayerMap::Value* PlayerEntry_Copy(PlayerMap::Value* room, const PlayerMap::Value* other) { return new (room) PlayerMap::Value(*other); }
REPLACE(0x474610, 4, PlayerEntry_Copy, s0, ecx)
PlayerMap::Value* PlayerEntry_Make(PlayerMap::Value* room, const String* name, const PlayerRecord* player) { new (&room->key) String(*name); new (&room->value) PlayerRecord(*player); return room; }
REPLACE(0x473A20, 12, PlayerEntry_Make, s0, s1, s2)
void PlayerEntry_Destroy(PlayerMap::Value* entry) { std::destroy_at(entry); }
REPLACE_VOID(0x472CD0, 0, PlayerEntry_Destroy, esi)
void* PlayerNode_Allocate(Size count) { return Allocate<PlayerMap::Node>(count); }
REPLACE(0x474670, 0, PlayerNode_Allocate, ecx)
}  // namespace pvzre::containers
