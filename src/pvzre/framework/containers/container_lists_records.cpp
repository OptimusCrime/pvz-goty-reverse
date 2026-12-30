// Lists of strings and of records that own something.
#include "game_lists.h"

namespace pvzre::containers {
StringList* StringList_Construct(StringList* list) { list->Construct(); return list; }
REPLACE(0x614F50, 0, StringList_Construct, ecx)
StringList::Node* StringList_NewHead() { return StringList::NewHead(); }
REPLACE(0x619F80, 0, StringList_NewHead, eax)
StringList::Node* StringList_NewNode(StringList::Node* next, StringList::Node* previous, const StringList::Value* value) { return StringList::NewNode(next, previous, *value); }
REPLACE(0x45C340, 12, StringList_NewNode, s0, s1, s2)
StringList* StringList_ConstructCopy(StringList* list, const StringList* other) { list->ConstructCopy(*other); return list; }
REPLACE(0x626D70, 4, StringList_ConstructCopy, ecx, s0)
void StringList_CountOne(StringList* list) { list->CountUp(1); }
REPLACE_VOID(0x45C3D0, 0, StringList_CountOne, ecx)
void StringList_Insert(StringList* list, StringList::Place place, const StringList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x45C2A0, 12, StringList_Insert, s0, s1, s2, ecx)
void StringList_AddLast(StringList* list, const StringList::Value* value) { list->AddLast(*value); }
REPLACE_VOID(0x45C180, 0, StringList_AddLast, ebx, eax)
void StringList_InsertRange(StringList* list, StringList::Place place, StringList::Place first, StringList::Place behind, int) { list->InsertRange(place.at, first, behind); }
REPLACE_VOID(0x627450, 28, StringList_InsertRange, ecx, s0, s1, s2, s3, s4, s5, s6)
StringList::Place* StringList_Erase(StringList* list, StringList::Place* result, StringList::Place place) { return list->Erase(result, place); }
REPLACE(0x615040, 12, StringList_Erase, ecx, s0, s1, s2)
void StringList_RemoveFirst(StringList* list) { list->RemoveFirst(); }
REPLACE_VOID(0x614FF0, 0, StringList_RemoveFirst, ecx)
void StringList_Clear(StringList* list) { list->Clear(); }
REPLACE_VOID(0x615120, 0, StringList_Clear, ecx)
void StringList_FreeAll(StringList* list) { list->FreeAll(); }
REPLACE_VOID(0x61A050, 0, StringList_FreeAll, ecx)
void StringList_Destruct(StringList* list) { list->Destruct(); }
REPLACE_VOID(0x614FD0, 0, StringList_Destruct, ecx)

StringNumberList* StringNumberList_Construct(StringNumberList* list) { list->Construct(); return list; }
REPLACE(0x5E3450, 0, StringNumberList_Construct, ecx)
StringNumberList::Node* StringNumberList_NewHead() { return StringNumberList::NewHead(); }
REPLACE(0x5E6940, 0, StringNumberList_NewHead, eax)
StringNumberList::Node* StringNumberList_NewNode(StringNumberList::Node* next, StringNumberList::Node* previous, const StringNumberList::Value* value) { return StringNumberList::NewNode(next, previous, *value); }
REPLACE(0x5EB070, 12, StringNumberList_NewNode, s0, s1, s2)
void StringNumberList_CountUp(StringNumberList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x5EB190, 4, StringNumberList_CountUp, ecx, s0)
void StringNumberList_Insert(StringNumberList* list, StringNumberList::Place place, const StringNumberList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x5E68E0, 12, StringNumberList_Insert, ecx, s0, s1, s2)
void StringNumberList_Clear(StringNumberList* list) { list->Clear(); }
REPLACE_VOID(0x5EAFD0, 0, StringNumberList_Clear, ecx)
void StringNumberList_FreeAll(StringNumberList* list) { list->FreeAll(); }
REPLACE_VOID(0x5E6A60, 0, StringNumberList_FreeAll, ecx)
void StringNumberList_Destruct(StringNumberList* list) { list->Destruct(); }
REPLACE_VOID(0x5E34D0, 0, StringNumberList_Destruct, ecx)

PopupAdList* PopupAdList_Construct(PopupAdList* list) { list->Construct(); return list; }
REPLACE(0x6151C0, 0, PopupAdList_Construct, ecx)
PopupAdList::Node* PopupAdList_NewHead() { return PopupAdList::NewHead(); }
REPLACE(0x61A190, 0, PopupAdList_NewHead, eax)
PopupAdList::Node* PopupAdList_NewNode(PopupAdList::Node* next, PopupAdList::Node* previous, const PopupAdList::Value* value) { return PopupAdList::NewNode(next, previous, *value); }
REPLACE(0x61E6D0, 12, PopupAdList_NewNode, s0, s1, s2)
void PopupAdList_CountUp(PopupAdList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x61E830, 4, PopupAdList_CountUp, ecx, s0)
void PopupAdList_Insert(PopupAdList* list, PopupAdList::Place place, const PopupAdList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x61A130, 12, PopupAdList_Insert, ecx, s0, s1, s2)
void PopupAdList_InsertRange(PopupAdList* list, PopupAdList::Place place, PopupAdList::Place first, PopupAdList::Place behind, int) { list->InsertRange(place.at, first, behind); }
REPLACE_VOID(0x627790, 28, PopupAdList_InsertRange, ecx, s0, s1, s2, s3, s4, s5, s6)
PopupAdList* PopupAdList_Assign(PopupAdList* list, const PopupAdList* other) { list->Assign(*other); return list; }
REPLACE(0x615290, 4, PopupAdList_Assign, ecx, s0)
PopupAdList::Place* PopupAdList_Erase(PopupAdList* list, PopupAdList::Place* result, PopupAdList::Place place) { return list->Erase(result, place); }
REPLACE(0x615370, 12, PopupAdList_Erase, ecx, s0, s1, s2)
void PopupAdList_Clear(PopupAdList* list) { list->Clear(); }
REPLACE_VOID(0x615450, 0, PopupAdList_Clear, ecx)
void PopupAdList_FreeAll(PopupAdList* list) { list->FreeAll(); }
REPLACE_VOID(0x61A2B0, 0, PopupAdList_FreeAll, ecx)
void PopupAdList_Destruct(PopupAdList* list) { list->Destruct(); }
REPLACE_VOID(0x615240, 0, PopupAdList_Destruct, ecx)

GraphicsList* GraphicsList_Construct(GraphicsList* list) { list->Construct(); return list; }
REPLACE(0x5BCF70, 0, GraphicsList_Construct, ecx)
GraphicsList::Node* GraphicsList_NewHead() { return GraphicsList::NewHead(); }
REPLACE(0x5BF9D0, 0, GraphicsList_NewHead, eax)
GraphicsList::Node* GraphicsList_NewNode(GraphicsList::Node* next, GraphicsList::Node* previous, const GraphicsList::Value* value) { return GraphicsList::NewNode(next, previous, *value); }
REPLACE(0x5C2CB0, 12, GraphicsList_NewNode, s0, s1, s2)
void GraphicsList_CountUp(GraphicsList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x5C2E00, 4, GraphicsList_CountUp, ecx, s0)
void GraphicsList_Insert(GraphicsList* list, GraphicsList::Place place, const GraphicsList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x5BF970, 12, GraphicsList_Insert, ecx, s0, s1, s2)
void GraphicsList_AddLast(GraphicsList* list, const GraphicsList::Value* value) { list->AddLast(*value); }
REPLACE_VOID(0x5BCFF0, 4, GraphicsList_AddLast, ecx, s0)

TransformList* TransformList_Construct(TransformList* list) { list->Construct(); return list; }
REPLACE(0x5BCEF0, 0, TransformList_Construct, ecx)
TransformList::Node* TransformList_NewHead() { return TransformList::NewHead(); }
REPLACE(0x5BF850, 0, TransformList_NewHead, eax)

FontLayerList* FontLayerList_Construct(FontLayerList* list) { list->Construct(); return list; }
REPLACE(0x5BE4D0, 0, FontLayerList_Construct, ecx)
FontLayerList::Node* FontLayerList_NewHead() { return FontLayerList::NewHead(); }
REPLACE(0x5C1360, 0, FontLayerList_NewHead, eax)
FontLayerList::Node* FontLayerList_NewNode(FontLayerList::Node* next, FontLayerList::Node* previous, const FontLayerList::Value* value) { return FontLayerList::NewNode(next, previous, *value); }
REPLACE(0x5C4950, 12, FontLayerList_NewNode, s0, s1, s2)
void FontLayerList_CountUp(FontLayerList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x5C4AB0, 4, FontLayerList_CountUp, ecx, s0)
void FontLayerList_Insert(FontLayerList* list, FontLayerList::Place place, const FontLayerList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x5C1300, 12, FontLayerList_Insert, ecx, s0, s1, s2)
void FontLayerList_Clear(FontLayerList* list) { list->Clear(); }
REPLACE_VOID(0x5C48B0, 0, FontLayerList_Clear, ecx)
void FontLayerList_Destruct(FontLayerList* list) { list->Destruct(); }
REPLACE_VOID(0x5BE550, 0, FontLayerList_Destruct, ecx)

ActiveLayerList* ActiveLayerList_Construct(ActiveLayerList* list) { list->Construct(); return list; }
REPLACE(0x5BE950, 0, ActiveLayerList_Construct, ecx)
ActiveLayerList::Node* ActiveLayerList_NewHead() { return ActiveLayerList::NewHead(); }
REPLACE(0x5C1B10, 0, ActiveLayerList_NewHead, eax)
ActiveLayerList::Node* ActiveLayerList_NewNode(ActiveLayerList::Node* next, ActiveLayerList::Node* previous, const ActiveLayerList::Value* value) { return ActiveLayerList::NewNode(next, previous, *value); }
REPLACE(0x5C5120, 12, ActiveLayerList_NewNode, s0, s1, s2)
void ActiveLayerList_CountUp(ActiveLayerList* list, unsigned more) { list->CountUp(more); }
REPLACE_VOID(0x5C52A0, 4, ActiveLayerList_CountUp, ecx, s0)
void ActiveLayerList_Insert(ActiveLayerList* list, ActiveLayerList::Place place, const ActiveLayerList::Value* value) { list->Insert(place.at, *value); }
REPLACE_VOID(0x5C1AB0, 12, ActiveLayerList_Insert, ecx, s0, s1, s2)
void ActiveLayerList_InsertRange(ActiveLayerList* list, ActiveLayerList::Place place, ActiveLayerList::Place first, ActiveLayerList::Place behind, int) { list->InsertRange(place.at, first, behind); }
REPLACE_VOID(0x5C9A10, 28, ActiveLayerList_InsertRange, ecx, s0, s1, s2, s3, s4, s5, s6)
ActiveLayerList* ActiveLayerList_Assign(ActiveLayerList* list, const ActiveLayerList* other) { list->Assign(*other); return list; }
REPLACE(0x5BEA30, 4, ActiveLayerList_Assign, ecx, s0)
ActiveLayerList::Place* ActiveLayerList_Erase(ActiveLayerList* list, ActiveLayerList::Place* result, ActiveLayerList::Place place) { return list->Erase(result, place); }
REPLACE(0x5C9BD0, 12, ActiveLayerList_Erase, ecx, s0, s1, s2)
void ActiveLayerList_Clear(ActiveLayerList* list) { list->Clear(); }
REPLACE_VOID(0x5BEAF0, 0, ActiveLayerList_Clear, ecx)
void ActiveLayerList_FreeAll(ActiveLayerList* list) { list->FreeAll(); }
REPLACE_VOID(0x5C1C40, 0, ActiveLayerList_FreeAll, ecx)
void ActiveLayerList_Destruct(ActiveLayerList* list) { list->Destruct(); }
REPLACE_VOID(0x5BE9D0, 0, ActiveLayerList_Destruct, ecx)
}  // namespace pvzre::containers
