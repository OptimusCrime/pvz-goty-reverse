// The map from strings to lists of addresses, and two more ways to make a set of strings.
#include "game_lists.h"

namespace pvzre::containers {
StringListMap* StringListMap_Construct(StringListMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x61B140, 8, StringListMap_Construct, ecx, s0, s1)
StringListMap* StringListMap_MakeHead(StringListMap* map) { map->MakeHead(); return map; }
REPLACE(0x61FD80, 0, StringListMap_MakeHead, ecx)
StringListMap::Node* StringListMap_NewHead() { return StringListMap::NewHead(); }
REPLACE(0x624E10, 0, StringListMap_NewHead, ecx)
StringListMap::Node* StringListMap_NewNode(StringListMap::Node* left, StringListMap::Node* parent, StringListMap::Node* right, const StringListMap::Value* value, bool isBlack) { return StringListMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x624F80, 20, StringListMap_NewNode, s0, s1, s2, s3, s4)
void StringListMap_FreeAll(StringListMap* map) { map->FreeAll(); }
REPLACE_VOID(0x61B8F0, 0, StringListMap_FreeAll, ecx)
void StringListMap_Clear(StringListMap* map) { map->Clear(); }
REPLACE_VOID(0x624C50, 0, StringListMap_Clear, ecx)
void StringListMap_FreeBelow(StringListMap::Node* node) { StringListMap::FreeBelow(node); }
REPLACE_VOID(0x6257A0, 4, StringListMap_FreeBelow, s0)
StringListMap::Place* StringListMap_Insert(StringListMap* map, StringListMap::Place* result, bool isLeft, StringListMap::Node* where, const StringListMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x61FDF0, 16, StringListMap_Insert, ecx, s0, s1, s2, s3)
StringListMap::Added* StringListMap_Add(StringListMap* map, StringListMap::Added* result, const StringListMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x61F9E0, 8, StringListMap_Add, ecx, s0, s1)
StringListMap::Place* StringListMap_AddNear(StringListMap* map, StringListMap::Place* result, StringListMap::Place guess, const StringListMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x61B1E0, 16, StringListMap_AddNear, ecx, s0, s1, s2, s3)
void* StringListMap_FindOrAdd(StringListMap* map, const StringListMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x615EF0, 4, StringListMap_FindOrAdd, ecx, s0)
StringListMap::Node* StringListMap_LowerBound(StringListMap* map, const StringListMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x6201B0, 4, StringListMap_LowerBound, ecx, s0)
StringListMap::Place* StringListMap_FindPlace(StringListMap* map, StringListMap::Place* result, const StringListMap::Key* key) { *result = map->PlaceOf(map->LowerBound(*key)); return result; }
REPLACE(0x61B8A0, 8, StringListMap_FindPlace, ecx, s0, s1)
StringListMap::Place* StringListMap_Erase(StringListMap* map, StringListMap::Place* result, StringListMap::Place place) { return map->Erase(result, place); }
REPLACE(0x624690, 12, StringListMap_Erase, ecx, s0, s1, s2)
StringListMap::Place* StringListMap_EraseRange(StringListMap* map, StringListMap::Place* result, StringListMap::Place first, StringListMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x61FC00, 20, StringListMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void StringListMap_Next(StringListMap::Place* place) { place->Next(); }
REPLACE_VOID(0x625230, 0, StringListMap_Next, ecx)
void StringListMap_Previous(StringListMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x625140, 0, StringListMap_Previous, ecx)
void StringListMap_RotateLeft(StringListMap* map, StringListMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x624CB0, 4, StringListMap_RotateLeft, ecx, s0)
void StringListMap_RotateRight(StringListMap* map, StringListMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x624D60, 4, StringListMap_RotateRight, ecx, s0)

void StringListMap_DestroyPair(StringListMap::Value* pair) { std::destroy_at(pair); }
REPLACE_VOID(0x616C00, 0, StringListMap_DestroyPair, ecx)
StringSet* StringSet_Construct(StringSet* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x61A350, 8, StringSet_Construct, ecx, s0, s1)
StringSet* StringSet_ConstructAlone(StringSet* map) { map->Construct(); return map; }
REPLACE(0x6154F0, 0, StringSet_ConstructAlone, ecx)
}  // namespace pvzre::containers
