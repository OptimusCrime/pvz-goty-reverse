// The copies in the game itself, compiled with optimisation: their arguments lie in registers. Strings for keys, and the numbers of pictures.
#include "game_maps.h"

namespace pvzre::containers {
StringMap* GameStringMap_Construct(StringMap* map) { map->Construct(); return map; }
REPLACE(0x449080, 0, GameStringMap_Construct, esi)
StringMap* GameStringMap_ConstructAgain(StringMap* map) { map->Construct(); return map; }
REPLACE(0x4490F0, 4, GameStringMap_ConstructAgain, s0)
void GameStringMap_MakeHead(StringMap* map) { map->MakeHead(); }
REPLACE_VOID(0x4492C0, 0, GameStringMap_MakeHead, esi)
void GameStringMap_FreeAll(StringMap* map) { map->FreeAll(); }
REPLACE_VOID(0x449160, 0, GameStringMap_FreeAll, esi)
void GameStringMap_Destruct(StringMap* map) { map->Destruct(); }
REPLACE_VOID(0x447ED0, 4, GameStringMap_Destruct, s0)
void GameStringMap_Clear(StringMap* map) { map->Clear(); }
REPLACE_VOID(0x449620, 0, GameStringMap_Clear, eax)
StringMap::Node* GameStringMap_NewHead() { return StringMap::NewHead(); }
REPLACE(0x449650, 0, GameStringMap_NewHead, eax)
void GameStringMap_FreeBelow(StringMap::Node* node) { StringMap::FreeBelow(node); }
REPLACE_VOID(0x4496C0, 4, GameStringMap_FreeBelow, s0)
StringMap::Place* GameStringMap_Find(StringMap* map, StringMap::Place* result, const StringMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x5288E0, 8, GameStringMap_Find, esi, s0, s1)
StringMap::Node* GameStringMap_LowerBound(StringMap* map, const StringMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x528B70, 0, GameStringMap_LowerBound, eax, ecx)
StringMap::Place* GameStringMap_Erase(StringMap* map, StringMap::Place* result, StringMap::Place place) { return map->Erase(result, place); }
REPLACE(0x449310, 16, GameStringMap_Erase, s0, s1, s2, s3)
StringMap::Place* GameStringMap_EraseRange(StringMap* map, StringMap::Place* result, StringMap::Place first, StringMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x4491E0, 20, GameStringMap_EraseRange, eax, s0, s1, s2, s3, s4)
void GameStringMap_Next(StringMap::Place* place) { place->Next(); }
REPLACE_VOID(0x449830, 0, GameStringMap_Next, esi)
StringMap::Place* GameStringMap_NextPlace(StringMap::Place* place) { return place->Next(); }
REPLACE(0x449820, 0, GameStringMap_NextPlace, eax)
void GameStringMap_RotateLeft(StringMap* map, StringMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x449740, 4, GameStringMap_RotateLeft, s0, ecx)
void GameStringMap_RotateRight(StringMap* map, StringMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x4497D0, 4, GameStringMap_RotateRight, s0, ecx)
StringMap::Node* GameStringMap_FirstBelow(StringMap::Node* node) { return FirstBelow(node); }
REPLACE(0x4497B0, 0, GameStringMap_FirstBelow, eax)
StringMap::Node* GameStringMap_LastBelow(StringMap::Node* node) { return LastBelow(node); }
REPLACE(0x449790, 0, GameStringMap_LastBelow, eax)
void* GameStringMap_IsHead(StringMap::Node* node) { return &node->isHead; }
REPLACE(0x449300, 0, GameStringMap_IsHead, eax)
void* GameStringMap_Colour(StringMap::Node* node) { return &node->isBlack; }
REPLACE(0x4496B0, 0, GameStringMap_Colour, eax)

StringIntMap* GameStringIntMap_Construct(StringIntMap* map) { map->Construct(); return map; }
REPLACE(0x48E240, 0, GameStringIntMap_Construct, esi)
StringIntMap* GameStringIntMap_ConstructAgain(StringIntMap* map) { map->Construct(); return map; }
REPLACE(0x48E4D0, 4, GameStringIntMap_ConstructAgain, s0)
void GameStringIntMap_FreeAll(StringIntMap* map) { map->FreeAll(); }
REPLACE_VOID(0x48E540, 0, GameStringIntMap_FreeAll, esi)
void GameStringIntMap_Destruct(StringIntMap* map) { map->Destruct(); }
REPLACE_VOID(0x47CF50, 4, GameStringIntMap_Destruct, s0)
StringIntMap::Node* GameStringIntMap_NewHead() { return StringIntMap::NewHead(); }
REPLACE(0x48F460, 0, GameStringIntMap_NewHead, eax)
StringIntMap::Node* GameStringIntMap_NewNode(StringIntMap::Node* left, StringIntMap::Node* parent, StringIntMap::Node* right, const StringIntMap::Value* value, bool isBlack) { return StringIntMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x48F4A0, 16, GameStringIntMap_NewNode, s0, s1, s2, ecx, s3)
StringIntMap::Node* GameStringIntMap_NewRedNode(StringIntMap::Node* left, StringIntMap::Node* parent, StringIntMap::Node* right, const StringIntMap::Value* value) { return StringIntMap::NewNode(left, parent, right, *value, false); }
REPLACE(0x523080, 16, GameStringIntMap_NewRedNode, s0, s1, s2, s3)
void GameStringIntMap_FreeBelow(StringIntMap::Node* node) { StringIntMap::FreeBelow(node); }
REPLACE_VOID(0x48F930, 4, GameStringIntMap_FreeBelow, s0)
StringIntMap::Place* GameStringIntMap_Insert(StringIntMap* map, StringIntMap::Place* result, bool isLeft, StringIntMap::Node* where, const StringIntMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x48EAD0, 12, GameStringIntMap_Insert, edi, s0, s1, ecx, s2)
StringIntMap::Place* GameStringIntMap_InsertAgain(StringIntMap* map, StringIntMap::Place* result, bool isLeft, StringIntMap::Node* where, const StringIntMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x522940, 12, GameStringIntMap_InsertAgain, edi, s0, s1, ecx, s2)
StringIntMap::Added* GameStringIntMap_Add(StringIntMap* map, StringIntMap::Added* result, const StringIntMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x48E860, 12, GameStringIntMap_Add, s0, s1, s2)
StringIntMap::Added* GameStringIntMap_AddAgain(StringIntMap* map, StringIntMap::Added* result, const StringIntMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x521F30, 12, GameStringIntMap_AddAgain, s0, s1, s2)
StringIntMap::Place* GameStringIntMap_Erase(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place place) { return map->Erase(result, place); }
REPLACE(0x48F120, 16, GameStringIntMap_Erase, s0, s1, s2, s3)
StringIntMap::Place* GameStringIntMap_EraseRange(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place first, StringIntMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x48E9F0, 20, GameStringIntMap_EraseRange, eax, s0, s1, s2, s3, s4)
void GameStringIntMap_Next(StringIntMap::Place* place) { place->Next(); }
REPLACE_VOID(0x48F550, 0, GameStringIntMap_Next, esi)
StringIntMap::Place* GameStringIntMap_NextPlace(StringIntMap::Place* place) { return place->Next(); }
REPLACE(0x522160, 0, GameStringIntMap_NextPlace, eax)
void GameStringIntMap_Previous(StringIntMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x523330, 0, GameStringIntMap_Previous, esi)
StringIntMap::Place* GameStringIntMap_PreviousPlace(StringIntMap::Place* place) { return place->Previous(); }
REPLACE(0x523130, 0, GameStringIntMap_PreviousPlace, eax)
void GameStringIntMap_RotateLeft(StringIntMap* map, StringIntMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x523020, 4, GameStringIntMap_RotateLeft, s0, ecx)
void GameStringIntMap_RotateRight(StringIntMap* map, StringIntMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x48F410, 4, GameStringIntMap_RotateRight, s0, ecx)
StringIntMap::Node* GameStringIntMap_FirstBelow(StringIntMap::Node* node) { return FirstBelow(node); }
REPLACE(0x523280, 0, GameStringIntMap_FirstBelow, eax)
StringIntMap::Node* GameStringIntMap_LastBelow(StringIntMap::Node* node) { return LastBelow(node); }
REPLACE(0x48F990, 0, GameStringIntMap_LastBelow, eax)
void* GameStringIntMap_IsHead(StringIntMap::Node* node) { return &node->isHead; }
REPLACE(0x522930, 0, GameStringIntMap_IsHead, eax)
void* GameStringIntMap_Colour(StringIntMap::Node* node) { return &node->isBlack; }
REPLACE(0x523010, 0, GameStringIntMap_Colour, eax)
StringIntMap::Value* GameStringIntMap_ValueAt(const StringIntMap::Place* place) { return place->Get(); }
REPLACE(0x48E2E0, 0, GameStringIntMap_ValueAt, esi)

StringBoolMap::Place* GameStringBoolMap_Find(StringBoolMap* map, StringBoolMap::Place* result, const StringBoolMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x48E250, 8, GameStringBoolMap_Find, esi, s0, s1)
StringBoolMap::Node* GameStringBoolMap_LowerBound(StringBoolMap* map, const StringBoolMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x48ECB0, 0, GameStringBoolMap_LowerBound, eax, ecx)

StringSet::Node* GameStringSet_NewNode(StringSet::Node* left, StringSet::Node* parent, StringSet::Node* right, const StringSet::Value* value) { return StringSet::NewNode(left, parent, right, *value, false); }
REPLACE(0x522F70, 16, GameStringSet_NewNode, s0, s1, s2, s3)
StringSet::Place* GameStringSet_Insert(StringSet* map, StringSet::Place* result, bool isLeft, StringSet::Node* where, const StringSet::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x522750, 12, GameStringSet_Insert, edi, s0, s1, ecx, s2)
StringSet::Added* GameStringSet_Add(StringSet* map, StringSet::Added* result, const StringSet::Value* value) { return map->Add(result, *value); }
REPLACE(0x521E00, 8, GameStringSet_Add, s0, ebx, s1)
void GameStringSet_Previous(StringSet::Place* place) { place->Previous(); }
REPLACE_VOID(0x5232B0, 0, GameStringSet_Previous, esi)
void GameStringSet_RotateLeft(StringSet* map, StringSet::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x522ED0, 4, GameStringSet_RotateLeft, s0, ecx)
void GameStringSet_RotateRight(StringSet* map, StringSet::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x522F20, 4, GameStringSet_RotateRight, s0, ecx)
StringSet::Node* GameStringSet_LastBelow(StringSet::Node* node) { return LastBelow(node); }
REPLACE(0x5234F0, 0, GameStringSet_LastBelow, eax)
void* GameStringSet_IsHead(StringSet::Node* node) { return &node->isHead; }
REPLACE(0x522730, 0, GameStringSet_IsHead, eax)
void* GameStringSet_Colour(StringSet::Node* node) { return &node->isBlack; }
REPLACE(0x522EB0, 0, GameStringSet_Colour, eax)

IntMap* PictureNumbers_Construct() { g_pictureNumbers.Construct(); return &g_pictureNumbers; }
REPLACE(0x48E5B0, 0, PictureNumbers_Construct, eax)
void PictureNumbers_FreeAll() { g_pictureNumbers.FreeAll(); }
REPLACE_VOID(0x48E810, 0, PictureNumbers_FreeAll, eax)
void PictureNumbers_FreeProxy() { g_pictureNumbers.FreeProxy(); }
REPLACE_VOID(0x48E490, 0, PictureNumbers_FreeProxy, eax)
void PictureNumbers_Clear() { g_pictureNumbers.Clear(); }
REPLACE_VOID(0x48E3A0, 0, PictureNumbers_Clear, eax)
void* PictureNumbers_FindOrAdd(const IntMap::Key* key) { return g_pictureNumbers.FindOrAdd(*key); }
REPLACE(0x48E310, 0, PictureNumbers_FindOrAdd, eax)
IntMap::Place* PictureNumbers_Find(IntMap::Place* result, const IntMap::Key* key) { return g_pictureNumbers.Find(result, *key); }
REPLACE(0x48E3E0, 0, PictureNumbers_Find, ebx, edi)
IntMap::Place* PictureNumbers_FindPlace(IntMap::Place* result, const IntMap::Key* key) { *result = g_pictureNumbers.PlaceOf(g_pictureNumbers.LowerBound(*key)); return result; }
REPLACE(0x48E7D0, 4, PictureNumbers_FindPlace, eax, s0)
IntMap::Place* PictureNumbers_AddNear(IntMap::Place* result, IntMap::Place guess, const IntMap::Value* value) { return g_pictureNumbers.AddNear(result, guess, *value); }
REPLACE(0x48E630, 12, PictureNumbers_AddNear, ebx, s1, s2, s0)
IntMap::Added* PictureNumbers_Add(IntMap::Added* result, const IntMap::Value* value) { return g_pictureNumbers.Add(result, *value); }
REPLACE(0x48ED40, 8, PictureNumbers_Add, s0, s1)
IntMap::Place* PictureNumbers_Insert(IntMap::Place* result, bool isLeft, IntMap::Node* where, const IntMap::Value* value) { return g_pictureNumbers.Insert(result, isLeft, where, *value); }
REPLACE(0x48EF00, 12, PictureNumbers_Insert, s0, s1, edi, s2)
IntMap::Place* PictureNumbers_Erase(IntMap::Place* result, IntMap::Place place) { return g_pictureNumbers.Erase(result, place); }
REPLACE(0x48F5C0, 12, PictureNumbers_Erase, s0, s1, s2)
IntMap::Place* PictureNumbers_EraseRange(IntMap::Place* result, IntMap::Place first, IntMap::Place behind) { return g_pictureNumbers.EraseRange(result, first, behind); }
REPLACE(0x48EE30, 20, PictureNumbers_EraseRange, s0, s1, s2, s3, s4)
void PictureNumbers_RotateLeft(IntMap::Node* node) { g_pictureNumbers.Rotate(node, true); }
REPLACE_VOID(0x48F890, 0, PictureNumbers_RotateLeft, ecx)
void PictureNumbers_RotateRight(IntMap::Node* node) { g_pictureNumbers.Rotate(node, false); }
REPLACE_VOID(0x48F8E0, 0, PictureNumbers_RotateRight, ecx)
}  // namespace pvzre::containers
