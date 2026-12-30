// The sets and maps of the resource manager and of the music by its other two libraries.
#include "game_maps.h"

namespace pvzre::containers {
StringSet* StringSet_MakeHead(StringSet* map) { map->MakeHead(); return map; }
REPLACE(0x61F230, 0, StringSet_MakeHead, ecx)
StringSet::Node* StringSet_NewHead() { return StringSet::NewHead(); }
REPLACE(0x6232D0, 0, StringSet_NewHead, ecx)
void StringSet_FreeAll(StringSet* map) { map->FreeAll(); }
REPLACE_VOID(0x61A4B0, 0, StringSet_FreeAll, ecx)
void StringSet_Clear(StringSet* map) { map->Clear(); }
REPLACE_VOID(0x61F060, 0, StringSet_Clear, ecx)
void StringSet_FreeBelow(StringSet::Node* node) { StringSet::FreeBelow(node); }
REPLACE_VOID(0x623250, 4, StringSet_FreeBelow, s0)
StringSet::Place* StringSet_Find(StringSet* map, StringSet::Place* result, const StringSet::Key* key) { return map->Find(result, *key); }
REPLACE(0x615600, 8, StringSet_Find, ecx, s0, s1)
StringSet::Node* StringSet_LowerBound(StringSet* map, const StringSet::Key* key) { return map->LowerBound(*key); }
REPLACE(0x61F2A0, 4, StringSet_LowerBound, ecx, s0)
StringSet::Bounds* StringSet_BoundsOf(StringSet* map, StringSet::Bounds* result, const StringSet::Key* key) { *result = map->BoundsOf(*key); return result; }
REPLACE(0x61F0C0, 8, StringSet_BoundsOf, ecx, s0, s1)
int StringSet_EraseKey(StringSet* map, const StringSet::Key* key) { return map->EraseKey(*key); }
REPLACE(0x615520, 4, StringSet_EraseKey, ecx, s0)
StringSet::Place* StringSet_Erase(StringSet* map, StringSet::Place* result, StringSet::Place place) { return map->Erase(result, place); }
REPLACE(0x61E950, 12, StringSet_Erase, ecx, s0, s1, s2)
StringSet::Place* StringSet_EraseRange(StringSet* map, StringSet::Place* result, StringSet::Place first, StringSet::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x61A3C0, 20, StringSet_EraseRange, ecx, s0, s1, s2, s3, s4)
void StringSet_Next(StringSet::Place* place) { place->Next(); }
REPLACE_VOID(0x6255F0, 0, StringSet_Next, ecx)

StringIntMap* ResourceMap_Construct(StringIntMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x61A980, 8, ResourceMap_Construct, ecx, s0, s1)
StringIntMap* ResourceMap_ConstructAlone(StringIntMap* map) { map->Construct(); return map; }
REPLACE(0x615CD0, 0, ResourceMap_ConstructAlone, ecx)
StringIntMap* ResourceMap_MakeHead(StringIntMap* map) { map->MakeHead(); return map; }
REPLACE(0x61F8F0, 0, ResourceMap_MakeHead, ecx)
StringIntMap::Node* ResourceMap_NewHead() { return StringIntMap::NewHead(); }
REPLACE(0x6244E0, 0, ResourceMap_NewHead, ecx)
void ResourceMap_FreeAll(StringIntMap* map) { map->FreeAll(); }
REPLACE_VOID(0x61B0A0, 0, ResourceMap_FreeAll, ecx)
void ResourceMap_Clear(StringIntMap* map) { map->Clear(); }
REPLACE_VOID(0x615DF0, 0, ResourceMap_Clear, ecx)
void ResourceMap_FreeBelow(StringIntMap::Node* node) { StringIntMap::FreeBelow(node); }
REPLACE_VOID(0x61B020, 4, ResourceMap_FreeBelow, s0)
StringIntMap::Place* ResourceMap_AddNear(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place guess, const StringIntMap::Value* value) { return map->AddNear(result, guess, *value); }
REPLACE(0x61AA20, 16, ResourceMap_AddNear, ecx, s0, s1, s2, s3)
StringIntMap::Place* ResourceMap_Find(StringIntMap* map, StringIntMap::Place* result, const StringIntMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x615E50, 8, ResourceMap_Find, ecx, s0, s1)
void* ResourceMap_FindOrAdd(StringIntMap* map, const StringIntMap::Key* key) { return map->FindOrAdd(*key); }
REPLACE(0x615CF0, 4, ResourceMap_FindOrAdd, ecx, s0)
StringIntMap::Node* ResourceMap_LowerBound(StringIntMap* map, const StringIntMap::Key* key) { return map->LowerBound(*key); }
REPLACE(0x61F960, 4, ResourceMap_LowerBound, ecx, s0)
StringIntMap::Place* ResourceMap_Erase(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place place) { return map->Erase(result, place); }
REPLACE(0x623DF0, 12, ResourceMap_Erase, ecx, s0, s1, s2)
StringIntMap::Place* ResourceMap_EraseRange(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place first, StringIntMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x61F810, 20, ResourceMap_EraseRange, ecx, s0, s1, s2, s3, s4)

MusicMap* BassMusicMap_Construct(MusicMap* map, const void*, const void*) { map->Construct(); return map; }
REPLACE(0x6307E0, 8, BassMusicMap_Construct, ecx, s0, s1)
MusicMap* BassMusicMap_MakeHead(MusicMap* map) { map->MakeHead(); return map; }
REPLACE(0x630F70, 0, BassMusicMap_MakeHead, ecx)
MusicMap::Node* BassMusicMap_NewHead() { return MusicMap::NewHead(); }
REPLACE(0x631470, 0, BassMusicMap_NewHead, ecx)
void BassMusicMap_FreeAll(MusicMap* map) { map->FreeAll(); }
REPLACE_VOID(0x6308E0, 0, BassMusicMap_FreeAll, ecx)
void BassMusicMap_Clear(MusicMap* map) { map->Clear(); }
REPLACE_VOID(0x630420, 0, BassMusicMap_Clear, ecx)
void BassMusicMap_FreeBelow(MusicMap::Node* node) { MusicMap::FreeBelow(node); }
REPLACE_VOID(0x630880, 4, BassMusicMap_FreeBelow, s0)
MusicMap::Place* BassMusicMap_Erase(MusicMap* map, MusicMap::Place* result, MusicMap::Place place) { return map->Erase(result, place); }
REPLACE(0x62FD30, 12, BassMusicMap_Erase, ecx, s0, s1, s2)
MusicMap::Place* BassMusicMap_EraseRange(MusicMap* map, MusicMap::Place* result, MusicMap::Place first, MusicMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x630E80, 20, BassMusicMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void BassMusicMap_Next(MusicMap::Place* place) { place->Next(); }
REPLACE_VOID(0x630FE0, 0, BassMusicMap_Next, ecx)

void FmodMusicMap_FreeAll(MusicMap* map) { map->FreeAll(); }
REPLACE_VOID(0x630D50, 0, FmodMusicMap_FreeAll, ecx)
MusicMap::Place* FmodMusicMap_Erase(MusicMap* map, MusicMap::Place* result, MusicMap::Place place) { return map->Erase(result, place); }
REPLACE(0x631620, 12, FmodMusicMap_Erase, ecx, s0, s1, s2)
MusicMap::Place* FmodMusicMap_EraseRange(MusicMap* map, MusicMap::Place* result, MusicMap::Place first, MusicMap::Place behind) { return map->EraseRange(result, first, behind); }
REPLACE(0x6310C0, 20, FmodMusicMap_EraseRange, ecx, s0, s1, s2, s3, s4)
void FmodMusicMap_Next(MusicMap::Place* place) { place->Next(); }
REPLACE_VOID(0x6313A0, 0, FmodMusicMap_Next, ecx)
void FmodMusicMap_Previous(MusicMap::Place* place) { place->Previous(); }
REPLACE_VOID(0x631BE0, 0, FmodMusicMap_Previous, ecx)
}  // namespace pvzre::containers
