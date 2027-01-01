#pragma once
// Texts, growing rows and rings of the original's, as the widgets fill and empty them.
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include "framework/texts.h"
#include "game_data.h"
#include <algorithm>
#include <cstring>

#include "framework/library.h"
#include "framework/widgets/widget_shared.h"

namespace pvzre {

inline const char* LettersOf(const Text& text) { return text.capacity < sizeof text.inside ? text.inside : text.elsewhere; }
inline int LengthOf(const Text& text) { return static_cast<int>(text.size); }
inline void MakeEmpty(Text& text) {
    text.capacity = sizeof text.inside - 1;
    text.size = 0;
    text.inside[0] = 0;
}
struct OwnText : Text {  // one that goes with its block of code
    OwnText() { MakeEmpty(*this); }
    explicit OwnText(const Text* from) { String_Copy(this, from); }
    OwnText(const Text* from, int start, int length) { String_Part(this, from, start, length); }
    ~OwnText() { String_Free(this); }
    OwnText(const OwnText&) = delete; OwnText& operator=(const OwnText&) = delete;
};

// Every list has a word on the heap that leads back to it: its places know their list by that.
template <class List> void GiveOwner(List& list) {
    auto* back = static_cast<List**>(Library_New(sizeof(List*)));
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
    T* fresh = static_cast<T*>(Library_New(more * sizeof(T)));
    std::copy(row.first, row.first + at, fresh);
    fresh[at] = value;
    std::copy(row.first + at, row.behind, fresh + at + 1);
    if (row.first) Library_Delete(row.first);
    row.first = fresh;
    row.behind = fresh + count + 1;
    row.room = fresh + more;
}
template <class T> void Row_Erase(Row<T>& row, int at) {
    std::copy(row.first + at + 1, row.behind, row.first + at);
    --row.behind;
}
template <class T> void Row_Destruct(Row<T>& row) {
    if (row.first) Library_Delete(row.first);
    row.first = row.behind = row.room = nullptr;
    Library_Delete(row.owner);
}

template <class T> void Chain_Construct(Chain<T>& chain) {
    GiveOwner(chain);
    auto* end = static_cast<ChainNode<T>*>(Library_New(sizeof(ChainNode<T>)));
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
        Library_Delete(node);
        node = next;
    }
}
template <class T> void Chain_Destruct(Chain<T>& chain) {
    Chain_Clear(chain);
    Library_Delete(chain.end);
    chain.end = nullptr;
    Library_Delete(chain.owner);
}
struct EditWhole : Edit {
    Text textBefore; int caretBefore, otherEndBefore;  // for one step back
    int lastEdit;                                      // where the caret was; writing on there is still the same step
};
static_assert(In32Bits(offsetof(EditWhole, textBefore) == 0x124 && offsetof(EditWhole, lastEdit) == 0x148));
Text* EditWidget_GetDisplayString(Edit* edit);
inline void SetTable(void* object, std::uint32_t table) { *static_cast<void**>(object) = GameAddress(table); }  // the original's functions of this kind
template <class T> T* Gone(T* object, int how) {  // with its memory, if asked for
    if (how & 1) Library_Delete(object);
    return object;
}
inline void DeleteObject(void* object) { if (object) CallVirtual(object, &ContainerTable::Delete, 1); }  // with its memory
}  // namespace pvzre
