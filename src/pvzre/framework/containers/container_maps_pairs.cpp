// Maps whose keys are pairs, and maps from strings to strings.
#include "game_maps.h"

namespace pvzre::containers {
SymbolMap* SymbolMap_Construct(SymbolMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x6185D0, 8, SymbolMap_Construct, ecx, s0, s1)
SymbolMap* SymbolMap_MakeHead(SymbolMap* map) { map->MakeHead(); return map; }
REPLACE(0x61D480, 0, SymbolMap_MakeHead, ecx)
SymbolMap::Node* SymbolMap_NewHead() { return SymbolMap::NewHead(); }
REPLACE(0x621C00, 0, SymbolMap_NewHead, ecx)
SymbolMap::Node* SymbolMap_NewNode(SymbolMap::Node* left, SymbolMap::Node* parent, SymbolMap::Node* right, const SymbolMap::Value* value, bool isBlack) { return SymbolMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x621D70, 20, SymbolMap_NewNode, s0, s1, s2, s3, s4)
void SymbolMap_FreeAll(SymbolMap* map) { map->FreeAll(); }
REPLACE_VOID(0x618E10, 0, SymbolMap_FreeAll, ecx)
void SymbolMap_Clear(SymbolMap* map) { map->Clear(); }
REPLACE_VOID(0x621A40, 0, SymbolMap_Clear, ecx)
void SymbolMap_FreeBelow(SymbolMap::Node* node) { SymbolMap::FreeBelow(node); }
REPLACE_VOID(0x625490, 4, SymbolMap_FreeBelow, s0)
SymbolMap::Place* SymbolMap_Insert(SymbolMap* map, SymbolMap::Place* result, bool isLeft, SymbolMap::Node* where, const SymbolMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x61D4F0, 16, SymbolMap_Insert, ecx, s0, s1, s2, s3)
SymbolMap::Added* SymbolMap_Add(SymbolMap* map, SymbolMap::Added* result, const SymbolMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x61D0A0, 8, SymbolMap_Add, ecx, s0, s1)
SymbolMap::Place* SymbolMap_AddNear(SymbolMap* map, SymbolMap::Place* result, SymbolMap::Place guess, const SymbolMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x618670, 16, SymbolMap_AddNear, ecx, s0, s1, s2, s3)
SymbolMap::Node* SymbolMap_LowerBound(SymbolMap* map, const SymbolMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x618D70, 4, SymbolMap_LowerBound, ecx, s0)
SymbolMap::Place* SymbolMap_FindPlace(SymbolMap* map, SymbolMap::Place* result, const SymbolMap::Key* key) { *result = map->PlaceOf(map->LowerBound(*key)); return result; }
REPLACE(0x614830, 8, SymbolMap_FindPlace, ecx, s0, s1)
void* SymbolMap_FindOrAdd(SymbolMap* map, const SymbolMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x614690, 4, SymbolMap_FindOrAdd, ecx, s0)
SymbolMap::Place* SymbolMap_Erase(SymbolMap* map, SymbolMap::Place* result, SymbolMap::Place place) { return map->Erase(result, place); }
REPLACE(0x621480, 12, SymbolMap_Erase, ecx, s0, s1, s2)
SymbolMap::Place* SymbolMap_EraseRange(SymbolMap* map, SymbolMap::Place* result, SymbolMap::Place first, SymbolMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x61D300, 20, SymbolMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void SymbolMap_Next(SymbolMap::Place* place) { place->Next(); }
REPLACE_VOID(0x6228B0, 0, SymbolMap_Next, ecx)
void SymbolMap_Previous(SymbolMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x61E0C0, 0, SymbolMap_Previous, ecx)
void SymbolMap_RotateLeft(SymbolMap* map, SymbolMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x621AA0, 4, SymbolMap_RotateLeft, ecx, s0)
void SymbolMap_RotateRight(SymbolMap* map, SymbolMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x621B50, 4, SymbolMap_RotateRight, ecx, s0)

SymbolLineMap* SymbolLineMap_Construct(SymbolLineMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x618F20, 8, SymbolLineMap_Construct, ecx, s0, s1)
SymbolLineMap* SymbolLineMap_MakeHead(SymbolLineMap* map) { map->MakeHead(); return map; }
REPLACE(0x61DC90, 0, SymbolLineMap_MakeHead, ecx)
SymbolLineMap::Node* SymbolLineMap_NewHead() { return SymbolLineMap::NewHead(); }
REPLACE(0x622610, 0, SymbolLineMap_NewHead, ecx)
SymbolLineMap::Node* SymbolLineMap_NewNode(SymbolLineMap::Node* left, SymbolLineMap::Node* parent, SymbolLineMap::Node* right, const SymbolLineMap::Value* value, bool isBlack) { return SymbolLineMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x622780, 20, SymbolLineMap_NewNode, s0, s1, s2, s3, s4)
void SymbolLineMap_FreeAll(SymbolLineMap* map) { map->FreeAll(); }
REPLACE_VOID(0x619760, 0, SymbolLineMap_FreeAll, ecx)
void SymbolLineMap_Clear(SymbolLineMap* map) { map->Clear(); }
REPLACE_VOID(0x622450, 0, SymbolLineMap_Clear, ecx)
void SymbolLineMap_FreeBelow(SymbolLineMap::Node* node) { SymbolLineMap::FreeBelow(node); }
REPLACE_VOID(0x625520, 4, SymbolLineMap_FreeBelow, s0)
SymbolLineMap::Place* SymbolLineMap_Insert(SymbolLineMap* map, SymbolLineMap::Place* result, bool isLeft, SymbolLineMap::Node* where, const SymbolLineMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x61DD00, 16, SymbolLineMap_Insert, ecx, s0, s1, s2, s3)
SymbolLineMap::Added* SymbolLineMap_Add(SymbolLineMap* map, SymbolLineMap::Added* result, const SymbolLineMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x61D8B0, 8, SymbolLineMap_Add, ecx, s0, s1)
SymbolLineMap::Place* SymbolLineMap_AddNear(SymbolLineMap* map, SymbolLineMap::Place* result, SymbolLineMap::Place guess, const SymbolLineMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x618FC0, 16, SymbolLineMap_AddNear, ecx, s0, s1, s2, s3)
SymbolLineMap::Node* SymbolLineMap_LowerBound(SymbolLineMap* map, const SymbolLineMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x6196C0, 4, SymbolLineMap_LowerBound, ecx, s0)
SymbolLineMap::Place* SymbolLineMap_FindPlace(SymbolLineMap* map, SymbolLineMap::Place* result, const SymbolLineMap::Key* key) { *result = map->PlaceOf(map->LowerBound(*key)); return result; }
REPLACE(0x614AF0, 8, SymbolLineMap_FindPlace, ecx, s0, s1)
void* SymbolLineMap_FindOrAdd(SymbolLineMap* map, const SymbolLineMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x614880, 4, SymbolLineMap_FindOrAdd, ecx, s0)
SymbolLineMap::Place* SymbolLineMap_Erase(SymbolLineMap* map, SymbolLineMap::Place* result, SymbolLineMap::Place place) { return map->Erase(result, place); }
REPLACE(0x621E90, 12, SymbolLineMap_Erase, ecx, s0, s1, s2)
SymbolLineMap::Place* SymbolLineMap_EraseRange(SymbolLineMap* map, SymbolLineMap::Place* result, SymbolLineMap::Place first, SymbolLineMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x61DB10, 20, SymbolLineMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void SymbolLineMap_Next(SymbolLineMap::Place* place) { place->Next(); }
REPLACE_VOID(0x622980, 0, SymbolLineMap_Next, ecx)
void SymbolLineMap_Previous(SymbolLineMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x61E1B0, 0, SymbolLineMap_Previous, ecx)
void SymbolLineMap_RotateLeft(SymbolLineMap* map, SymbolLineMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x6224B0, 4, SymbolLineMap_RotateLeft, ecx, s0)
void SymbolLineMap_RotateRight(SymbolLineMap* map, SymbolLineMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x622560, 4, SymbolLineMap_RotateRight, ecx, s0)

SharedImageMap* SharedImageMap_Construct(SharedImageMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E6170, 8, SharedImageMap_Construct, ecx, s0, s1)
SharedImageMap* SharedImageMap_MakeHead(SharedImageMap* map) { map->MakeHead(); return map; }
REPLACE(0x5EACE0, 0, SharedImageMap_MakeHead, ecx)
SharedImageMap::Node* SharedImageMap_NewHead() { return SharedImageMap::NewHead(); }
REPLACE(0x5EE690, 0, SharedImageMap_NewHead, ecx)
SharedImageMap::Node* SharedImageMap_NewNode(SharedImageMap::Node* left, SharedImageMap::Node* parent, SharedImageMap::Node* right, const SharedImageMap::Value* value, bool isBlack) { return SharedImageMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5EAD50, 20, SharedImageMap_NewNode, s0, s1, s2, s3, s4)
void SharedImageMap_FreeAll(SharedImageMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5E6730, 0, SharedImageMap_FreeAll, ecx)
void SharedImageMap_Clear(SharedImageMap* map) { map->Clear(); }
REPLACE_VOID(0x5EE630, 0, SharedImageMap_Clear, ecx)
void SharedImageMap_FreeBelow(SharedImageMap::Node* node) { SharedImageMap::FreeBelow(node); }
REPLACE_VOID(0x5F2300, 4, SharedImageMap_FreeBelow, s0)
void SharedImageMap_DestroyValue(SharedImageMap::Node* node) { std::destroy_at(&node->value); }
REPLACE_VOID(0x5F34E0, 0, SharedImageMap_DestroyValue, s0)
SharedImageMap::Place* SharedImageMap_Insert(SharedImageMap* map, SharedImageMap::Place* result, bool isLeft, SharedImageMap::Node* where, const SharedImageMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5E6210, 16, SharedImageMap_Insert, ecx, s0, s1, s2, s3)
SharedImageMap::Added* SharedImageMap_Add(SharedImageMap* map, SharedImageMap::Added* result, const SharedImageMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5E2C10, 8, SharedImageMap_Add, ecx, s0, s1)
SharedImageMap::Place* SharedImageMap_Erase(SharedImageMap* map, SharedImageMap::Place* result, SharedImageMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5E2E30, 12, SharedImageMap_Erase, ecx, s0, s1, s2)
SharedImageMap::Place* SharedImageMap_EraseRange(SharedImageMap* map, SharedImageMap::Place* result, SharedImageMap::Place first, SharedImageMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5EAB60, 20, SharedImageMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void SharedImageMap_Next(SharedImageMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5EC060, 0, SharedImageMap_Next, ecx)
void SharedImageMap_Previous(SharedImageMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5F02F0, 0, SharedImageMap_Previous, ecx)
void SharedImageMap_RotateLeft(SharedImageMap* map, SharedImageMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5E65D0, 4, SharedImageMap_RotateLeft, ecx, s0)
void SharedImageMap_RotateRight(SharedImageMap* map, SharedImageMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5E6680, 4, SharedImageMap_RotateRight, ecx, s0)

WideStringMap* WideStringMap_Construct(WideStringMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E6AC0, 8, WideStringMap_Construct, ecx, s0, s1)
WideStringMap* WideStringMap_MakeHead(WideStringMap* map) { map->MakeHead(); return map; }
REPLACE(0x5EB370, 0, WideStringMap_MakeHead, ecx)
WideStringMap::Node* WideStringMap_NewHead() { return WideStringMap::NewHead(); }
REPLACE(0x5EEFB0, 0, WideStringMap_NewHead, ecx)
WideStringMap::Node* WideStringMap_NewNode(WideStringMap::Node* left, WideStringMap::Node* parent, WideStringMap::Node* right, const WideStringMap::Value* value, bool isBlack) { return WideStringMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5EB5C0, 20, WideStringMap_NewNode, s0, s1, s2, s3, s4)
void WideStringMap_FreeAll(WideStringMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5E6FB0, 0, WideStringMap_FreeAll, ecx)
void WideStringMap_Clear(WideStringMap* map) { map->Clear(); }
REPLACE_VOID(0x5EEF50, 0, WideStringMap_Clear, ecx)
void WideStringMap_FreeBelow(WideStringMap::Node* node) { WideStringMap::FreeBelow(node); }
REPLACE_VOID(0x5F2360, 4, WideStringMap_FreeBelow, s0)
void WideStringMap_DestroyValue(WideStringMap::Node* node) { std::destroy_at(&node->value); }
REPLACE_VOID(0x5F3830, 0, WideStringMap_DestroyValue, s0)
WideStringMap::Place* WideStringMap_Insert(WideStringMap* map, WideStringMap::Place* result, bool isLeft, WideStringMap::Node* where, const WideStringMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5E6B60, 16, WideStringMap_Insert, ecx, s0, s1, s2, s3)
WideStringMap::Added* WideStringMap_Add(WideStringMap* map, WideStringMap::Added* result, const WideStringMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5E3520, 8, WideStringMap_Add, ecx, s0, s1)
WideStringMap::Place* WideStringMap_Erase(WideStringMap* map, WideStringMap::Place* result, WideStringMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5EE820, 12, WideStringMap_Erase, ecx, s0, s1, s2)
WideStringMap::Place* WideStringMap_EraseRange(WideStringMap* map, WideStringMap::Place* result, WideStringMap::Place first, WideStringMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5EB270, 20, WideStringMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void WideStringMap_Next(WideStringMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5F26A0, 0, WideStringMap_Next, ecx)
void WideStringMap_Previous(WideStringMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5F1BC0, 0, WideStringMap_Previous, ecx)
void WideStringMap_RotateLeft(WideStringMap* map, WideStringMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5EB3E0, 4, WideStringMap_RotateLeft, ecx, s0)
void WideStringMap_RotateRight(WideStringMap* map, WideStringMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5EB4D0, 4, WideStringMap_RotateRight, ecx, s0)

StringMap* StringMap_ConstructCopy(StringMap* map, const StringMap* other) { map->ConstructCopy(*other); return map; }
REPLACE(0x5BDB10, 4, StringMap_ConstructCopy, ecx, s0)
StringMap::Node* StringMap_NewNode(StringMap::Node* left, StringMap::Node* parent, StringMap::Node* right, const StringMap::Value* value, bool isBlack) { return StringMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5C3D70, 20, StringMap_NewNode, s0, s1, s2, s3, s4)
void StringMap_CopyAll(StringMap* map, const StringMap* other) { map->CopyAll(*other); }
REPLACE_VOID(0x5C0290, 4, StringMap_CopyAll, ecx, s0)
StringMap::Node* StringMap_CopyBelow(StringMap* map, const StringMap::Node* node, StringMap::Node* parent) { return map->CopyBelow(node, parent); }
REPLACE(0x5C3C40, 8, StringMap_CopyBelow, ecx, s0, s1)
StringMap::Place* StringMap_Insert(StringMap* map, StringMap::Place* result, bool isLeft, StringMap::Node* where, const StringMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5C0350, 16, StringMap_Insert, ecx, s0, s1, s2, s3)
StringMap::Added* StringMap_Add(StringMap* map, StringMap::Added* result, const StringMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5BDBE0, 8, StringMap_Add, ecx, s0, s1)
StringMap::Place* StringMap_AddNear(StringMap* map, StringMap::Place* result, StringMap::Place guess, const StringMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x617AD0, 16, StringMap_AddNear, ecx, s0, s1, s2, s3)
StringMap::Place* StringMap_Find(StringMap* map, StringMap::Place* result, const StringMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x6142B0, 8, StringMap_Find, ecx, s0, s1)
void* StringMap_FindOrAdd(StringMap* map, const StringMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x6140E0, 4, StringMap_FindOrAdd, ecx, s0)
StringMap* StringMap_Assign(StringMap* map, const StringMap* other) { map->Assign(*other); return map; }
REPLACE(0x614240, 4, StringMap_Assign, ecx, s0)
StringMap::Node* StringMap_LowerBound(StringMap* map, const StringMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x61CBB0, 4, StringMap_LowerBound, ecx, s0)
void StringMap_Previous(StringMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5C7FD0, 0, StringMap_Previous, ecx)
}  // namespace pvzre::containers
