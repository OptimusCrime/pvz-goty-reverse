// Maps from numbers and letters to small records.
#include "game_maps.h"

namespace pvzre::containers {
SizeMap* SizeMap_Construct(SizeMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E8D90, 8, SizeMap_Construct, ecx, s0, s1)
SizeMap* SizeMap_MakeHead(SizeMap* map) { map->MakeHead(); return map; }
REPLACE(0x5ECD10, 0, SizeMap_MakeHead, ecx)
SizeMap::Node* SizeMap_NewHead() { return SizeMap::NewHead(); }
REPLACE(0x5F1860, 0, SizeMap_NewHead, ecx)
SizeMap::Node* SizeMap_NewNode(SizeMap::Node* left, SizeMap::Node* parent, SizeMap::Node* right, const SizeMap::Value* value, bool isBlack) { return SizeMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5F19D0, 20, SizeMap_NewNode, s0, s1, s2, s3, s4)
void SizeMap_FreeAll(SizeMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5E9560, 0, SizeMap_FreeAll, ecx)
void SizeMap_Clear(SizeMap* map) { map->Clear(); }
REPLACE_VOID(0x5F16A0, 0, SizeMap_Clear, ecx)
void SizeMap_FreeBelow(SizeMap::Node* node) { SizeMap::FreeBelow(node); }
REPLACE_VOID(0x5F2510, 4, SizeMap_FreeBelow, s0)
SizeMap::Place* SizeMap_Insert(SizeMap* map, SizeMap::Place* result, bool isLeft, SizeMap::Node* where, const SizeMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5ECD80, 16, SizeMap_Insert, ecx, s0, s1, s2, s3)
SizeMap::Added* SizeMap_Add(SizeMap* map, SizeMap::Added* result, const SizeMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5EC970, 8, SizeMap_Add, ecx, s0, s1)
SizeMap::Place* SizeMap_AddNear(SizeMap* map, SizeMap::Place* result, SizeMap::Place guess, const SizeMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x5E8E30, 16, SizeMap_AddNear, ecx, s0, s1, s2, s3)
SizeMap::Node* SizeMap_LowerBound(SizeMap* map, const SizeMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5ED140, 4, SizeMap_LowerBound, ecx, s0)
SizeMap::Place* SizeMap_FindPlace(SizeMap* map, SizeMap::Place* result, const SizeMap::Key* key) { *result = map->PlaceOf(map->LowerBound(*key)); return result; }
REPLACE(0x5E9510, 8, SizeMap_FindPlace, ecx, s0, s1)
SizeMap::Place* SizeMap_Erase(SizeMap* map, SizeMap::Place* result, SizeMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5F1100, 12, SizeMap_Erase, ecx, s0, s1, s2)
SizeMap::Place* SizeMap_EraseRange(SizeMap* map, SizeMap::Place* result, SizeMap::Place first, SizeMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5ECB90, 20, SizeMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void* SizeMap_FindOrAdd(SizeMap* map, const SizeMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x5E51D0, 4, SizeMap_FindOrAdd, ecx, s0)
void SizeMap_Next(SizeMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5F2080, 0, SizeMap_Next, ecx)
void SizeMap_Previous(SizeMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5F1F90, 0, SizeMap_Previous, ecx)
void SizeMap_RotateLeft(SizeMap* map, SizeMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5F1700, 4, SizeMap_RotateLeft, ecx, s0)
void SizeMap_RotateRight(SizeMap* map, SizeMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5F17B0, 4, SizeMap_RotateRight, ecx, s0)

WindowMap* WindowMap_Construct(WindowMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5E7C50, 8, WindowMap_Construct, ecx, s0, s1)
WindowMap* WindowMap_MakeHead(WindowMap* map) { map->MakeHead(); return map; }
REPLACE(0x5EC4D0, 0, WindowMap_MakeHead, ecx)
WindowMap::Node* WindowMap_NewHead() { return WindowMap::NewHead(); }
REPLACE(0x5F0B40, 0, WindowMap_NewHead, ecx)
WindowMap::Node* WindowMap_NewNode(WindowMap::Node* left, WindowMap::Node* parent, WindowMap::Node* right, const WindowMap::Value* value, bool isBlack) { return WindowMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5F0CB0, 20, WindowMap_NewNode, s0, s1, s2, s3, s4)
void WindowMap_FreeAll(WindowMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5E83C0, 0, WindowMap_FreeAll, ecx)
void WindowMap_Clear(WindowMap* map) { map->Clear(); }
REPLACE_VOID(0x5F0980, 0, WindowMap_Clear, ecx)
void WindowMap_FreeBelow(WindowMap::Node* node) { WindowMap::FreeBelow(node); }
REPLACE_VOID(0x5F24C0, 4, WindowMap_FreeBelow, s0)
WindowMap::Place* WindowMap_Insert(WindowMap* map, WindowMap::Place* result, bool isLeft, WindowMap::Node* where, const WindowMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5EC540, 16, WindowMap_Insert, ecx, s0, s1, s2, s3)
WindowMap::Added* WindowMap_Add(WindowMap* map, WindowMap::Added* result, const WindowMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5EC130, 8, WindowMap_Add, ecx, s0, s1)
WindowMap::Place* WindowMap_AddNear(WindowMap* map, WindowMap::Place* result, WindowMap::Place guess, const WindowMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x5E7CF0, 16, WindowMap_AddNear, ecx, s0, s1, s2, s3)
WindowMap::Place* WindowMap_Find(WindowMap* map, WindowMap::Place* result, const WindowMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x5E3E70, 8, WindowMap_Find, ecx, s0, s1)
WindowMap::Node* WindowMap_LowerBound(WindowMap* map, const WindowMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5EC900, 4, WindowMap_LowerBound, ecx, s0)
WindowMap::Place* WindowMap_Erase(WindowMap* map, WindowMap::Place* result, WindowMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5F03E0, 12, WindowMap_Erase, ecx, s0, s1, s2)
WindowMap::Place* WindowMap_EraseRange(WindowMap* map, WindowMap::Place* result, WindowMap::Place first, WindowMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5EC350, 20, WindowMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void* WindowMap_FindOrAdd(WindowMap* map, const WindowMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x5E3D70, 4, WindowMap_FindOrAdd, ecx, s0)
WindowMap* WindowMap_ConstructAlone(WindowMap* map) { map->Construct(); return map; }
REPLACE(0x5E3D50, 0, WindowMap_ConstructAlone, ecx)
void WindowMap_Next(WindowMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5F0EB0, 0, WindowMap_Next, ecx)
void WindowMap_Previous(WindowMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5F0DC0, 0, WindowMap_Previous, ecx)
void WindowMap_RotateLeft(WindowMap* map, WindowMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5F09E0, 4, WindowMap_RotateLeft, ecx, s0)
void WindowMap_RotateRight(WindowMap* map, WindowMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5F0A90, 4, WindowMap_RotateRight, ecx, s0)

LeakMap* LeakMap_Construct(LeakMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x61A560, 8, LeakMap_Construct, ecx, s0, s1)
LeakMap* LeakMap_MakeHead(LeakMap* map) { map->MakeHead(); return map; }
REPLACE(0x61F4E0, 0, LeakMap_MakeHead, ecx)
LeakMap::Node* LeakMap_NewHead() { return LeakMap::NewHead(); }
REPLACE(0x6234E0, 0, LeakMap_NewHead, ecx)
void LeakMap_FreeAll(LeakMap* map) { map->FreeAll(); }
REPLACE_VOID(0x61A760, 0, LeakMap_FreeAll, ecx)
void LeakMap_Clear(LeakMap* map) { map->Clear(); }
REPLACE_VOID(0x623480, 0, LeakMap_Clear, ecx)
void LeakMap_FreeBelow(LeakMap::Node* node) { LeakMap::FreeBelow(node); }
REPLACE_VOID(0x6256D0, 4, LeakMap_FreeBelow, s0)
LeakMap::Place* LeakMap_Erase(LeakMap* map, LeakMap::Place* result, LeakMap::Place place) { return map->Erase(result, place); }
REPLACE(0x6156B0, 12, LeakMap_Erase, ecx, s0, s1, s2)
LeakMap::Place* LeakMap_EraseRange(LeakMap* map, LeakMap::Place* result, LeakMap::Place first, LeakMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x61F360, 20, LeakMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void LeakMap_Next(LeakMap::Place* place) { place->Next(); }
REPLACE_VOID(0x61F550, 0, LeakMap_Next, ecx)
void LeakMap_RotateLeft(LeakMap* map, LeakMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x61A600, 4, LeakMap_RotateLeft, ecx, s0)
void LeakMap_RotateRight(LeakMap* map, LeakMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x61A6B0, 4, LeakMap_RotateRight, ecx, s0)

MusicMap* MusicMap_Construct(MusicMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x619870, 8, MusicMap_Construct, ecx, s0, s1)
MusicMap* MusicMap_MakeHead(MusicMap* map) { map->MakeHead(); return map; }
REPLACE(0x61E420, 0, MusicMap_MakeHead, ecx)
MusicMap::Node* MusicMap_NewHead() { return MusicMap::NewHead(); }
REPLACE(0x622FF0, 0, MusicMap_NewHead, ecx)
MusicMap::Node* MusicMap_NewNode(MusicMap::Node* left, MusicMap::Node* parent, MusicMap::Node* right, const MusicMap::Value* value, bool isBlack) { return MusicMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x61E5B0, 20, MusicMap_NewNode, s0, s1, s2, s3, s4)
void MusicMap_FreeAll(MusicMap* map) { map->FreeAll(); }
REPLACE_VOID(0x619D20, 0, MusicMap_FreeAll, ecx)
void MusicMap_Clear(MusicMap* map) { map->Clear(); }
REPLACE_VOID(0x614D70, 0, MusicMap_Clear, ecx)
void MusicMap_FreeBelow(MusicMap::Node* node) { MusicMap::FreeBelow(node); }
REPLACE_VOID(0x619910, 4, MusicMap_FreeBelow, s0)
MusicMap::Place* MusicMap_Insert(MusicMap* map, MusicMap::Place* result, bool isLeft, MusicMap::Node* where, const MusicMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x630980, 16, MusicMap_Insert, ecx, s0, s1, s2, s3)
MusicMap::Added* MusicMap_Add(MusicMap* map, MusicMap::Added* result, const MusicMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x6304D0, 8, MusicMap_Add, ecx, s0, s1)
MusicMap::Place* MusicMap_Find(MusicMap* map, MusicMap::Place* result, const MusicMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x6306F0, 8, MusicMap_Find, ecx, s0, s1)
MusicMap::Node* MusicMap_LowerBound(MusicMap* map, const MusicMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x6311F0, 4, MusicMap_LowerBound, ecx, s0)
MusicMap::Place* MusicMap_Erase(MusicMap* map, MusicMap::Place* result, MusicMap::Place place) { return map->Erase(result, place); }
REPLACE(0x622A50, 12, MusicMap_Erase, ecx, s0, s1, s2)
MusicMap::Place* MusicMap_EraseRange(MusicMap* map, MusicMap::Place* result, MusicMap::Place first, MusicMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x61E2A0, 20, MusicMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void MusicMap_Next(MusicMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5F2780, 0, MusicMap_Next, ecx)
void MusicMap_Previous(MusicMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x623160, 0, MusicMap_Previous, ecx)
void MusicMap_RotateLeft(MusicMap* map, MusicMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x631260, 4, MusicMap_RotateLeft, ecx, s0)
void MusicMap_RotateRight(MusicMap* map, MusicMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x61E500, 4, MusicMap_RotateRight, ecx, s0)

TimingMap::Place* TimingMap_Insert(TimingMap* map, TimingMap::Place* result, bool isLeft, TimingMap::Node* where, const TimingMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x619960, 16, TimingMap_Insert, ecx, s0, s1, s2, s3)
TimingMap::Added* TimingMap_Add(TimingMap* map, TimingMap::Added* result, const TimingMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x614B40, 8, TimingMap_Add, ecx, s0, s1)
TimingMap::Place* TimingMap_Find(TimingMap* map, TimingMap::Place* result, const TimingMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x614DD0, 8, TimingMap_Find, ecx, s0, s1)
TimingMap::Node* TimingMap_LowerBound(TimingMap* map, const TimingMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x61E490, 4, TimingMap_LowerBound, ecx, s0)

CharDataMap* CharDataMap_ConstructCopy(CharDataMap* map, const CharDataMap* other) { map->ConstructCopy(*other); return map; }
REPLACE(0x5BDDE0, 4, CharDataMap_ConstructCopy, ecx, s0)
CharDataMap* CharDataMap_Construct(CharDataMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5C0710, 8, CharDataMap_Construct, ecx, s0, s1)
CharDataMap* CharDataMap_MakeHead(CharDataMap* map) { map->MakeHead(); return map; }
REPLACE(0x61F7A0, 0, CharDataMap_MakeHead, ecx)
CharDataMap::Node* CharDataMap_NewHead() { return CharDataMap::NewHead(); }
REPLACE(0x623C60, 0, CharDataMap_NewHead, ecx)
CharDataMap::Node* CharDataMap_NewNode(CharDataMap::Node* left, CharDataMap::Node* parent, CharDataMap::Node* right, const CharDataMap::Value* value, bool isBlack) { return CharDataMap::NewNode(left, parent, right, *value, isBlack); }
REPLACE(0x5C42F0, 20, CharDataMap_NewNode, s0, s1, s2, s3, s4)
void CharDataMap_FreeAll(CharDataMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5C0C80, 0, CharDataMap_FreeAll, ecx)
void CharDataMap_Clear(CharDataMap* map) { map->Clear(); }
REPLACE_VOID(0x5C6B30, 0, CharDataMap_Clear, ecx)
void CharDataMap_FreeBelow(CharDataMap::Node* node) { CharDataMap::FreeBelow(node); }
REPLACE_VOID(0x5C6B90, 4, CharDataMap_FreeBelow, s0)
void CharDataMap_CopyAll(CharDataMap* map, const CharDataMap* other) { map->CopyAll(*other); }
REPLACE_VOID(0x5C07B0, 4, CharDataMap_CopyAll, ecx, s0)
CharDataMap::Node* CharDataMap_CopyBelow(CharDataMap* map, const CharDataMap::Node* node, CharDataMap::Node* parent) { return map->CopyBelow(node, parent); }
REPLACE(0x5C4010, 8, CharDataMap_CopyBelow, ecx, s0, s1)
CharDataMap::Place* CharDataMap_Insert(CharDataMap* map, CharDataMap::Place* result, bool isLeft, CharDataMap::Node* where, const CharDataMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5C08C0, 16, CharDataMap_Insert, ecx, s0, s1, s2, s3)
CharDataMap::Added* CharDataMap_Add(CharDataMap* map, CharDataMap::Added* result, const CharDataMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5BDED0, 8, CharDataMap_Add, ecx, s0, s1)
CharDataMap::Place* CharDataMap_Find(CharDataMap* map, CharDataMap::Place* result, const CharDataMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x5BE0F0, 8, CharDataMap_Find, ecx, s0, s1)
CharDataMap::Node* CharDataMap_LowerBound(CharDataMap* map, const CharDataMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x5C4120, 4, CharDataMap_LowerBound, ecx, s0)
CharDataMap::Place* CharDataMap_Erase(CharDataMap* map, CharDataMap::Place* result, CharDataMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5C6560, 12, CharDataMap_Erase, ecx, s0, s1, s2)
CharDataMap::Place* CharDataMap_EraseRange(CharDataMap* map, CharDataMap::Place* result, CharDataMap::Place first, CharDataMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5C3E90, 20, CharDataMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void CharDataMap_Next(CharDataMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5C5360, 0, CharDataMap_Next, ecx)
void CharDataMap_Previous(CharDataMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5C7BE0, 0, CharDataMap_Previous, ecx)
void CharDataMap_RotateLeft(CharDataMap* map, CharDataMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5C4190, 4, CharDataMap_RotateLeft, ecx, s0)
void CharDataMap_RotateRight(CharDataMap* map, CharDataMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5C4240, 4, CharDataMap_RotateRight, ecx, s0)
}  // namespace pvzre::containers
