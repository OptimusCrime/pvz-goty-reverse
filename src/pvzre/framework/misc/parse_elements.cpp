// Words and lists as the reader of commands makes them (re/framework_input.md).
#include "framework/tables/file_tables.h"
#include "framework/tables/virtual_call.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/parse_elements.h"

namespace pvzre {
using namespace misc;
namespace {
constexpr GamePlace<void> g_elementTable{0x702034};
constexpr GamePlace<void> g_singleTable{0x702040};
constexpr GamePlace<void> g_listTable{0x70204C};

void DeleteElement(DataElement* element) { if (element) CallVirtual(element, &DeletableTable::Delete, 1); }
DataElement* Duplicate(DataElement* element) { return CallVirtual(element, &ElementTable::Duplicate); }
template <class T, class Destruct> T* DeleteWith(T* element, int flags, Destruct destruct) {
    destruct(element);
    if (flags & 1) Library_Delete(element);
    return element;
}
void AddCopies(ListElement* list, const ListElement* from) {
    for (int i = 0; i < from->items.Count(); ++i) {
        DataElement* const copy = Duplicate(from->items.first[i]);
        Elements_Add(&list->items, &copy);
    }
}
}  // namespace

DataElement* DataElement_Construct(DataElement* element) {
    element->table = g_elementTable;
    element->isList = false;
    return element;
}
REPLACE(0x60FA30, 0, DataElement_Construct, ecx)
void DataElement_Destruct(DataElement* element) { element->table = g_elementTable; }
REPLACE_VOID(0x60FA80, 0, DataElement_Destruct, ecx)
DataElement* DataElement_Delete(DataElement* element, int flags) { return DeleteWith(element, flags, DataElement_Destruct); }
REPLACE(0x60FA50, 4, DataElement_Delete, ecx, s0)

SingleElement* SingleDataElement_Construct(SingleElement* element) {
    DataElement_Construct(element);
    element->table = g_singleTable;
    String_ConstructEmpty(&element->text);
    element->value = nullptr;
    return element;
}
REPLACE(0x60FAA0, 0, SingleDataElement_Construct, ecx)
SingleElement* SingleDataElement_ConstructText(SingleElement* element, const Text* text) {
    DataElement_Construct(element);
    element->table = g_singleTable;
    String_Copy(&element->text, text);
    element->value = nullptr;
    return element;
}
REPLACE(0x60FB10, 4, SingleDataElement_ConstructText, ecx, s0)
void SingleDataElement_Destruct(SingleElement* element) {
    element->table = g_singleTable;
    DeleteElement(element->value);
    String_Free(&element->text);
    DataElement_Destruct(element);
}
REPLACE_VOID(0x60FB90, 0, SingleDataElement_Destruct, ecx)
SingleElement* SingleDataElement_Delete(SingleElement* element, int flags) { return DeleteWith(element, flags, SingleDataElement_Destruct); }
REPLACE(0x60FAE0, 4, SingleDataElement_Delete, ecx, s0)
SingleElement* SingleDataElement_Duplicate(SingleElement* element) {
    auto* const copy = NewElement<SingleElement>();
    copy->isList = element->isList;
    copy->table = g_singleTable;
    String_Copy(&copy->text, &element->text);
    copy->value = element->value;
    if (element->value) copy->value = Duplicate(element->value);
    return copy;
}
REPLACE(0x60FC30, 0, SingleDataElement_Duplicate, ecx)

ListElement* ListDataElement_Construct(ListElement* list) {
    DataElement_Construct(list);
    list->table = g_listTable;
    Elements_Construct(&list->items);
    list->isList = true;
    return list;
}
REPLACE(0x60FD10, 0, ListDataElement_Construct, ecx)
void ListDataElement_Destruct(ListElement* list) {
    list->table = g_listTable;
    for (int i = 0; i < list->items.Count(); ++i) DeleteElement(list->items.first[i]);
    Elements_Free(&list->items);
    Library_Delete(list->items.owner);
    DataElement_Destruct(list);
}
REPLACE_VOID(0x60FDC0, 0, ListDataElement_Destruct, ecx)
ListElement* ListDataElement_Delete(ListElement* list, int flags) { return DeleteWith(list, flags, ListDataElement_Destruct); }
REPLACE(0x60FD90, 4, ListDataElement_Delete, ecx, s0)
ListElement* ListDataElement_ConstructCopy(ListElement* list, const ListElement* from) {
    ListDataElement_Construct(list);
    AddCopies(list, from);
    return list;
}
REPLACE(0x60FED0, 4, ListDataElement_ConstructCopy, ecx, s0)
ListElement* ListDataElement_Assign(ListElement* list, const ListElement* from) {
    for (int i = 0; i < list->items.Count(); ++i) DeleteElement(list->items.first[i]);
    Elements_Clear(&list->items);
    AddCopies(list, from);
    return list;
}
REPLACE(0x60FFF0, 4, ListDataElement_Assign, ecx, s0)
ListElement* ListDataElement_Duplicate(ListElement* list) { return ListDataElement_ConstructCopy(NewElement<ListElement>(), list); }
REPLACE(0x610140, 0, ListDataElement_Duplicate, ecx)
}  // namespace pvzre
