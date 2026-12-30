// Lists of addresses, numbers and small records: every copy the compiler made of their functions.
#include "game_lists.h"

namespace pvzre::containers {
AddressList* AddressList_Construct(AddressList* list) { list->Construct(); return list; }
REPLACE(0x55D240, 0, AddressList_Construct, ecx)
AddressList* AddressList_ConstructAgain(AddressList* list) { list->Construct(); return list; }
REPLACE(0x61BA00, 0, AddressList_ConstructAgain, ecx)
AddressList* AddressList_ConstructThird(AddressList* list) { list->Construct(); return list; }
REPLACE(0x45C0F0, 4, AddressList_ConstructThird, s0)
AddressList::Node* AddressList_NewHead() { return AddressList::NewHead(); }
REPLACE(0x55E520, 0, AddressList_NewHead, eax)
AddressList::Node* AddressList_NewHeadAgain() { return AddressList::NewHead(); }
REPLACE(0x620370, 0, AddressList_NewHeadAgain, eax)
AddressList::Node* AddressList_NewHeadThird() { return AddressList::NewHead(); }
REPLACE(0x45C280, 0, AddressList_NewHeadThird, eax)
AddressList::Node* AddressList_NewNode(AddressList::Node* next, AddressList::Node* previous, const AddressList::Value* value) { return AddressList::NewNode(next, previous, *value); }
REPLACE(0x55F830, 12, AddressList_NewNode, s0, s1, s2)
AddressList::Node* AddressList_NewNodeAgain(AddressList::Node* next, AddressList::Node* previous, const AddressList::Value* value) { return AddressList::NewNode(next, previous, *value); }
REPLACE(0x6204A0, 12, AddressList_NewNodeAgain, s0, s1, s2)
AddressList* AddressList_ConstructCopy(AddressList* list, const AddressList* other) { list->ConstructCopy(*other); return list; }
REPLACE(0x620220, 4, AddressList_ConstructCopy, ecx, s0)
void AddressList_CountUp(AddressList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x55F980, 4, AddressList_CountUp, ecx, s0)
void AddressList_Insert(AddressList* list, AddressList::Place place, const AddressList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x55E4C0, 12, AddressList_Insert, ecx, s0, s1, s2)
void AddressList_InsertAgain(AddressList* list, AddressList::Place place, const AddressList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x61BAB0, 12, AddressList_InsertAgain, ecx, s0, s1, s2)
void AddressList_InsertRange(AddressList* list, AddressList::Place place, AddressList::Place first, AddressList::Place behind, int) { list->InsertRange(place.at, first, behind); }
REPLACE_VOID(0x6271E0, 28, AddressList_InsertRange, ecx, s0, s1, s2, s3, s4, s5, s6)
AddressList::Place* AddressList_Erase(AddressList* list, AddressList::Place* result, AddressList::Place place) { return list->Erase(result, place); }
REPLACE(0x55D2C0, 12, AddressList_Erase, ecx, s0, s1, s2)
AddressList::Place* AddressList_EraseAgain(AddressList* list, AddressList::Place* result, AddressList::Place place) { return list->Erase(result, place); }
REPLACE(0x5E28A0, 12, AddressList_EraseAgain, ecx, s0, s1, s2)
void AddressList_RemoveLast(AddressList* list) { list->RemoveLast(); }
REPLACE_VOID(0x5BD060, 0, AddressList_RemoveLast, ecx)
AddressList::Value* AddressList_LastValue(AddressList* list) { return list->Last(); }
REPLACE(0x5BE5E0, 0, AddressList_LastValue, ecx)
AddressList::Value* AddressList_FirstValue(AddressList* list) { return list->Begin().Get(); }
REPLACE(0x45C0C0, 0, AddressList_FirstValue, eax)
void AddressList_Clear(AddressList* list) { list->Clear(); }
REPLACE_VOID(0x55F7B0, 0, AddressList_Clear, ecx)
void AddressList_ClearAgain(AddressList* list) { list->Clear(); }
REPLACE_VOID(0x6250A0, 0, AddressList_ClearAgain, ecx)
void AddressList_ClearThird(AddressList* list) { list->Clear(); }
REPLACE_VOID(0x45C300, 0, AddressList_ClearThird, esi)
void AddressList_FreeAll(AddressList* list) { list->FreeAll(); }
REPLACE_VOID(0x5E68A0, 0, AddressList_FreeAll, ecx)
void AddressList_FreeAllAgain(AddressList* list) { list->FreeAll(); }
REPLACE_VOID(0x620610, 0, AddressList_FreeAllAgain, ecx)
void AddressList_Destruct(AddressList* list) { list->Destruct(); }
REPLACE_VOID(0x55E470, 0, AddressList_Destruct, ecx)
void AddressList_DestructAgain(AddressList* list) { list->Destruct(); }
REPLACE_VOID(0x61BA80, 0, AddressList_DestructAgain, ecx)
void AddressList_DestructThird(AddressList* list) { list->Destruct(); }
REPLACE_VOID(0x45C150, 0, AddressList_DestructThird, eax)

NumberPairList* NumberPairList_Construct(NumberPairList* list) { list->Construct(); return list; }
REPLACE(0x55E3F0, 0, NumberPairList_Construct, ecx)
NumberPairList::Node* NumberPairList_NewHead() { return NumberPairList::NewHead(); }
REPLACE(0x55F690, 0, NumberPairList_NewHead, eax)
NumberPairList::Node* NumberPairList_NewHeadAgain() { return NumberPairList::NewHead(); }
REPLACE(0x4491A0, 0, NumberPairList_NewHeadAgain, eax)
NumberPairList::Node* NumberPairList_NewNode(NumberPairList::Node* next, NumberPairList::Node* previous, const NumberPairList::Value* value) { return NumberPairList::NewNode(next, previous, *value); }
REPLACE(0x5EAE80, 12, NumberPairList_NewNode, s0, s1, s2)
NumberPairList::Node* NumberPairList_NewNodeAgain(NumberPairList::Node* next, NumberPairList::Node* previous, const NumberPairList::Value* value) { return NumberPairList::NewNode(next, previous, *value); }
REPLACE(0x61CC20, 12, NumberPairList_NewNodeAgain, s0, s1, s2)
void NumberPairList_CountUp(NumberPairList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x61CD40, 4, NumberPairList_CountUp, ecx, s0)
void NumberPairList_Insert(NumberPairList* list, NumberPairList::Place place, const NumberPairList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x5E6840, 12, NumberPairList_Insert, ecx, s0, s1, s2)
void NumberPairList_InsertAgain(NumberPairList* list, NumberPairList::Place place, const NumberPairList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x6180B0, 12, NumberPairList_InsertAgain, ecx, s0, s1, s2)
void NumberPairList_AddLast(NumberPairList* list, const NumberPairList::Value* value) { list->AddLast(*value); }
REPLACE_VOID(0x5E33E0, 4, NumberPairList_AddLast, ecx, s0)
void NumberPairList_AddLastAgain(NumberPairList* list, const NumberPairList::Value* value) { list->AddLast(*value); }
REPLACE_VOID(0x614400, 4, NumberPairList_AddLastAgain, ecx, s0)

ModalList* ModalList_Construct(ModalList* list) { list->Construct(); return list; }
REPLACE(0x55D440, 0, ModalList_Construct, ecx)
ModalList::Node* ModalList_NewHead() { return ModalList::NewHead(); }
REPLACE(0x55E860, 0, ModalList_NewHead, eax)
ModalList::Node* ModalList_NewNode(ModalList::Node* next, ModalList::Node* previous, const ModalList::Value* value) { return ModalList::NewNode(next, previous, *value); }
REPLACE(0x560360, 12, ModalList_NewNode, s0, s1, s2)
void ModalList_CountUp(ModalList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x5604C0, 4, ModalList_CountUp, ecx, s0)
void ModalList_Insert(ModalList* list, ModalList::Place place, const ModalList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x55E800, 12, ModalList_Insert, ecx, s0, s1, s2)
void ModalList_AddLast(ModalList* list, const ModalList::Value* value) { list->AddLast(*value); }
REPLACE_VOID(0x55D4C0, 4, ModalList_AddLast, ecx, s0)

RectList::Node* RectList_NewNode(RectList::Node* next, RectList::Node* previous, const RectList::Value* value) { return RectList::NewNode(next, previous, *value); }
REPLACE(0x5C5620, 12, RectList_NewNode, s0, s1, s2)
void RectList_CountUp(RectList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x5C5770, 4, RectList_CountUp, ecx, s0)
void RectList_Insert(RectList* list, RectList::Place place, const RectList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x5C1DB0, 12, RectList_Insert, ecx, s0, s1, s2)

MessageList* MessageList_Construct(MessageList* list) { list->Construct(); return list; }
REPLACE(0x5E2950, 0, MessageList_Construct, ecx)
MessageList::Node* MessageList_NewHead() { return MessageList::NewHead(); }
REPLACE(0x5E5FF0, 0, MessageList_NewHead, eax)
MessageList::Node* MessageList_NewNode(MessageList::Node* next, MessageList::Node* previous, const MessageList::Value* value) { return MessageList::NewNode(next, previous, *value); }
REPLACE(0x5EA890, 12, MessageList_NewNode, s0, s1, s2)
void MessageList_CountUp(MessageList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x5EAA10, 4, MessageList_CountUp, ecx, s0)
void MessageList_Insert(MessageList* list, MessageList::Place place, const MessageList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x5E5EB0, 12, MessageList_Insert, ecx, s0, s1, s2)
void MessageList_AddLast(MessageList* list, const MessageList::Value* value) { list->AddLast(*value); }
REPLACE_VOID(0x5E2AC0, 4, MessageList_AddLast, ecx, s0)
MessageList::Place* MessageList_Erase(MessageList* list, MessageList::Place* result, MessageList::Place place) { return list->Erase(result, place); }
REPLACE(0x5E5F10, 12, MessageList_Erase, ecx, s0, s1, s2)
MessageList::Value* MessageList_LastValue(MessageList* list) { return list->Last(); }
REPLACE(0x5E2A60, 0, MessageList_LastValue, ecx)
void MessageList_FreeAll(MessageList* list) { list->FreeAll(); }
REPLACE_VOID(0x5E6120, 0, MessageList_FreeAll, ecx)
void MessageList_Destruct(MessageList* list) { list->Destruct(); }
REPLACE_VOID(0x5E29D0, 0, MessageList_Destruct, ecx)

PakList* PakList_Construct(PakList* list) { list->Construct(); return list; }
REPLACE(0x641180, 0, PakList_Construct, ecx)
PakList::Node* PakList_NewHead() { return PakList::NewHead(); }
REPLACE(0x6415C0, 0, PakList_NewHead, eax)
PakList::Node* PakList_NewNode(PakList::Node* next, PakList::Node* previous, const PakList::Value* value) { return PakList::NewNode(next, previous, *value); }
REPLACE(0x641C90, 12, PakList_NewNode, s0, s1, s2)
void PakList_CountUp(PakList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x641DF0, 4, PakList_CountUp, ecx, s0)
void PakList_Insert(PakList* list, PakList::Place place, const PakList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x641560, 12, PakList_Insert, ecx, s0, s1, s2)
}  // namespace pvzre::containers
