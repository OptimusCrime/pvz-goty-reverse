#pragma once
// Words and lists as the reader of commands makes them, and the reader itself (re/framework_input.md).
#include "framework/library.h"
#include "framework/misc/file_shared.h"
#include "framework/misc/text_maps.h"
#include "game/tables.h"

namespace pvzre {
struct DataElement { void* table; bool isList; };
struct SingleElement : DataElement { alignas(4) Text text; DataElement* value; };  // value: what follows an =
struct ListElement : DataElement { alignas(4) misc::Row<DataElement*> items; };
static_assert(sizeof(SingleElement) == 0x28 && offsetof(SingleElement, text) == 8 && sizeof(ListElement) == 0x20);
struct CommandParser : EncodingParser {
    int form;                       // what ends a command: CommandForm
    Text error;
    int line;
    misc::WideText command;
    misc::Map<DataElement*> names;  // what a word stands for
};
static_assert(offsetof(CommandParser, form) == 0x28 && offsetof(CommandParser, line) == 0x48 && offsetof(CommandParser, names) == 0x68);
enum CommandForm : int { kEndsWithSemicolon = 1, kEndsWithoutIndent = 2 };

ListElement* ListDataElement_Construct(ListElement* list);
void ListDataElement_Destruct(ListElement* list);
ListElement* ListDataElement_Assign(ListElement* list, const ListElement* from);
SingleElement* SingleDataElement_Construct(SingleElement* element);
SingleElement* SingleDataElement_ConstructText(SingleElement* element, const Text* text);

namespace misc {
using Strings = Row<Text>;
ORIGINAL(0x616090, void, Elements_Construct, (Row<DataElement*>* row), REG(ecx, 0))
ORIGINAL(0x61BC50, void, Elements_Free, (Row<DataElement*>* row), REG(ecx, 0))
ORIGINAL(0x616150, void, Elements_Clear, (Row<DataElement*>* row), REG(ecx, 0))
ORIGINAL(0x5BD240, void, Elements_Add, (Row<DataElement*>* row, DataElement* const* element), STACK(1) REG(ecx, 0))
ORIGINAL(0x55E350, void, Strings_Erase, (Strings* row, void* result, void* owner, Text* from, void* sameOwner, Text* to), STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x40A6B0, void, Strings_Construct, (Strings* row), STACK(0))
ORIGINAL(0x529580, void, Strings_Free, (Strings* row), REG(esi, 0))
ORIGINAL(0x529630, void, Strings_Add, (Strings* row, const Text* text), STACK(1) REG(ebx, 0))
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
inline const char* Words(std::uint32_t at) { return reinterpret_cast<const char*>(at); }
}  // namespace misc
}  // namespace pvzre
