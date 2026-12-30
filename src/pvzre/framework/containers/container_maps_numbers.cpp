// Sets and maps with numbers and letters for keys: every copy the compiler made of their functions.
#include "game_maps.h"

namespace pvzre::containers {
NumberSet* NumberSet_Construct(NumberSet* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5BF3F0, 8, NumberSet_Construct, ecx, s0, s1)
NumberSet* NumberSet_MakeHead(NumberSet* map) { map->MakeHead(); return map; }
REPLACE(0x5C2B70, 0, NumberSet_MakeHead, ecx)
NumberSet::Node* NumberSet_NewHead() { return NumberSet::NewHead(); }
REPLACE(0x5C5880, 0, NumberSet_NewHead, ecx)
NumberSet::Node* NumberSet_NewNode(NumberSet::Node* left, NumberSet::Node* parent, NumberSet::Node* right, const NumberSet::Value* value, bool isBlack) { return NumberSet::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5C2050, 20, NumberSet_NewNode, s0, s1, s2, s3, s4)
void NumberSet_FreeAll(NumberSet* map) { map->FreeAll(); }
REPLACE_VOID(0x5BEE80, 0, NumberSet_FreeAll, ecx)
void NumberSet_Clear(NumberSet* map) { map->Clear(); }
REPLACE_VOID(0x5F1CE0, 0, NumberSet_Clear, ecx)
void NumberSet_FreeBelow(NumberSet::Node* node) { NumberSet::FreeBelow(node); }
REPLACE_VOID(0x5F2580, 4, NumberSet_FreeBelow, s0)
NumberSet::Place* NumberSet_Insert(NumberSet* map, NumberSet::Place* result, bool isLeft, NumberSet::Node* where, const NumberSet::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5BF490, 16, NumberSet_Insert, ecx, s0, s1, s2, s3)
NumberSet::Added* NumberSet_Add(NumberSet* map, NumberSet::Added* result, const NumberSet::Value* value) { return map->Add(result, *value); }
REPLACE(0x5BCBF0, 8, NumberSet_Add, ecx, s0, s1)
NumberSet::Place* NumberSet_Find(NumberSet* map, NumberSet::Place* result, const NumberSet::Key* key) { return map->Find(result, *key); }
REPLACE(0x5E2B30, 8, NumberSet_Find, ecx, s0, s1)
NumberSet::Node* NumberSet_LowerBound(NumberSet* map, const NumberSet::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5EAAF0, 4, NumberSet_LowerBound, ecx, s0)
NumberSet::Bounds* NumberSet_BoundsOf(NumberSet* map, NumberSet::Bounds* result, const NumberSet::Key* key) { *result = map->BoundsOf(*key); return result; }
REPLACE(0x5C2A10, 8, NumberSet_BoundsOf, ecx, s0, s1)
NumberSet::Place* NumberSet_Erase(NumberSet* map, NumberSet::Place* result, NumberSet::Place place) { return map->Erase(result, place); }
REPLACE(0x5BC3D0, 12, NumberSet_Erase, ecx, s0, s1, s2)
NumberSet::Place* NumberSet_EraseRange(NumberSet* map, NumberSet::Place* result, NumberSet::Place first, NumberSet::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5C1ED0, 20, NumberSet_EraseRange, ecx, s0, s1, s2, s3, s4)
int NumberSet_EraseKey(NumberSet* map, const NumberSet::Key* key) { return map->EraseKey(*key); }
REPLACE(0x5BCE10, 4, NumberSet_EraseKey, ecx, s0)
void NumberSet_Next(NumberSet::Place* place) { place->Next(); }
REPLACE_VOID(0x5C2EC0, 0, NumberSet_Next, ecx)
void NumberSet_Previous(NumberSet::Place* place) { place->Previous(); }
REPLACE_VOID(0x5C5A10, 0, NumberSet_Previous, ecx)
void NumberSet_RotateLeft(NumberSet* map, NumberSet::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5C2BE0, 4, NumberSet_RotateLeft, ecx, s0)
void NumberSet_RotateRight(NumberSet* map, NumberSet::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5BEDD0, 4, NumberSet_RotateRight, ecx, s0)

IdSet* IdSet_Construct(IdSet* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E96D0, 8, IdSet_Construct, ecx, s0, s1)
IdSet::Added* IdSet_Add(IdSet* map, IdSet::Added* result, const IdSet::Value* value) { return map->Add(result, *value); }
REPLACE(0x5E52B0, 8, IdSet_Add, ecx, s0, s1)

LetterMap* LetterMap_Construct(LetterMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5C0D90, 8, LetterMap_Construct, ecx, s0, s1)
LetterMap* LetterMap_MakeHead(LetterMap* map) { map->MakeHead(); return map; }
REPLACE(0x5C4580, 0, LetterMap_MakeHead, ecx)
LetterMap::Node* LetterMap_NewHead() { return LetterMap::NewHead(); }
REPLACE(0x5C7260, 0, LetterMap_NewHead, ecx)
LetterMap::Node* LetterMap_NewNode(LetterMap::Node* left, LetterMap::Node* parent, LetterMap::Node* right, const LetterMap::Value* value, bool isBlack) { return LetterMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5C47C0, 20, LetterMap_NewNode, s0, s1, s2, s3, s4)
void LetterMap_FreeAll(LetterMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5C11F0, 0, LetterMap_FreeAll, ecx)
void LetterMap_Clear(LetterMap* map) { map->Clear(); }
REPLACE_VOID(0x5C7200, 0, LetterMap_Clear, ecx)
void LetterMap_FreeBelow(LetterMap::Node* node) { LetterMap::FreeBelow(node); }
REPLACE_VOID(0x5C8130, 4, LetterMap_FreeBelow, s0)
LetterMap::Place* LetterMap_Insert(LetterMap* map, LetterMap::Place* result, bool isLeft, LetterMap::Node* where, const LetterMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5C0E30, 16, LetterMap_Insert, ecx, s0, s1, s2, s3)
LetterMap::Added* LetterMap_Add(LetterMap* map, LetterMap::Added* result, const LetterMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5BE1D0, 8, LetterMap_Add, ecx, s0, s1)
LetterMap::Place* LetterMap_Find(LetterMap* map, LetterMap::Place* result, const LetterMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x5BE3F0, 8, LetterMap_Find, ecx, s0, s1)
LetterMap::Node* LetterMap_LowerBound(LetterMap* map, const LetterMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5C45F0, 4, LetterMap_LowerBound, ecx, s0)
LetterMap::Place* LetterMap_Erase(LetterMap* map, LetterMap::Place* result, LetterMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5C6C60, 12, LetterMap_Erase, ecx, s0, s1, s2)
LetterMap::Place* LetterMap_EraseRange(LetterMap* map, LetterMap::Place* result, LetterMap::Place first, LetterMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5C4400, 20, LetterMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void LetterMap_Next(LetterMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5C5470, 0, LetterMap_Next, ecx)
void LetterMap_Previous(LetterMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5C7DC0, 0, LetterMap_Previous, ecx)
void LetterMap_RotateLeft(LetterMap* map, LetterMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5C4660, 4, LetterMap_RotateLeft, ecx, s0)
void LetterMap_RotateRight(LetterMap* map, LetterMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5C4710, 4, LetterMap_RotateRight, ecx, s0)

IntMap* IntMap_Construct(IntMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x61BF70, 8, IntMap_Construct, ecx, s0, s1)
IntMap* IntMap_MakeHead(IntMap* map) { map->MakeHead(); return map; }
REPLACE(0x6210D0, 0, IntMap_MakeHead, ecx)
IntMap::Node* IntMap_NewHead() { return IntMap::NewHead(); }
REPLACE(0x625300, 0, IntMap_NewHead, ecx)
void IntMap_FreeAll(IntMap* map) { map->FreeAll(); }
REPLACE_VOID(0x61C010, 0, IntMap_FreeAll, ecx)
void IntMap_Clear(IntMap* map) { map->Clear(); }
REPLACE_VOID(0x5E2760, 0, IntMap_Clear, ecx)
void IntMap_FreeBelow(IntMap::Node* node) { IntMap::FreeBelow(node); }
REPLACE_VOID(0x5E59F0, 4, IntMap_FreeBelow, s0)
IntMap::Place* IntMap_Insert(IntMap* map, IntMap::Place* result, bool isLeft, IntMap::Node* where, const IntMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5E5A40, 16, IntMap_Insert, ecx, s0, s1, s2, s3)
IntMap::Added* IntMap_Add(IntMap* map, IntMap::Added* result, const IntMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5E2540, 8, IntMap_Add, ecx, s0, s1)
IntMap::Place* IntMap_Find(IntMap* map, IntMap::Place* result, const IntMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x5E27C0, 8, IntMap_Find, ecx, s0, s1)
IntMap::Node* IntMap_LowerBound(IntMap* map, const IntMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5EA820, 4, IntMap_LowerBound, ecx, s0)
IntMap::Place* IntMap_Erase(IntMap* map, IntMap::Place* result, IntMap::Place place) { return map->Erase(result, place); }
REPLACE(0x616560, 12, IntMap_Erase, ecx, s0, s1, s2)
IntMap::Place* IntMap_EraseRange(IntMap* map, IntMap::Place* result, IntMap::Place first, IntMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x620F50, 20, IntMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void IntMap_Next(IntMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5F1030, 0, IntMap_Next, ecx)
void IntMap_Previous(IntMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5F0200, 0, IntMap_Previous, ecx)
void IntMap_RotateLeft(IntMap* map, IntMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5E5E00, 4, IntMap_RotateLeft, ecx, s0)
void IntMap_RotateRight(IntMap* map, IntMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5F0F80, 4, IntMap_RotateRight, ecx, s0)

NumberMap::Node* NumberMap_NewNode(NumberMap::Node* left, NumberMap::Node* parent, NumberMap::Node* right, const NumberMap::Value* value, bool isBlack) { return NumberMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5C3B50, 20, NumberMap_NewNode, s0, s1, s2, s3, s4)
NumberMap::Added* NumberMap_Add(NumberMap* map, NumberMap::Added* result, const NumberMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x616340, 8, NumberMap_Add, ecx, s0, s1)
NumberMap::Place* NumberMap_Find(NumberMap* map, NumberMap::Place* result, const NumberMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x616B00, 8, NumberMap_Find, ecx, s0, s1)
NumberMap::Node* NumberMap_LowerBound(NumberMap* map, const NumberMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x621140, 4, NumberMap_LowerBound, ecx, s0)

FallingMap::Added* FallingMap_AddAlways(FallingMap* map, FallingMap::Added* result, const FallingMap::Value* value) { return map->AddAlways(result, *value); }
REPLACE(0x5E8B10, 8, FallingMap_AddAlways, ecx, s0, s1)
}  // namespace pvzre::containers
