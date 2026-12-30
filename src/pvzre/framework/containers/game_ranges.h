#pragma once
// Runs of records, from the first to the one behind the last: copied, moved, filled, given up. Numbers and addresses go as bytes, records one after
// the other, which makes a difference where two runs overlap.
#include <type_traits>
#include <utility>

#include "game_string.h"

namespace pvzre::containers {
template <class T> inline constexpr bool kPlain = std::is_arithmetic_v<T> || std::is_pointer_v<T>;

// To the front, over records that exist. Gives the end of the copies.
template <class T> T* CopyRange(const T* first, const T* behind, T* to) {
    if constexpr (kPlain<T>) {
        const auto count = behind - first;
        if (count > 0) std::memmove(to, first, count * sizeof(T));
        return to + count;
    } else {
        for (; first != behind; ++first, ++to) *to = *first;
        return to;
    }
}
// To the back, the last one first: toBehind is where the copies end. Texts change places instead. Gives where the copies begin.
template <class T> T* CopyRangeBack(T* first, T* behind, T* toBehind) {
    if constexpr (kPlain<T>) {
        const auto count = behind - first;
        if (count > 0) std::memmove(toBehind - count, first, count * sizeof(T));
        return toBehind - count;
    } else {
        while (first != behind) {
            if constexpr (std::is_same_v<T, String>) (--toBehind)->Swap(*--behind);
            else *--toBehind = *--behind;
        }
        return toBehind;
    }
}
// Into room without records yet.
template <class T> T* CopyRangeNew(const T* first, const T* behind, T* room) {
    if constexpr (kPlain<T>) return CopyRange(first, behind, room);
    else {
        for (; first != behind; ++first, ++room)
            if (room) new (room) T(*first);
        return room;
    }
}
// The same for records that are not needed any more: texts hand over their letters and stay behind empty.
template <class T> T* MoveRangeNew(T* first, T* behind, T* room) {
    if constexpr (std::is_same_v<T, String>) {
        for (; first != behind; ++first, ++room) {
            if (room) new (room) String;
            room->Swap(*first);
        }
        return room;
    } else return CopyRangeNew(first, behind, room);
}
template <class T> T* FillRangeNew(T* room, Size count, const T& value) {
    for (; count > 0; --count, ++room)
        if (kPlain<T> || room) new (room) T(value);
    return room;
}
template <class T> void FillRange(T* first, T* behind, const T& value) {
    for (; first != behind; ++first) *first = value;
}
template <class T> void DestroyRange(T* first, T* behind) {
    if constexpr (!std::is_trivially_destructible_v<T>)
        for (; first != behind; ++first) first->~T();
}
}  // namespace pvzre::containers
