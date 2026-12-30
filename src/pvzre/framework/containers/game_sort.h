#pragma once
// Parts of the original's sorting (std::sort of its library) that are functions of their own. "before" says whether one record goes before another.
#include <algorithm>
#include <utility>

namespace pvzre::containers {
template <class T> using Before = bool (*)(const T*, const T*);
template <class T> struct SortRange { T *first, *last; };
inline constexpr int kManyRecords = 40;  // from here on the middle is chosen out of nine records

template <class T> void SwapRecords(T* a, T* b) { if (a != b) std::swap(*a, *b); }

// Puts three records in order.
template <class T> void SortThree(T* first, T* middle, T* last, Before<T> before) {
    if (before(middle, first)) SwapRecords(middle, first);
    if (before(last, middle)) SwapRecords(last, middle);
    if (before(middle, first)) SwapRecords(middle, first);
}
template <class T> void ChooseMiddle(T* first, T* middle, T* last, Before<T> before) {
    if (const auto count = last - first; count > kManyRecords) {
        const auto step = (count + 1) / 8;
        SortThree(first, first + step, first + 2 * step, before);
        SortThree(middle - step, middle, middle + step, before);
        SortThree(last - 2 * step, last - step, last, before);
        SortThree(first + step, middle, last - step, before);
    } else SortThree(first, middle, last, before);
}

// Parts the records about a middle: smaller ones before it, larger ones behind it. Gives the run of those that equal it.
template <class T> SortRange<T> PartRecords(T* first, T* last, Before<T> before) {
    const auto equal = [before](const T* a, const T* b) { return !before(a, b) && !before(b, a); };
    T* same = first + (last - first) / 2;
    ChooseMiddle(first, same, last - 1, before);
    T* behind = same + 1;
    while (first < same && equal(same - 1, same)) --same;
    while (behind < last && equal(behind, same)) ++behind;
    for (T *up = behind, *down = same;;) {  // not looked at yet: [first, down) and [up, last)
        for (; up < last; ++up) {
            if (before(same, up)) continue;
            if (before(up, same)) break;
            SwapRecords(behind++, up);
        }
        for (; first < down; --down) {
            if (before(down - 1, same)) continue;
            if (before(same, down - 1)) break;
            SwapRecords(--same, down - 1);
        }
        if (down == first && up == last) return {same, behind};
        if (down == first) {        // one that belongs before the middle, and no room there: the middle moves up
            if (behind != up) SwapRecords(same, behind);
            ++behind;
            SwapRecords(same++, up++);
        } else if (up == last) {    // the other way round
            SwapRecords(--down, --same);
            SwapRecords(same, --behind);
        } else SwapRecords(up++, --down);
    }
}

// The heap: the record at place i goes before none of those at 2i + 1 and 2i + 2. A value rises from the hole towards the top.
template <class T> void RaiseInHeap(T* heap, int hole, int top, T value, Before<T> before) {
    for (int parent = (hole - 1) / 2; top < hole && before(heap + parent, &value); parent = (hole - 1) / 2) {
        heap[hole] = heap[parent];
        hole = parent;
    }
    heap[hole] = value;
}
// Fills the hole from below, down to the end, and lets the value rise from there.
template <class T> void FillHole(T* heap, int hole, int count, T value, Before<T> before) {
    const int top = hole; int below = 2 * hole + 2;
    for (; below < count; below = 2 * below + 2) {
        if (before(heap + below, heap + below - 1)) --below;
        heap[hole] = heap[below];
        hole = below;
    }
    if (below == count) {
        heap[hole] = heap[count - 1];
        hole = count - 1;
    }
    RaiseInHeap(heap, hole, top, value, before);
}
template <class T> void MakeHeap(T* first, T* last, Before<T> before) {
    const int count = static_cast<int>(last - first);
    for (int hole = count / 2; hole > 0;) { --hole; FillHole(first, hole, count, first[hole], before); }
}
template <class T> void SortHeap(T* first, T* last, Before<T> before) {
    for (; last - first > 1; --last) {
        const T value = last[-1];
        last[-1] = *first;
        FillHole(first, 0, static_cast<int>(last - first) - 1, value, before);
    }
}
}  // namespace pvzre::containers
