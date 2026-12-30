// The copies in the game itself, compiled with optimisation: their arguments lie in registers. Numbers for keys.
#include "game_maps.h"

namespace pvzre::containers {
NumberMap* GameNumberMap_Construct(NumberMap* map) { map->Construct(); return map; }
REPLACE(0x4465C0, 0, GameNumberMap_Construct, esi)
NumberMap* GameNumberMap_ConstructAgain(NumberMap* map) { map->Construct(); return map; }
REPLACE(0x4468B0, 4, GameNumberMap_ConstructAgain, s0)
void GameNumberMap_FreeAll(NumberMap* map) { map->FreeAll(); }
REPLACE_VOID(0x446CE0, 0, GameNumberMap_FreeAll, esi)
void GameNumberMap_Destruct(NumberMap* map) { map->Destruct(); }
REPLACE_VOID(0x4462A0, 4, GameNumberMap_Destruct, s0)
void GameNumberMap_DestructAgain(NumberMap* map) { map->Destruct(); }
REPLACE_VOID(0x44B5B0, 0, GameNumberMap_DestructAgain, ecx)
NumberMap::Node* GameNumberMap_NewHead() { return NumberMap::NewHead(); }
REPLACE(0x4476E0, 0, GameNumberMap_NewHead, eax)
NumberMap::Node* GameNumberMap_NewNode(NumberMap::Node* left, NumberMap::Node* parent, NumberMap::Node* right, const NumberMap::Value* value) { return NumberMap::NewNode(left, parent, right, *value, false); }
REPLACE(0x447200, 12, GameNumberMap_NewNode, s0, s1, s2, esi)
void GameNumberMap_FreeBelow(NumberMap::Node* node) { NumberMap::FreeBelow(node); }
REPLACE_VOID(0x44BC70, 4, GameNumberMap_FreeBelow, s0)
NumberMap::Place* GameNumberMap_Insert(NumberMap* map, NumberMap::Place* result, bool isLeft, NumberMap::Node* where, const NumberMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x446AF0, 16, GameNumberMap_Insert, edi, s0, s1, s2, s3)
NumberMap::Added* GameNumberMap_Add(NumberMap* map, NumberMap::Added* result, const NumberMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x446680, 8, GameNumberMap_Add, ebx, s0, s1)
NumberMap::Place* GameNumberMap_AddNear(NumberMap* map, NumberMap::Place* result, NumberMap::Place guess, const NumberMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x446920, 16, GameNumberMap_AddNear, eax, s0, s2, s3, s1)
void* GameNumberMap_FindOrAdd(NumberMap* map, const NumberMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x4465D0, 4, GameNumberMap_FindOrAdd, ebx, s0)
NumberMap::Place* GameNumberMap_Find(NumberMap* map, NumberMap::Place* result, const NumberMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x44BBE0, 8, GameNumberMap_Find, edi, s0, s1)
NumberMap::Place* GameNumberMap_Erase(NumberMap* map, NumberMap::Place* result, NumberMap::Place place) { return map->Erase(result, place); }
REPLACE(0x447410, 16, GameNumberMap_Erase, s0, s1, s2, s3)
NumberMap::Place* GameNumberMap_EraseRange(NumberMap* map, NumberMap::Place* result, NumberMap::Place first, NumberMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x447120, 20, GameNumberMap_EraseRange, eax, s0, s1, s2, s3, s4)
void GameNumberMap_Next(NumberMap::Place* place) { place->Next(); }
REPLACE_VOID(0x4477B0, 0, GameNumberMap_Next, esi)
void GameNumberMap_Previous(NumberMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x447820, 0, GameNumberMap_Previous, esi)
void GameNumberMap_RotateLeft(NumberMap* map, NumberMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x44BEA0, 4, GameNumberMap_RotateLeft, s0, ecx)
void GameNumberMap_RotateRight(NumberMap* map, NumberMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x447720, 4, GameNumberMap_RotateRight, s0, ecx)
NumberMap::Node* GameNumberMap_LastBelow(NumberMap::Node* node) { return LastBelow(node); }
REPLACE(0x4479E0, 0, GameNumberMap_LastBelow, eax)
void* GameNumberMap_IsHead(NumberMap::Node* node) { return &node->isHead; }
REPLACE(0x523150, 0, GameNumberMap_IsHead, eax)

IntMap* GameIntMap_Construct(IntMap* map) { map->Construct(); return map; }
REPLACE(0x446D30, 4, GameIntMap_Construct, s0)
IntMap* GameIntMap_ConstructAgain(IntMap* map) { map->Construct(); return map; }
REPLACE(0x44BAD0, 0, GameIntMap_ConstructAgain, ecx)
IntMap::Node* GameIntMap_NewHead() { return IntMap::NewHead(); }
REPLACE(0x44BEF0, 0, GameIntMap_NewHead, eax)
IntMap::Node* GameIntMap_NewNode(IntMap::Node* left, IntMap::Node* parent, IntMap::Node* right, const IntMap::Value* value) { return IntMap::NewNode(left, parent, right, *value, false); }
REPLACE(0x447770, 12, GameIntMap_NewNode, s0, s1, s2, esi)
IntMap::Place* GameIntMap_Insert(IntMap* map, IntMap::Place* result, bool isLeft, IntMap::Node* where, const IntMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x44BCB0, 16, GameIntMap_Insert, edi, s0, s1, s2, s3)
IntMap::Added* GameIntMap_Add(IntMap* map, IntMap::Added* result, const IntMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x447240, 8, GameIntMap_Add, ebx, s0, s1)
IntMap::Place* GameIntMap_AddNear(IntMap* map, IntMap::Place* result, IntMap::Place guess, const IntMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x446DA0, 16, GameIntMap_AddNear, eax, s0, s2, s3, s1)
void* GameIntMap_FindOrAdd(IntMap* map, const IntMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x446780, 4, GameIntMap_FindOrAdd, ebx, s0)

NumberMap::Added* GameNumberMap_AddAgain(NumberMap* map, NumberMap::Added* result, const NumberMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x44BAE0, 8, GameNumberMap_AddAgain, ebx, s0, s1)

MusicMap::Node* GameMusicMap_NewNode(MusicMap::Node* left, MusicMap::Node* parent, MusicMap::Node* right, const MusicMap::Value* value) { return MusicMap::NewNode(left, parent, right, *value, false); }
REPLACE(0x462140, 16, GameMusicMap_NewNode, s0, s1, s2, s3)
MusicMap::Place* GameMusicMap_Insert(MusicMap* map, MusicMap::Place* result, bool isLeft, MusicMap::Node* where, const MusicMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x461EB0, 12, GameMusicMap_Insert, edi, s0, s1, ecx, s2)
MusicMap::Added* GameMusicMap_Add(MusicMap* map, MusicMap::Added* result, const MusicMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x461C50, 8, GameMusicMap_Add, s0, ebx, s1)
MusicMap::Place* GameMusicMap_Find(MusicMap* map, MusicMap::Place* result, const MusicMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x461D50, 8, GameMusicMap_Find, edi, s0, s1)
void GameMusicMap_Previous(MusicMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x462190, 0, GameMusicMap_Previous, esi)
void GameMusicMap_RotateLeft(MusicMap* map, MusicMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x4620A0, 4, GameMusicMap_RotateLeft, s0, ecx)
void GameMusicMap_RotateRight(MusicMap* map, MusicMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x4620F0, 4, GameMusicMap_RotateRight, s0, ecx)
MusicMap::Node* GameMusicMap_LastBelow(MusicMap::Node* node) { return LastBelow(node); }
REPLACE(0x462210, 0, GameMusicMap_LastBelow, eax)
void* GameMusicMap_IsHead(MusicMap::Node* node) { return &node->isHead; }
REPLACE(0x461EA0, 0, GameMusicMap_IsHead, eax)
void* GameMusicMap_Colour(MusicMap::Node* node) { return &node->isBlack; }
REPLACE(0x462090, 0, GameMusicMap_Colour, eax)
MusicMap::Value* GameMusicMap_ValueAt(const MusicMap::Place* place) { return place->Get(); }
REPLACE(0x4739F0, 0, GameMusicMap_ValueAt, esi)

LetterRectMap::Node* GameLetterRectMap_NewNode(LetterRectMap::Node* left, LetterRectMap::Node* parent, LetterRectMap::Node* right, const LetterRectMap::Value* value, bool isBlack) { return LetterRectMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x523220, 16, GameLetterRectMap_NewNode, s0, s1, s2, esi, s3)
LetterRectMap::Place* GameLetterRectMap_Insert(LetterRectMap* map, LetterRectMap::Place* result, bool isLeft, LetterRectMap::Node* where, const LetterRectMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x522CC0, 16, GameLetterRectMap_Insert, edi, s0, s1, s2, s3)
LetterRectMap::Added* GameLetterRectMap_Add(LetterRectMap* map, LetterRectMap::Added* result, const LetterRectMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x522BC0, 8, GameLetterRectMap_Add, s0, ebx, s1)
LetterRectMap::Place* GameLetterRectMap_AddNear(LetterRectMap* map, LetterRectMap::Place* result, LetterRectMap::Place guess, const LetterRectMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x522530, 16, GameLetterRectMap_AddNear, eax, s0, s2, s3, s1)
void* GameLetterRectMap_FindOrAdd(LetterRectMap* map, const LetterRectMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x521D20, 8, GameLetterRectMap_FindOrAdd, s0, s1)
void GameLetterRectMap_Next(LetterRectMap::Place* place) { place->Next(); }
REPLACE_VOID(0x523430, 0, GameLetterRectMap_Next, esi)
LetterRectMap::Place* GameLetterRectMap_NextPlace(LetterRectMap::Place* place) { return place->Next(); }
REPLACE(0x523140, 0, GameLetterRectMap_NextPlace, eax)
void GameLetterRectMap_Previous(LetterRectMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5233B0, 0, GameLetterRectMap_Previous, esi)
void GameLetterRectMap_RotateLeft(LetterRectMap* map, LetterRectMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x523180, 4, GameLetterRectMap_RotateLeft, s0, ecx)
void GameLetterRectMap_RotateRight(LetterRectMap* map, LetterRectMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5231D0, 4, GameLetterRectMap_RotateRight, s0, ecx)
LetterRectMap::Node* GameLetterRectMap_FirstBelow(LetterRectMap::Node* node) { return FirstBelow(node); }
REPLACE(0x5234C0, 0, GameLetterRectMap_FirstBelow, eax)
LetterRectMap::Node* GameLetterRectMap_LastBelow(LetterRectMap::Node* node) { return LastBelow(node); }
REPLACE(0x5234A0, 0, GameLetterRectMap_LastBelow, eax)
void* GameLetterRectMap_IsHead(LetterRectMap::Node* node) { return &node->isHead; }
REPLACE(0x522BB0, 0, GameLetterRectMap_IsHead, eax)
void* GameLetterRectMap_Colour(LetterRectMap::Node* node) { return &node->isBlack; }
REPLACE(0x523170, 0, GameLetterRectMap_Colour, eax)
LetterRectMap::Node* GameLetterRectMap_Head(LetterRectMap* map) { return map->head; }
REPLACE(0x522EC0, 0, GameLetterRectMap_Head, eax)
void* GameLetterRectMap_Root(LetterRectMap* map) { return &map->Root(); }
REPLACE(0x523160, 0, GameLetterRectMap_Root, eax)
void* GameLetterRectMap_Last(LetterRectMap* map) { return &map->Last(); }
REPLACE(0x523070, 0, GameLetterRectMap_Last, eax)
}  // namespace pvzre::containers
