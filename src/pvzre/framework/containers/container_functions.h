// The functions of lists, maps, sets and rows that the rest of the game calls. They are the copies the original's compiler made,
// one per type of record, each in its container_*.cpp.
#pragma once
#include "framework/containers/game_lists.h"

namespace pvzre {
struct EffectList;
struct BlockPool;
}  // namespace pvzre

namespace pvzre::containers {
ActiveLayerList* ActiveLayerList_Assign(ActiveLayerList* list, const ActiveLayerList* other);
void ActiveLayerList_Clear(ActiveLayerList* list);
ActiveLayerList* ActiveLayerList_Construct(ActiveLayerList* list);
void ActiveLayerList_FreeAll(ActiveLayerList* list);
void ActiveLayerList_Insert(ActiveLayerList* list, ActiveLayerList::Place place, const ActiveLayerList::Value* value);

void AddressList_Clear(AddressList* list);
void AddressList_ClearAgain(AddressList* list);
void AddressList_ClearThird(AddressList* list);
AddressList* AddressList_ConstructAgain(AddressList* list);
AddressList* AddressList_ConstructThird(AddressList* list);
void AddressList_Destruct(AddressList* list);
AddressList::Place* AddressList_Erase(AddressList* list, AddressList::Place* result, AddressList::Place place);
AddressList::Place* AddressList_EraseAgain(AddressList* list, AddressList::Place* result, AddressList::Place place);
void AddressList_FreeAll(AddressList* list);
void AddressList_FreeAllAgain(AddressList* list);
void AddressList_InsertAgain(AddressList* list, AddressList::Place place, const AddressList::Value* value);
AddressList::Value* AddressList_LastValue(AddressList* list);
void AddressList_RemoveLast(AddressList* list);

void AddressVector_AddLast(AddressVector* vector, const Address* value);
void AddressVector_Clear(AddressVector* vector);
AddressVector* AddressVector_Construct(AddressVector* vector);
AddressVector* AddressVector_ConstructEmpty(AddressVector* vector);
void AddressVector_Free(AddressVector* vector);
void AddressVector_FreeAll(AddressVector* vector);

void BassMusicMap_Clear(MusicMap* map);
MusicMap* BassMusicMap_Construct(MusicMap* map, const void*, const void*);
MusicMap::Place* BassMusicMap_Erase(MusicMap* map, MusicMap::Place* result, MusicMap::Place place);
void BassMusicMap_FreeAll(MusicMap* map);

void BlockPool_Grow(BlockPool* store);

void Block_Free(void* block);
void Block_FreePointed(Address* slot);

void ByteVector_AddLast(ByteVector* vector, const Byte* value);
void ByteVector_Clear(ByteVector* vector);
ByteVector* ByteVector_Construct(ByteVector* vector);
void ByteVector_Free(ByteVector* vector);
void ByteVector_InsertRange(ByteVector* vector, BytePlace before, const Byte* from, const Byte* to);

void CardList_Clear(EffectList* list);

CharDataMap::Added* CharDataMap_Add(CharDataMap* map, CharDataMap::Added* result, const CharDataMap::Value* value);
CharDataMap* CharDataMap_Construct(CharDataMap* map, const void*, const void*);
CharDataMap* CharDataMap_ConstructCopy(CharDataMap* map, const CharDataMap* other);
void CharDataMap_FreeAll(CharDataMap* map);

CharData* CharData_Copy(CharData* room, const CharData* other);

ColourVector* ColourVector_Assign(ColourVector* vector, const ColourVector* other);

void DoubleVector_AddLast(DoubleVector* vector, const double* value);
void DoubleVector_Clear(DoubleVector* vector);
void DoubleVector_Destruct(DoubleVector* vector);

void EntryVector_AddLast(EntryVector* vector, const AwardEntry* value);
EntryVector* EntryVector_Construct(EntryVector* vector);

void FmodMusicMap_FreeAll(MusicMap* map);

FontLayerList* FontLayerList_Construct(FontLayerList* list);
void FontLayerList_Destruct(FontLayerList* list);
void FontLayerList_Insert(FontLayerList* list, FontLayerList::Place place, const FontLayerList::Value* value);

IntMap* GameIntMap_Construct(IntMap* map);
void* GameIntMap_FindOrAdd(IntMap* map, const IntMap::Key* key);

KerningMap::Place* GameKerningMap_Find(KerningMap* map, KerningMap::Place* result, const KerningMap::Key* key);

LetterRectMap::Added* GameLetterRectMap_Add(LetterRectMap* map, LetterRectMap::Added* result, const LetterRectMap::Value* value);
void* GameLetterRectMap_FindOrAdd(LetterRectMap* map, const LetterRectMap::Key* key);

MusicMap::Added* GameMusicMap_Add(MusicMap* map, MusicMap::Added* result, const MusicMap::Value* value);

NumberMap::Added* GameNumberMap_AddAgain(NumberMap* map, NumberMap::Added* result, const NumberMap::Value* value);
NumberMap* GameNumberMap_Construct(NumberMap* map);
NumberMap* GameNumberMap_ConstructAgain(NumberMap* map);
void GameNumberMap_Destruct(NumberMap* map);
void* GameNumberMap_FindOrAdd(NumberMap* map, const NumberMap::Key* key);
void GameNumberMap_FreeAll(NumberMap* map);
void GameNumberMap_FreeBelow(NumberMap::Node* node);

PlayerMap::Added* GamePlayerMap_Add(PlayerMap* map, PlayerMap::Added* result, const PlayerMap::Value* value);
PlayerMap::Place* GamePlayerMap_AddNear(PlayerMap* map, PlayerMap::Place* result, PlayerMap::Place guess, const PlayerMap::Value* value);
PlayerMap* GamePlayerMap_Construct(PlayerMap* map);
PlayerMap::Place* GamePlayerMap_EraseRange(PlayerMap* map, PlayerMap::Place* result, PlayerMap::Place first, PlayerMap::Place behind);
PlayerMap::Node* GamePlayerMap_LowerBound(PlayerMap* map, const PlayerMap::Key* key);
void GamePlayerMap_Next(PlayerMap::Place* place);
void GamePlayerMap_RotateRight(PlayerMap* map, PlayerMap::Node* node);

StringIntMap::Added* GameStringIntMap_Add(StringIntMap* map, StringIntMap::Added* result, const StringIntMap::Value* value);
StringIntMap::Added* GameStringIntMap_AddAgain(StringIntMap* map, StringIntMap::Added* result, const StringIntMap::Value* value);
StringIntMap* GameStringIntMap_Construct(StringIntMap* map);
void GameStringIntMap_Destruct(StringIntMap* map);

void GameStringMap_Clear(StringMap* map);
StringMap* GameStringMap_Construct(StringMap* map);
StringMap* GameStringMap_ConstructAgain(StringMap* map);
void GameStringMap_Destruct(StringMap* map);
StringMap::Place* GameStringMap_Find(StringMap* map, StringMap::Place* result, const StringMap::Key* key);
void GameStringMap_FreeAll(StringMap* map);

StringSet::Added* GameStringSet_Add(StringSet* map, StringSet::Added* result, const StringSet::Value* value);

void GraphicsList_AddLast(GraphicsList* list, const GraphicsList::Value* value);
GraphicsList* GraphicsList_Construct(GraphicsList* list);

IdSet::Added* IdSet_Add(IdSet* map, IdSet::Added* result, const IdSet::Value* value);
IdSet* IdSet_Construct(IdSet* map, const void*, const void*);

IntMap::Added* IntMap_Add(IntMap* map, IntMap::Added* result, const IntMap::Value* value);
void IntMap_Clear(IntMap* map);
IntMap* IntMap_Construct(IntMap* map, const void*, const void*);
IntMap::Place* IntMap_Erase(IntMap* map, IntMap::Place* result, IntMap::Place place);
void IntMap_FreeAll(IntMap* map);

void IntVector_AddLast(IntVector* vector, const int* value);
void IntVector_Clear(IntVector* vector);
IntVector* IntVector_Construct(IntVector* vector);
IntVector* IntVector_ConstructCopy(IntVector* vector, const IntVector* other);
void IntVector_Resize(IntVector* vector, Size count, int value);

KerningMap::Added* KerningMap_Add(KerningMap* map, KerningMap::Added* result, const KerningMap::Value* value);
KerningMap* KerningMap_Construct(KerningMap* map, const void*, const void*);
KerningMap* KerningMap_ConstructCopy(KerningMap* map, const KerningMap* other);
void KerningMap_FreeAll(KerningMap* map);

LetterMap::Added* LetterMap_Add(LetterMap* map, LetterMap::Added* result, const LetterMap::Value* value);
LetterMap* LetterMap_Construct(LetterMap* map, const void*, const void*);
void LetterMap_FreeAll(LetterMap* map);

LetterRectMap* LetterRectMap_Construct(LetterRectMap* map, const void*, const void*);
LetterRectMap* LetterRectMap_ConstructCopy(LetterRectMap* map, const LetterRectMap* other);
void LetterRectMap_FreeAll(LetterRectMap* map);

void LetterVector_AddLast(LetterVector* vector, const char16_t* value);
LetterVector* LetterVector_Construct(LetterVector* vector);
void LetterVector_Free(LetterVector* vector);
void LetterVector_Resize(LetterVector* vector, Size count, char16_t value);

LogicError* LogicError_Construct(LogicError* error, const String* message);

void MessageList_AddLast(MessageList* list, const MessageList::Value* value);
MessageList* MessageList_Construct(MessageList* list);
MessageList::Place* MessageList_Erase(MessageList* list, MessageList::Place* result, MessageList::Place place);
void MessageList_FreeAll(MessageList* list);

MusicMap::Added* MusicMap_Add(MusicMap* map, MusicMap::Added* result, const MusicMap::Value* value);
MusicMap* MusicMap_Construct(MusicMap* map, const void*, const void*);

NumberMap::Added* NumberMap_Add(NumberMap* map, NumberMap::Added* result, const NumberMap::Value* value);
NumberMap::Place* NumberMap_Find(NumberMap* map, NumberMap::Place* result, const NumberMap::Key* key);

void NumberPairList_AddLast(NumberPairList* list, const NumberPairList::Value* value);
void NumberPairList_AddLastAgain(NumberPairList* list, const NumberPairList::Value* value);
NumberPairList* NumberPairList_Construct(NumberPairList* list);

NumberSet::Added* NumberSet_Add(NumberSet* map, NumberSet::Added* result, const NumberSet::Value* value);
void NumberSet_Clear(NumberSet* map);
NumberSet* NumberSet_Construct(NumberSet* map, const void*, const void*);
NumberSet::Place* NumberSet_Erase(NumberSet* map, NumberSet::Place* result, NumberSet::Place place);
int NumberSet_EraseKey(NumberSet* map, const NumberSet::Key* key);
NumberSet::Place* NumberSet_Find(NumberSet* map, NumberSet::Place* result, const NumberSet::Key* key);
void NumberSet_FreeAll(NumberSet* map);

OverlayVector* OverlayVector_Construct(OverlayVector* vector);

PakFile* PakFile_Copy(PakFile* room, const PakFile* other);

PakList* PakList_Construct(PakList* list);
void PakList_Insert(PakList* list, PakList::Place place, const PakList::Value* value);

PakMap::Added* PakMap_Add(PakMap* map, PakMap::Added* result, const PakMap::Value* value);
PakMap* PakMap_Construct(PakMap* map, const void*, const void*);
void PakMap_FreeAll(PakMap* map);

IntMap* PictureNumbers_Construct();
IntMap::Place* PictureNumbers_EraseRange(IntMap::Place* result, IntMap::Place first, IntMap::Place behind);
IntMap::Place* PictureNumbers_Find(IntMap::Place* result, const IntMap::Key* key);
void* PictureNumbers_FindOrAdd(const IntMap::Key* key);

PieceVector* PieceVector_Construct(PieceVector* vector);
PiecePlace* PieceVector_Erase(PieceVector* vector, PiecePlace* result, PiecePlace from, PiecePlace to);
void PieceVector_Free(PieceVector* vector);
void PieceVector_Resize(PieceVector* vector, Size count, TexturePiece value);

PlayerMap::Value* PlayerEntry_Make(PlayerMap::Value* room, const String* name, const PlayerRecord* player);

void RectList_Insert(RectList* list, RectList::Place place, const RectList::Value* value);

void ResourceMap_Clear(StringIntMap* map);
StringIntMap* ResourceMap_ConstructAlone(StringIntMap* map);
void* ResourceMap_FindOrAdd(StringIntMap* map, const StringIntMap::Key* key);
void ResourceMap_FreeAll(StringIntMap* map);

SharedImageMap::Added* SharedImageMap_Add(SharedImageMap* map, SharedImageMap::Added* result, const SharedImageMap::Value* value);
SharedImageMap* SharedImageMap_Construct(SharedImageMap* map, const void*, const void*);
SharedImageMap::Place* SharedImageMap_Erase(SharedImageMap* map, SharedImageMap::Place* result, SharedImageMap::Place place);
void SharedImageMap_FreeAll(SharedImageMap* map);

StringArrayMap::Added* StringArrayMap_Add(StringArrayMap* map, StringArrayMap::Added* result, const StringArrayMap::Value* value);
StringArrayMap* StringArrayMap_Construct(StringArrayMap* map, const void*, const void*);
void StringArrayMap_FreeAll(StringArrayMap* map);

StringBoolMap::Added* StringBoolMap_Add(StringBoolMap* map, StringBoolMap::Added* result, const StringBoolMap::Value* value);
StringBoolMap* StringBoolMap_Construct(StringBoolMap* map, const void*, const void*);

StringDoubleMap::Added* StringDoubleMap_Add(StringDoubleMap* map, StringDoubleMap::Added* result, const StringDoubleMap::Value* value);
StringDoubleMap* StringDoubleMap_Construct(StringDoubleMap* map, const void*, const void*);
void StringDoubleMap_FreeAll(StringDoubleMap* map);

StringIntMap::Added* StringIntMap_Add(StringIntMap* map, StringIntMap::Added* result, const StringIntMap::Value* value);
StringIntMap::Place* StringIntMap_Erase(StringIntMap* map, StringIntMap::Place* result, StringIntMap::Place place);
StringIntMap::Place* StringIntMap_Find(StringIntMap* map, StringIntMap::Place* result, const StringIntMap::Key* key);
void StringIntMap_FreeAll(StringIntMap* map);

StringListMap* StringListMap_Construct(StringListMap* map, const void*, const void*);
void* StringListMap_FindOrAdd(StringListMap* map, const StringListMap::Key* key);
void StringListMap_FreeAll(StringListMap* map);

StringMap::Added* StringMap_Add(StringMap* map, StringMap::Added* result, const StringMap::Value* value);
StringMap* StringMap_Assign(StringMap* map, const StringMap* other);
StringMap* StringMap_ConstructCopy(StringMap* map, const StringMap* other);
void* StringMap_FindOrAdd(StringMap* map, const StringMap::Key* key);

StringNumberList* StringNumberList_Construct(StringNumberList* list);
void StringNumberList_FreeAll(StringNumberList* list);
void StringNumberList_Insert(StringNumberList* list, StringNumberList::Place place, const StringNumberList::Value* value);

void StringRange_Destroy(String* first, String* behind);

StringSet* StringSet_ConstructAlone(StringSet* map);
int StringSet_EraseKey(StringSet* map, const StringSet::Key* key);
StringSet::Place* StringSet_Find(StringSet* map, StringSet::Place* result, const StringSet::Key* key);
void StringSet_FreeAll(StringSet* map);

void StringVector_AddLast(StringVector* vector, const String* value);
StringVector* StringVector_Assign(StringVector* vector, const StringVector* other);
StringVector* StringVector_ConstructCopy(StringVector* vector, const StringVector* other);
void StringVector_Destruct(StringVector* vector);
StringVectorPlace* StringVector_Erase(StringVector* vector, StringVectorPlace* result, StringVectorPlace from, StringVectorPlace to);
StringVectorPlace* StringVector_EraseOne(StringVector* vector, StringVectorPlace* result, StringVectorPlace at);
StringVectorPlace* StringVector_InsertOne(StringVector* vector, StringVectorPlace* result, StringVectorPlace before, const String* value);

String* String_ConstructPlaces(String* text, TextPlace from, TextPlace to);

TransformList* TransformList_Construct(TransformList* list);

WideStringMap::Added* WideStringMap_Add(WideStringMap* map, WideStringMap::Added* result, const WideStringMap::Value* value);
WideStringMap* WideStringMap_Construct(WideStringMap* map, const void*, const void*);
void WideStringMap_FreeAll(WideStringMap* map);
}  // namespace pvzre::containers
