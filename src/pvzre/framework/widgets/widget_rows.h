#pragma once
// Texts, growing rows and rings of the original's, as the widgets fill and empty them.
#include <algorithm>
#include <cstring>

#include "framework/widgets/widget_shared.h"
#include "game/object_calls.h"

namespace pvzre {
THIS_AND(0x405880, void, Label_Assign, (Text* text, const Text* from), STACK(1))
THIS_AND(0x40AEE0, Text*, Label_Copy, (Text* room, const Text* from), STACK(1))
THIS_AND(0x52AF00, Text*, Label_Repeat, (Text* room, int count, int letter), STACK(2) STACK(1))
ORIGINAL(0x433900, Text*, Label_Part, (Text* room, const Text* from, int start, int length), STACK(3) REG(esi, 0) REG(edx, 1) REG(ecx, 2))
ORIGINAL(0x421F40, Text*, Label_Join, (Text* room, const Text* first, const Text* second), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x4498A0, Text*, Label_JoinLetters, (Text* room, const char* first, const Text* second), STACK(2) REG(esi, 0) REG(edi, 1))
THIS_AND(0x460390, void, Label_AddLetter, (Text* text, int letter), STACK(1))
ORIGINAL(0x68EAD7, void*, Widget_NewArray, (int size), STACK(0))
ORIGINAL(0x6A00DB, void, Widget_FreeArray, (void* block), STACK(0))

inline const char* LettersOf(const Text& text) { return text.capacity < sizeof text.inside ? text.inside : text.elsewhere; }
inline int LengthOf(const Text& text) { return static_cast<int>(text.size); }
inline void MakeEmpty(Text& text) {
    text.capacity = sizeof text.inside - 1;
    text.size = 0;
    text.inside[0] = 0;
}
struct OwnText : Text {  // one that goes with its block of code
    OwnText() { MakeEmpty(*this); }
    explicit OwnText(const Text* from) { Label_Copy(this, from); }
    OwnText(const Text* from, int start, int length) { Label_Part(this, from, start, length); }
    ~OwnText() { Label_Free(this); }
    OwnText(const OwnText&) = delete; OwnText& operator=(const OwnText&) = delete;
};

// Every list has a word on the heap that leads back to it: its places know their list by that.
template <class List> void GiveOwner(List& list) {
    auto* back = static_cast<List**>(Widget_NewBlock(sizeof(List*)));
    *back = &list;
    list.owner = back;
}

template <class T> void Row_Construct(Row<T>& row) {
    GiveOwner(row);
    row.first = row.behind = row.room = nullptr;
}
template <class T> void Row_Insert(Row<T>& row, int at, const T& value) {  // for plain values; half as much room again when it is full
    const int count = row.Count(), room = static_cast<int>(row.room - row.first);
    if (count < room) {
        const T kept = value;
        std::copy_backward(row.first + at, row.behind, row.behind + 1);
        row.first[at] = kept;
        ++row.behind;
        return;
    }
    const int more = std::max(room + room / 2, count + 1);
    T* fresh = static_cast<T*>(Widget_NewBlock(more * sizeof(T)));
    std::copy(row.first, row.first + at, fresh);
    fresh[at] = value;
    std::copy(row.first + at, row.behind, fresh + at + 1);
    if (row.first) Widget_FreeBlock(row.first);
    row.first = fresh;
    row.behind = fresh + count + 1;
    row.room = fresh + more;
}
template <class T> void Row_Erase(Row<T>& row, int at) {
    std::copy(row.first + at + 1, row.behind, row.first + at);
    --row.behind;
}
template <class T> void Row_Destruct(Row<T>& row) {
    if (row.first) Widget_FreeBlock(row.first);
    row.first = row.behind = row.room = nullptr;
    Widget_FreeBlock(row.owner);
}

template <class T> void Chain_Construct(Chain<T>& chain) {
    GiveOwner(chain);
    auto* end = static_cast<ChainNode<T>*>(Widget_NewBlock(sizeof(ChainNode<T>)));
    end->next = end->before = end;
    chain.end = end;
    chain.count = 0;
}
template <class T> void Chain_Clear(Chain<T>& chain) {  // the ring is closed first, then the nodes go
    ChainNode<T>* node = chain.First();
    chain.end->next = chain.end->before = chain.end;
    chain.count = 0;
    while (node != chain.end) {
        ChainNode<T>* next = node->next;
        Widget_FreeBlock(node);
        node = next;
    }
}
template <class T> void Chain_Destruct(Chain<T>& chain) {
    Chain_Clear(chain);
    Widget_FreeBlock(chain.end);
    chain.end = nullptr;
    Widget_FreeBlock(chain.owner);
}
struct EditWhole : Edit {
    Text textBefore; int caretBefore, otherEndBefore;  // for one step back
    int lastEdit;                                      // where the caret was; writing on there is still the same step
};
static_assert(offsetof(EditWhole, textBefore) == 0x124 && offsetof(EditWhole, lastEdit) == 0x148);
Text* EditWidget_GetDisplayString(Edit* edit);
inline void SetTable(void* object, std::uint32_t table) { *static_cast<void**>(object) = reinterpret_cast<void*>(table); }  // the original's functions of this kind
template <class T> T* Gone(T* object, int how) {  // with its memory, if asked for
    if (how & 1) Widget_FreeBlock(object);
    return object;
}
inline void DeleteObject(void* object) { if (object) CallVirtual<void>(object, kDelete, 1); }  // with its memory
}  // namespace pvzre
