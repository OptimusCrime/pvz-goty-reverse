// The kernings of a font, by letter; and the other copies for pictures by letter.
#include "game_maps.h"

namespace pvzre::containers {
KerningMap* KerningMap_Construct(KerningMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5BFBE0, 8, KerningMap_Construct, ecx, s0, s1)
KerningMap* KerningMap_ConstructCopy(KerningMap* map, const KerningMap* other) { map->ConstructCopy(*other); return map; }
REPLACE(0x5BFC80, 4, KerningMap_ConstructCopy, ecx, s0)
KerningMap* KerningMap_MakeHead(KerningMap* map) { map->MakeHead(); return map; }
REPLACE(0x5C3900, 0, KerningMap_MakeHead, ecx)
KerningMap::Node* KerningMap_NewHead() { return KerningMap::NewHead(); }
REPLACE(0x5C63B0, 0, KerningMap_NewHead, ecx)
void KerningMap_FreeAll(KerningMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5C01C0, 0, KerningMap_FreeAll, ecx)
void KerningMap_Clear(KerningMap* map) { map->Clear(); }
REPLACE_VOID(0x5C6220, 0, KerningMap_Clear, ecx)
void KerningMap_FreeBelow(KerningMap::Node* node) { KerningMap::FreeBelow(node); }
REPLACE_VOID(0x5C80D0, 4, KerningMap_FreeBelow, s0)
void KerningMap_CopyAll(KerningMap* map, const KerningMap* other) { map->CopyAll(*other); }
REPLACE_VOID(0x5C37F0, 4, KerningMap_CopyAll, ecx, s0)
KerningMap::Node* KerningMap_CopyBelow(KerningMap* map, const KerningMap::Node* node, KerningMap::Node* parent) { return map->CopyBelow(node, parent); }
REPLACE(0x5C6280, 8, KerningMap_CopyBelow, ecx, s0, s1)
KerningMap::Place* KerningMap_Insert(KerningMap* map, KerningMap::Place* result, bool isLeft, KerningMap::Node* where, const KerningMap::Value* value) { return map->Insert(result, isLeft, where, *value); }
REPLACE(0x5BFD70, 16, KerningMap_Insert, ecx, s0, s1, s2, s3)
KerningMap::Added* KerningMap_Add(KerningMap* map, KerningMap::Added* result, const KerningMap::Value* value) { return map->Add(result, *value); }
REPLACE(0x5BD8E0, 8, KerningMap_Add, ecx, s0, s1)
KerningMap::Place* KerningMap_Erase(KerningMap* map, KerningMap::Place* result, KerningMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5C5B00, 12, KerningMap_Erase, ecx, s0, s1, s2)
KerningMap::Place* KerningMap_EraseRange(KerningMap* map, KerningMap::Place* result, KerningMap::Place first, KerningMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5C36F0, 20, KerningMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void KerningMap_Next(KerningMap::Place* place) { place->Next(); }
REPLACE_VOID(0x5C5540, 0, KerningMap_Next, ecx)
void KerningMap_Previous(KerningMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x5C7EB0, 0, KerningMap_Previous, ecx)
void KerningMap_RotateLeft(KerningMap* map, KerningMap::Node* node) { map->Rotate(node, true); }
REPLACE_VOID(0x5C3970, 4, KerningMap_RotateLeft, ecx, s0)
void KerningMap_RotateRight(KerningMap* map, KerningMap::Node* node) { map->Rotate(node, false); }
REPLACE_VOID(0x5C3A60, 4, KerningMap_RotateRight, ecx, s0)

LetterRectMap* LetterRectMap_Construct(LetterRectMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x5C1840, 8, LetterRectMap_Construct, ecx, s0, s1)
LetterRectMap* LetterRectMap_ConstructCopy(LetterRectMap* map, const LetterRectMap* other) { map->ConstructCopy(*other); return map; }
REPLACE(0x5BE860, 4, LetterRectMap_ConstructCopy, ecx, s0)
LetterRectMap* LetterRectMap_MakeHead(LetterRectMap* map) { map->MakeHead(); return map; }
REPLACE(0x5C19A0, 0, LetterRectMap_MakeHead, ecx)
LetterRectMap::Node* LetterRectMap_NewHead() { return LetterRectMap::NewHead(); }
REPLACE(0x5C4F70, 0, LetterRectMap_NewHead, ecx)
void LetterRectMap_FreeAll(LetterRectMap* map) { map->FreeAll(); }
REPLACE_VOID(0x5C1A10, 0, LetterRectMap_FreeAll, ecx)
void LetterRectMap_Clear(LetterRectMap* map) { map->Clear(); }
REPLACE_VOID(0x5C7B20, 0, LetterRectMap_Clear, ecx)
void LetterRectMap_FreeBelow(LetterRectMap::Node* node) { LetterRectMap::FreeBelow(node); }
REPLACE_VOID(0x5C7B80, 4, LetterRectMap_FreeBelow, s0)
void LetterRectMap_CopyAll(LetterRectMap* map, const LetterRectMap* other) { map->CopyAll(*other); }
REPLACE_VOID(0x5C18E0, 4, LetterRectMap_CopyAll, ecx, s0)
LetterRectMap::Node* LetterRectMap_CopyBelow(LetterRectMap* map, const LetterRectMap::Node* node, LetterRectMap::Node* parent) { return map->CopyBelow(node, parent); }
REPLACE(0x5C4E40, 8, LetterRectMap_CopyBelow, ecx, s0, s1)
LetterRectMap::Place* LetterRectMap_Erase(LetterRectMap* map, LetterRectMap::Place* result, LetterRectMap::Place place) { return map->Erase(result, place); }
REPLACE(0x5C7450, 12, LetterRectMap_Erase, ecx, s0, s1, s2)
LetterRectMap::Place* LetterRectMap_EraseRange(LetterRectMap* map, LetterRectMap::Place* result, LetterRectMap::Place first, LetterRectMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x5C4D50, 20, LetterRectMap_EraseRange, ecx, s0, s1, s2, s3, s4)
}  // namespace pvzre::containers
