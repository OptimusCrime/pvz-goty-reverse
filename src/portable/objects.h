#pragma once
// Objects as DirectX has them: the first word is the address of a table of functions, each of which takes the object first. Whoever holds one is counted.
#include <array>
#include <atomic>
#include <cstddef>
#include <initializer_list>

#include "portable/functions.h"

namespace portable {
constexpr int kWentWell = 0, kFailed = static_cast<int>(0x80004005), kNotAnswered = static_cast<int>(0x80004001), kNoSuchKind = static_cast<int>(0x80004002);
int NotAnswered();  // stands at the places of a table that nobody has asked for yet, and says so

// The places are those of the original: bytes in a table whose addresses have four.
struct Entry {
    std::size_t place;
    void* function;
    template <class Result, class... Places> Entry(std::size_t place, Result (*function)(Places...)) : place(place), function(reinterpret_cast<void*>(function)) {}
};
template <std::size_t kCount> std::array<void*, kCount> MakeTable(std::initializer_list<Entry> entries) {
    std::array<void*, kCount> table;
    table.fill(reinterpret_cast<void*>(NotAnswered));
    for (const Entry& entry : entries) table[entry.place / 4] = entry.function;
    return table;
}

struct Object {
    void* const* table;
    std::atomic<int> users = 1;
    void (*end)(Object*);
    Object(void* const* table, void (*end)(Object*)) : table(table), end(end) {}
    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
};
inline int Hold(Object* object) { return ++object->users; }
inline int LeaveObject(Object* object) {
    const int left = --object->users;
    if (left == 0) object->end(object);
    return left;
}
inline int AnswerSelf(Object* object, const void*, void** same) {  // asked for another view of the same object
    Hold(object);
    *same = object;
    return kWentWell;
}
constexpr std::size_t kAskFor = 0, kHold = 4, kLeave = 8;  // the first places of every table
}  // namespace portable
