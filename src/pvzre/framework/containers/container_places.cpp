// Places (iterators) in lists, maps and arrays. Copies differ in the registers they take, and some were compiled without the checks.
#include "game_lists.h"

namespace pvzre::containers {
// The node is written before anybody looks whether there is a container.
template <class Container> void SetPlace(typename Container::Place* place, typename Container::Node* node, const Container* container) {
    *place = {nullptr, node};
    CheckPlace(container != nullptr);
    place->proxy = container->proxy;
}

// Lists.
AddressList::Place* AddressList_NextPlace(AddressList::Place* place) { return place->Next(); }
REPLACE(0x55F580, 0, AddressList_NextPlace, ecx)
AddressList::Place* AddressList_NextPlaceAgain(AddressList::Place* place) { return place->Next(); }
REPLACE(0x5E8D30, 0, AddressList_NextPlaceAgain, ecx)
AddressList::Place* AddressList_NextPlaceOfGame(AddressList::Place* place) { return place->Next(); }
REPLACE(0x522110, 0, AddressList_NextPlaceOfGame, esi)
AddressList::Place* AddressList_NextPlaceAfter(AddressList::Place* place, AddressList::Place* result) { *result = *place; place->Next(); return result; }
REPLACE(0x5220D0, 0, AddressList_NextPlaceAfter, esi, edi)
AddressList::Place* AddressList_PreviousPlace(AddressList::Place* place) { return place->Previous(); }
REPLACE(0x560D90, 0, AddressList_PreviousPlace, ecx)
AddressList::Place* AddressList_PreviousPlaceAgain(AddressList::Place* place) { return place->Previous(); }
REPLACE(0x627570, 0, AddressList_PreviousPlaceAgain, ecx)
Address* AddressList_PlaceValue(const AddressList::Place* place) { return place->Get(); }
REPLACE(0x5E9670, 0, AddressList_PlaceValue, ecx)
Address* AddressList_PlaceValueAgain(const AddressList::Place* place) { return place->Get(); }
REPLACE(0x61A2F0, 0, AddressList_PlaceValueAgain, ecx)
Address* AddressList_PlaceValueOfGame(const AddressList::Place* place) { return place->Get(); }
REPLACE(0x522B30, 0, AddressList_PlaceValueOfGame, esi)
bool AddressList_PlaceEquals(const AddressList::Place* place, const AddressList::Place* other) { return place->IsAt(*other); }
REPLACE(0x55F5F0, 4, AddressList_PlaceEquals, ecx, s0)
void AddressList_MovePlace(AddressList::Place* place, AddressList::Place other) { CheckPlace(place->proxy == other.proxy); place->at = other.at; }
REPLACE_VOID(0x5618C0, 8, AddressList_MovePlace, ecx, s0, s1)
AddressList::Place* AddressList_MakePlace(AddressList::Place* result, AddressList::Node* node, const AddressList* list) { SetPlace(result, node, list); return result; }
REPLACE(0x61E910, 8, AddressList_MakePlace, ecx, s0, s1)
AddressList::Place* AddressList_Begin(const AddressList* list, AddressList::Place* result) { SetPlace(result, list->head->next, list); return result; }
REPLACE(0x61A0D0, 4, AddressList_Begin, ecx, s0)
AddressList::Place* AddressList_BeginAgain(const AddressList* list, AddressList::Place* result) { SetPlace(result, list->head->next, list); return result; }
REPLACE(0x5E2A00, 4, AddressList_BeginAgain, ecx, s0)
AddressList::Place* AddressList_BeginUnchecked(const AddressList* list, AddressList::Place* result) { *result = {list->proxy, list->head->next}; return result; }
REPLACE(0x521DF0, 0, AddressList_BeginUnchecked, ecx, eax)
AddressList::Place* AddressList_EndUnchecked(const AddressList* list, AddressList::Place* result) { *result = {list->proxy, list->head}; return result; }
REPLACE(0x5220C0, 0, AddressList_EndUnchecked, ecx, eax)

// Without checks, for searches: the two ends are turned into such places first.
template <class List> typename List::Place Unchecked(const typename List::Place& place) {
    const List* owner = place.proxy ? *place.proxy : nullptr;
    return {owner->proxy, place.at};
}
template <class List, class Wanted> typename List::Place FindIn(typename List::Place first, typename List::Place behind, const Wanted& wanted) {
    while (first.at != behind.at && !(first.at->value == wanted)) first.at = first.at->next;
    return first;
}
template <class List> typename List::Place* FindChecked(typename List::Place* result, typename List::Place first, typename List::Place behind, const typename List::Value& wanted) {
    const typename List::Place found = FindIn<List>(Unchecked<List>(first), Unchecked<List>(behind), wanted);
    CheckPlace(first.proxy == found.proxy);
    *result = {first.proxy, found.at};
    return result;
}
AddressList::Place* AddressList_PlaceUnchecked(const AddressList::Place* place, AddressList::Place* result) { *result = Unchecked<AddressList>(*place); return result; }
REPLACE(0x561BC0, 4, AddressList_PlaceUnchecked, ecx, s0)
AddressList::Place* AddressList_NextUnchecked(AddressList::Place* place) { place->at = place->at->next; return place; }
REPLACE(0x561940, 0, AddressList_NextUnchecked, ecx)
AddressList::Place* AddressList_NextUncheckedAgain(AddressList::Place* place) { place->at = place->at->next; return place; }
REPLACE(0x5F4220, 0, AddressList_NextUncheckedAgain, ecx)
Address* AddressList_ValueUnchecked(const AddressList::Place* place) { return &place->at->value; }
REPLACE(0x5618F0, 0, AddressList_ValueUnchecked, ecx)
Address* AddressList_ValueUncheckedAgain(const AddressList::Place* place) { return &place->at->value; }
REPLACE(0x6272E0, 0, AddressList_ValueUncheckedAgain, ecx)
bool AddressList_EqualUnchecked(const AddressList::Place* place, const AddressList::Place* other) { return place->at == other->at; }
REPLACE(0x5F4280, 4, AddressList_EqualUnchecked, ecx, s0)
AddressList::Place* AddressList_Find(AddressList::Place* result, AddressList::Place first, AddressList::Place behind, const Address* wanted) { return FindChecked<AddressList>(result, first, behind, *wanted); }
REPLACE(0x560DF0, 0, AddressList_Find, s0, s1, s2, s3, s4, s5)
AddressList::Place* AddressList_FindAgain(AddressList::Place* result, AddressList::Place first, AddressList::Place behind, const Address* wanted) { return FindChecked<AddressList>(result, first, behind, *wanted); }
REPLACE(0x5F2990, 0, AddressList_FindAgain, s0, s1, s2, s3, s4, s5)
AddressList::Place* AddressList_FindUnchecked(AddressList::Place* result, AddressList::Place first, AddressList::Place behind, const Address* wanted) { *result = FindIn<AddressList>(first, behind, *wanted); return result; }
REPLACE(0x561310, 0, AddressList_FindUnchecked, s0, s1, s2, s3, s4, s5)
StringList::Place* StringList_Find(StringList::Place* result, StringList::Place first, StringList::Place behind, const String* wanted) { return FindChecked<StringList>(result, first, behind, *wanted); }
REPLACE(0x6259A0, 0, StringList_Find, s0, s1, s2, s3, s4, s5)

// Maps.
bool IntMap_PlaceEquals(const IntMap::Place* place, const IntMap::Place* other) { return place->IsAt(*other); }
REPLACE(0x5E7C00, 4, IntMap_PlaceEquals, ecx, s0)
bool IntMap_PlaceEqualsAgain(const IntMap::Place* place, const IntMap::Place* other) { return place->IsAt(*other); }
REPLACE(0x630E30, 4, IntMap_PlaceEqualsAgain, ecx, s0)
bool IntMap_PlaceEqualsInGame(const IntMap::Place* place, const IntMap::Place* other) { return place->IsAt(*other); }
REPLACE(0x449690, 0, IntMap_PlaceEqualsInGame, edi, esi)
bool IntMap_PlaceDiffersInGame(const IntMap::Place* place, const IntMap::Place* other) { return !place->IsAt(*other); }
REPLACE(0x522140, 0, IntMap_PlaceDiffersInGame, edi, esi)
bool IntMap_PlaceDiffers(const IntMap::Place* place, const IntMap::Place* other) { return !place->IsAt(*other); }
REPLACE(0x5BEBD0, 4, IntMap_PlaceDiffers, ecx, s0)
IntMap::Value* IntMap_PlaceValue(const IntMap::Place* place) { return place->Get(); }
REPLACE(0x5C5430, 0, IntMap_PlaceValue, ecx)
IntMap::Value* IntMap_PlaceValueAgain(const IntMap::Place* place) { return place->Get(); }
REPLACE(0x5BEB90, 0, IntMap_PlaceValueAgain, ecx)
TimingRecord* TimingMap_PlaceValue(const TimingMap::Place* place) { return place->Get(); }
REPLACE(0x5ED1B0, 0, TimingMap_PlaceValue, ecx)
MusicRecord* MusicMap_PlaceValue(const MusicMap::Place* place) { return place->Get(); }
REPLACE(0x631350, 0, MusicMap_PlaceValue, ecx)
CharDataMap::Place* CharDataMap_NextPlace(CharDataMap::Place* place) { place->Next(); return place; }
REPLACE(0x5BEBB0, 0, CharDataMap_NextPlace, ecx)
IntMap::Place* IntMap_MakePlace(IntMap::Place* result, IntMap::Node* node, const IntMap* map) { SetPlace(result, node, map); return result; }
REPLACE(0x5EC020, 8, IntMap_MakePlace, ecx, s0, s1)
IntMap::Place* IntMap_MakePlaceAgain(IntMap::Place* result, IntMap::Node* node, const IntMap* map) { SetPlace(result, node, map); return result; }
REPLACE(0x631310, 8, IntMap_MakePlaceAgain, ecx, s0, s1)
IntMap::Place* IntMap_MakePlaceInGame(IntMap::Place* result, IntMap::Node* node, const IntMap* map) { SetPlace(result, node, map); return result; }
REPLACE(0x522B60, 0, IntMap_MakePlaceInGame, esi, eax, edi)
IntMap::Place* IntMap_Begin(const IntMap* map, IntMap::Place* result) { SetPlace(result, map->head->left, map); return result; }
REPLACE(0x614A50, 4, IntMap_Begin, ecx, s0)
IntMap::Place* IntMap_BeginAgain(const IntMap* map, IntMap::Place* result) { SetPlace(result, map->head->left, map); return result; }
REPLACE(0x630480, 4, IntMap_BeginAgain, ecx, s0)
IntMap::Place* IntMap_End(const IntMap* map, IntMap::Place* result) { SetPlace(result, map->head, map); return result; }
REPLACE(0x614AA0, 4, IntMap_End, ecx, s0)
IntMap::Place* IntMap_BeginUnchecked(const IntMap* map, IntMap::Place* result) { *result = {map->proxy, map->head->left}; return result; }
REPLACE(0x521F20, 0, IntMap_BeginUnchecked, ecx, eax)
IntMap::Place* IntMap_EndUnchecked(const IntMap* map, IntMap::Place* result) { *result = {map->proxy, map->head}; return result; }
REPLACE(0x4491D0, 0, IntMap_EndUnchecked, ecx, eax)
StringMap::Place* StringMap_FindInText(StringMap* map, StringMap::Place* result, const StringMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x614350, 8, StringMap_FindInText, ecx, s0, s1)
KerningMap::Place* GameKerningMap_Find(KerningMap* map, KerningMap::Place* result, const KerningMap::Key* key) { return map->Find(result, *key); }
REPLACE(0x521C90, 8, GameKerningMap_Find, edi, s0, s1)

// Arrays.
BytePlace* BytePlace_Advance(BytePlace* place, int count) { return place->Advance(count); }
REPLACE(0x63D7B0, 4, BytePlace_Advance, ecx, s0)
LetterPlace* LetterPlace_Advance(LetterPlace* place, int count) { return place->Advance(count); }
REPLACE(0x6211F0, 4, LetterPlace_Advance, ecx, s0)
IntPlace* IntPlace_Advance(IntPlace* place, int count) { return place->Advance(count); }
REPLACE(0x560C40, 4, IntPlace_Advance, ecx, s0)
DoublePlace* DoublePlace_Advance(DoublePlace* place, int count) { return place->Advance(count); }
REPLACE(0x625840, 4, DoublePlace_Advance, ecx, s0)
PiecePlace* PiecePlace_Advance(PiecePlace* place, int count) { return place->Advance(count); }
REPLACE(0x5C81F0, 4, PiecePlace_Advance, ecx, s0)
ColourPlace* ColourPlace_Advance(ColourPlace* place, int count) { return place->Advance(count); }
REPLACE(0x560D00, 4, ColourPlace_Advance, ecx, s0)
int BytePlace_Distance(const BytePlace* place, const BytePlace* from) { return place->Distance(*from); }
REPLACE(0x63D760, 4, BytePlace_Distance, ecx, s0)
int LetterPlace_Distance(const LetterPlace* place, const LetterPlace* from) { return place->Distance(*from); }
REPLACE(0x621260, 4, LetterPlace_Distance, ecx, s0)
int IntPlace_Distance(const IntPlace* place, const IntPlace* from) { return place->Distance(*from); }
REPLACE(0x560CB0, 4, IntPlace_Distance, ecx, s0)
int DoublePlace_Distance(const DoublePlace* place, const DoublePlace* from) { return place->Distance(*from); }
REPLACE(0x6212B0, 4, DoublePlace_Distance, ecx, s0)
int ColourPlace_Distance(const ColourPlace* place, const ColourPlace* from) { return place->Distance(*from); }
REPLACE(0x55F640, 4, ColourPlace_Distance, ecx, s0)
StringVectorPlace* StringVectorPlace_Plus(const StringVectorPlace* place, StringVectorPlace* result, int count) { StringVectorPlace moved = *place; *result = *moved.Advance(count); return result; }
REPLACE(0x529C10, 4, StringVectorPlace_Plus, eax, s0, ebx)
int* IntPlace_Value(const IntPlace* place) { return place->Value(); }
REPLACE(0x6211B0, 0, IntPlace_Value, ecx)
IntPlace* IntPlace_Make(IntPlace* result, int* record, const IntVector* vector) { return result->Construct(record, vector); }
REPLACE(0x5C5830, 8, IntPlace_Make, ecx, s0, s1)

// Letters copied to a place in an array, the last one first. The originals have places that run backwards for that.
LetterPlace* CopyReversed(LetterPlace* result, const char16_t* behind, const char16_t* first, LetterPlace to) {
    char16_t* letter = to.at;
    to.Advance(static_cast<int>(behind - first));
    while (behind != first) *letter++ = *--behind;
    *result = to;
    return result;
}
LetterPlace* Letters_CopyReversed(LetterPlace* result, const char16_t* behind, const char16_t* first, LetterPlace to, int, int, int) { return CopyReversed(result, behind, first, to); }
REPLACE(0x6270B0, 0, Letters_CopyReversed, s0, s1, s2, s3, s4, s5, s6, s7)
LetterPlace* Letters_CopyReversedPlaces(LetterPlace* result, int, const char16_t* behind, int, const char16_t* first, LetterPlace to) { return CopyReversed(result, behind, first, to); }
REPLACE(0x6265C0, 0, Letters_CopyReversedPlaces, s0, s1, s2, s3, s4, s5, s6)
}  // namespace pvzre::containers
