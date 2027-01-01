#pragma once
// Words and lists as the reader of commands makes them, and the reader itself (re/framework_input.md).
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/library.h"
#include "framework/misc/file_shared.h"
#include "framework/misc/text_maps.h"
#include "game/tables.h"

namespace pvzre {
struct DataElement { void* table; bool isList; };
struct SingleElement : DataElement { alignas(4) Text text; DataElement* value; };  // value: what follows an =
struct ListElement : DataElement { alignas(4) misc::Row<DataElement*> items; };
static_assert(In32Bits(sizeof(SingleElement) == 0x28 && offsetof(SingleElement, text) == 8 && sizeof(ListElement) == 0x20));
struct CommandParser : EncodingParser {
    int form;                       // what ends a command: CommandForm
    Text error;
    int line;
    misc::WideText command;
    misc::Map<DataElement*> names;  // what a word stands for
};
static_assert(In32Bits(offsetof(CommandParser, form) == 0x28 && offsetof(CommandParser, line) == 0x48 && offsetof(CommandParser, names) == 0x68));
enum CommandForm : int { kEndsWithSemicolon = 1, kEndsWithoutIndent = 2 };

ListElement* ListDataElement_Construct(ListElement* list);
void ListDataElement_Destruct(ListElement* list);
ListElement* ListDataElement_Assign(ListElement* list, const ListElement* from);
SingleElement* SingleDataElement_Construct(SingleElement* element);
SingleElement* SingleDataElement_ConstructText(SingleElement* element, const Text* text);

namespace misc {
using Strings = Row<Text>;
inline void Elements_Construct(Row<DataElement*>* row) { return Same<void>(containers::AddressVector_Construct, row); }
inline void Elements_Free(Row<DataElement*>* row) { return Same<void>(containers::AddressVector_Free, row); }
inline void Elements_Clear(Row<DataElement*>* row) { return Same<void>(containers::AddressVector_Clear, row); }
inline void Elements_Add(Row<DataElement*>* row, DataElement* const* element) { return Same<void>(containers::AddressVector_AddLast, row, element); }
inline void Strings_Erase(Strings* row, void* result, void* owner, Text* from, void* sameOwner, Text* to) { pvzre::containers::StringVector_Erase(reinterpret_cast<containers::StringVector*>(row), reinterpret_cast<containers::StringVectorPlace*>(result), containers::PlaceAt<containers::StringVectorPlace>(owner, from), containers::PlaceAt<containers::StringVectorPlace>(sameOwner, to)); }
inline void Strings_Construct(Strings* row) { return Same<void>(containers::AddressVector_ConstructEmpty, row); }
inline void Strings_Free(Strings* row) { return Same<void>(containers::StringVector_Destruct, row); }
inline void Strings_Add(Strings* row, const Text* text) { return Same<void>(containers::StringVector_AddLast, row, text); }
inline void Strings_Clear(Strings* row) { void* place[2]; Strings_Erase(row, place, row->owner, row->first, row->owner, row->behind); }
struct LocalStrings : Strings {
    LocalStrings() { Strings_Construct(this); }
    LocalStrings(const LocalStrings&) = delete; LocalStrings& operator=(const LocalStrings&) = delete;
    ~LocalStrings() { Strings_Free(this); }
};
struct LocalList : ListElement {
    LocalList() { ListDataElement_Construct(this); }
    LocalList(const LocalList&) = delete; LocalList& operator=(const LocalList&) = delete;
    ~LocalList() { ListDataElement_Destruct(this); }
};
template <class T> T* NewElement() { return static_cast<T*>(Library_New(sizeof(T))); }
// Texts of the program itself, by their place.
}  // namespace misc
}  // namespace pvzre
