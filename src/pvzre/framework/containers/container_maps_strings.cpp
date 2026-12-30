// Maps with strings for keys.
#include "game_maps.h"

namespace pvzre::containers {
StringIntMap::Node* StringIntMap_NewNode(StringIntMap::Node* left, StringIntMap::Node* parent, StringIntMap::Node* right, const StringIntMap::Value* value, bool isBlack) { return StringIntMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5C4C40, 20, StringIntMap_NewNode, s0, s1, s2, s3, s4)
void StringIntMap_FreeAll(StringIntMap* map) { map->FreeAll(); }
REPLACE_VOID(0x61BCD0, 0, StringIntMap_FreeAll, ecx)
void StringIntMap_Clear(StringIntMap* map) { map->Clear(); }
REPLACE_VOID(0x5C73D0, 0, StringIntMap_Clear, ecx)
void StringIntMap_FreeBelow(StringIntMap::Node* node) { StringIntMap::FreeBelow(node); }
REPLACE_VOID(0x5C8180, 4, StringIntMap_FreeBelow, s0)
StringIntMap::Place* StringIntMap_Insert(StringIntMap* map, StringIntMap::Place* result, bool isLeft, StringIntMap::Node* where, const StringIntMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5C1480, 16, StringIntMap_Insert, ecx, s0, s1, s2, s3)
StringIntMap::Added* StringIntMap_Add(StringIntMap* map, StringIntMap::Added* result, const StringIntMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5BE640, 8, StringIntMap_Add, ecx, s0, s1)
StringIntMap::Place* StringIntMap_Find(StringIntMap* map, StringIntMap::Place* result, const StringIntMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x5E3970, 8, StringIntMap_Find, ecx, s0, s1)
StringIntMap::Node* StringIntMap_LowerBound(StringIntMap* map, const StringIntMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5EB730, 4, StringIntMap_LowerBound, ecx, s0)
StringIntMap::Place* StringIntMap_Erase(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5BD320, 12, StringIntMap_Erase, ecx, s0, s1, s2)
StringIntMap::Place* StringIntMap_EraseRange(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place first, StringIntMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x620660, 20, StringIntMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void StringIntMap_Next(StringIntMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5C8260, 0, StringIntMap_Next, ecx)
void StringIntMap_Previous(StringIntMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5C7CD0, 0, StringIntMap_Previous, ecx)
void StringIntMap_RotateLeft(StringIntMap* map, StringIntMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5C4B90, 4, StringIntMap_RotateLeft, ecx, s0)
void StringIntMap_RotateRight(StringIntMap* map, StringIntMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5EB7A0, 4, StringIntMap_RotateRight, ecx, s0)

StringBoolMap* StringBoolMap_Construct(StringBoolMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E7080, 8, StringBoolMap_Construct, ecx, s0, s1)
StringBoolMap* StringBoolMap_MakeHead(StringBoolMap* map) { map->MakeHead(); return map; }
REPLACE(0x5EB6C0, 0, StringBoolMap_MakeHead, ecx)
StringBoolMap::Node* StringBoolMap_NewHead() { return StringBoolMap::NewHead(); }
REPLACE(0x5EF160, 0, StringBoolMap_NewHead, ecx)
StringBoolMap::Node* StringBoolMap_NewNode(StringBoolMap::Node* left, StringBoolMap::Node* parent, StringBoolMap::Node* right, const StringBoolMap::Value* value, bool isBlack) { return StringBoolMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5EB850, 20, StringBoolMap_NewNode, s0, s1, s2, s3, s4)
StringBoolMap::Place* StringBoolMap_Insert(StringBoolMap* map, StringBoolMap::Place* result, bool isLeft, StringBoolMap::Node* where, const StringBoolMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5E7120, 16, StringBoolMap_Insert, ecx, s0, s1, s2, s3)
StringBoolMap::Added* StringBoolMap_Add(StringBoolMap* map, StringBoolMap::Added* result, const StringBoolMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5E3750, 8, StringBoolMap_Add, ecx, s0, s1)

StringDoubleMap* StringDoubleMap_Construct(StringDoubleMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E74E0, 8, StringDoubleMap_Construct, ecx, s0, s1)
StringDoubleMap* StringDoubleMap_MakeHead(StringDoubleMap* map) { map->MakeHead(); return map; }
REPLACE(0x5EBAE0, 0, StringDoubleMap_MakeHead, ecx)
StringDoubleMap::Node* StringDoubleMap_NewHead() { return StringDoubleMap::NewHead(); }
REPLACE(0x5EF8F0, 0, StringDoubleMap_NewHead, ecx)
StringDoubleMap::Node* StringDoubleMap_NewNode(StringDoubleMap::Node* left, StringDoubleMap::Node* parent, StringDoubleMap::Node* right, const StringDoubleMap::Value* value, bool isBlack) { return StringDoubleMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5EBD20, 20, StringDoubleMap_NewNode, s0, s1, s2, s3, s4)
void StringDoubleMap_FreeAll(StringDoubleMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5E7940, 0, StringDoubleMap_FreeAll, ecx)
void StringDoubleMap_Clear(StringDoubleMap* map) { map->Clear(); }
REPLACE_VOID(0x5EF890, 0, StringDoubleMap_Clear, ecx)
void StringDoubleMap_FreeBelow(StringDoubleMap::Node* node) { StringDoubleMap::FreeBelow(node); }
REPLACE_VOID(0x5F23D0, 4, StringDoubleMap_FreeBelow, s0)
StringDoubleMap::Place* StringDoubleMap_Insert(StringDoubleMap* map, StringDoubleMap::Place* result, bool isLeft, StringDoubleMap::Node* where, const StringDoubleMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5E7580, 16, StringDoubleMap_Insert, ecx, s0, s1, s2, s3)
StringDoubleMap::Added* StringDoubleMap_Add(StringDoubleMap* map, StringDoubleMap::Added* result, const StringDoubleMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5E3A50, 8, StringDoubleMap_Add, ecx, s0, s1)
StringDoubleMap::Place* StringDoubleMap_Find(StringDoubleMap* map, StringDoubleMap::Place* result, const StringDoubleMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x5E3C70, 8, StringDoubleMap_Find, ecx, s0, s1)
StringDoubleMap::Node* StringDoubleMap_LowerBound(StringDoubleMap* map, const StringDoubleMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5EBB50, 4, StringDoubleMap_LowerBound, ecx, s0)
StringDoubleMap::Place* StringDoubleMap_Erase(StringDoubleMap* map, StringDoubleMap::Place* result, StringDoubleMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5EF2D0, 12, StringDoubleMap_Erase, ecx, s0, s1, s2)
StringDoubleMap::Place* StringDoubleMap_EraseRange(StringDoubleMap* map, StringDoubleMap::Place* result, StringDoubleMap::Place first, StringDoubleMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5EB960, 20, StringDoubleMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void StringDoubleMap_Next(StringDoubleMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5F25D0, 0, StringDoubleMap_Next, ecx)
void StringDoubleMap_Previous(StringDoubleMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5F1AD0, 0, StringDoubleMap_Previous, ecx)
void StringDoubleMap_RotateLeft(StringDoubleMap* map, StringDoubleMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5EBBC0, 4, StringDoubleMap_RotateLeft, ecx, s0)
void StringDoubleMap_RotateRight(StringDoubleMap* map, StringDoubleMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5EBC70, 4, StringDoubleMap_RotateRight, ecx, s0)

StringArrayMap* StringArrayMap_Construct(StringArrayMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E7A50, 8, StringArrayMap_Construct, ecx, s0, s1)
StringArrayMap* StringArrayMap_MakeHead(StringArrayMap* map) { map->MakeHead(); return map; }
REPLACE(0x5EBFB0, 0, StringArrayMap_MakeHead, ecx)
StringArrayMap::Node* StringArrayMap_NewHead() { return StringArrayMap::NewHead(); }
REPLACE(0x5F0090, 0, StringArrayMap_NewHead, ecx)
StringArrayMap::Node* StringArrayMap_NewNode(StringArrayMap::Node* left, StringArrayMap::Node* parent, StringArrayMap::Node* right, const StringArrayMap::Value* value, bool isBlack) { return StringArrayMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x61CF80, 20, StringArrayMap_NewNode, s0, s1, s2, s3, s4)
void StringArrayMap_FreeAll(StringArrayMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5E7AF0, 0, StringArrayMap_FreeAll, ecx)
void StringArrayMap_Clear(StringArrayMap* map) { map->Clear(); }
REPLACE_VOID(0x5F0030, 0, StringArrayMap_Clear, ecx)
void StringArrayMap_FreeBelow(StringArrayMap::Node* node) { StringArrayMap::FreeBelow(node); }
REPLACE_VOID(0x5F2440, 4, StringArrayMap_FreeBelow, s0)
void StringArrayMap_DestroyValue(StringArrayMap::Node* node) { std::destroy_at(&node->value); }
REPLACE_VOID(0x5F38C0, 0, StringArrayMap_DestroyValue, s0)
StringArrayMap::Place* StringArrayMap_Insert(StringArrayMap* map, StringArrayMap::Place* result, bool isLeft, StringArrayMap::Node* where, const StringArrayMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x618210, 16, StringArrayMap_Insert, ecx, s0, s1, s2, s3)
StringArrayMap::Added* StringArrayMap_Add(StringArrayMap* map, StringArrayMap::Added* result, const StringArrayMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x614470, 8, StringArrayMap_Add, ecx, s0, s1)
StringArrayMap::Place* StringArrayMap_Erase(StringArrayMap* map, StringArrayMap::Place* result, StringArrayMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5EFA80, 12, StringArrayMap_Erase, ecx, s0, s1, s2)
StringArrayMap::Place* StringArrayMap_EraseRange(StringArrayMap* map, StringArrayMap::Place* result, StringArrayMap::Place first, StringArrayMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5EBE30, 20, StringArrayMap_EraseRange, ecx, s0, s1, s2, s3, s4)

PakMap* PakMap_Construct(PakMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x641720, 8, PakMap_Construct, ecx, s0, s1)
PakMap* PakMap_MakeHead(PakMap* map) { map->MakeHead(); return map; }
REPLACE(0x642030, 0, PakMap_MakeHead, ecx)
PakMap::Node* PakMap_NewHead() { return PakMap::NewHead(); }
REPLACE(0x642A50, 0, PakMap_NewHead, ecx)
PakMap::Node* PakMap_NewNode(PakMap::Node* left, PakMap::Node* parent, PakMap::Node* right, const PakMap::Value* value, bool isBlack) { return PakMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x642270, 20, PakMap_NewNode, s0, s1, s2, s3, s4)
void PakMap_FreeAll(PakMap* map) { map->FreeAll(); }
REPLACE_VOID(0x641B80, 0, PakMap_FreeAll, ecx)
void PakMap_Clear(PakMap* map) { map->Clear(); }
REPLACE_VOID(0x6429F0, 0, PakMap_Clear, ecx)
void PakMap_FreeBelow(PakMap::Node* node) { PakMap::FreeBelow(node); }
REPLACE_VOID(0x642D80, 4, PakMap_FreeBelow, s0)
void PakMap_DestroyValue(PakMap::Node* node) { std::destroy_at(&node->value); }
REPLACE_VOID(0x642E30, 0, PakMap_DestroyValue, s0)
PakMap::Place* PakMap_Insert(PakMap* map, PakMap::Place* result, bool isLeft, PakMap::Node* where, const PakMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x6417C0, 16, PakMap_Insert, ecx, s0, s1, s2, s3)
PakMap::Added* PakMap_Add(PakMap* map, PakMap::Added* result, const PakMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x641200, 8, PakMap_Add, ecx, s0, s1)
PakMap::Place* PakMap_Find(PakMap* map, PakMap::Place* result, const PakMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x641420, 8, PakMap_Find, ecx, s0, s1)
PakMap::Node* PakMap_LowerBound(PakMap* map, const PakMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x6420A0, 4, PakMap_LowerBound, ecx, s0)
PakMap::Place* PakMap_Erase(PakMap* map, PakMap::Place* result, PakMap::Place place) { return map->Erase(result, place); }
REPLACE(0x642440, 12, PakMap_Erase, ecx, s0, s1, s2)
PakMap::Place* PakMap_EraseRange(PakMap* map, PakMap::Place* result, PakMap::Place first, PakMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x641EB0, 20, PakMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void PakMap_Next(PakMap::Place* place) { place->Next(); }
REPLACE_VOID(0x642370, 0, PakMap_Next, ecx)
void PakMap_Previous(PakMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x642BE0, 0, PakMap_Previous, ecx)
void PakMap_RotateLeft(PakMap* map, PakMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x642110, 4, PakMap_RotateLeft, ecx, s0)
void PakMap_RotateRight(PakMap* map, PakMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x6421C0, 4, PakMap_RotateRight, ecx, s0)
}  // namespace pvzre::containers
