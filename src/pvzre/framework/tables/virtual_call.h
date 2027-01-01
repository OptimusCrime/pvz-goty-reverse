#pragma once
// Calls through an object's table of virtual functions, with the arguments checked by the compiler.
//
// Each kind of object has a struct that names the entries of its table in the original's order (widget_tables.h, picture_tables.h ...); a kind that is made from another has its
// entries behind those of the other. A call names the entry:
//
//   CallVirtual(widget, &WidgetTable::Resize, x, y, width, height);
//
// The result is the one of the entry. CallVirtual<Shift*>(...) hands a pointer on as another view of the same record, as Same<> does (replace.h).
#include <type_traits>
#include "real.h"

#ifdef _M_IX86
#define PVZRE_TABLE_CALL __thiscall
#else
#define PVZRE_TABLE_CALL
#endif

namespace pvzre {
// In 32 bits a bool or a letter goes over as a whole word, as the original's callers do it: the checks compare the words.
#ifdef _M_IX86
template <class Place> using Passed = std::conditional_t<std::is_integral_v<Place> && sizeof(Place) < sizeof(int), int, Place>;
#else
template <class Place> using Passed = Place;
#endif
template <class Function> struct EntryType;
template <class Result, class... Places> struct EntryType<Result(Places...)> { using Type = Result(PVZRE_TABLE_CALL*)(void* self, Passed<Places>...); };
template <class Function> using Entry = typename EntryType<Function>::Type;

// A value as the entry wants it. Numbers may not change their kind, and pointers stay pointers, perhaps to another view of the same record.
template <class Number> inline constexpr bool kIsReal = std::is_floating_point_v<Number> || std::is_same_v<Number, Real>;
template <class Place, class Value> Place HandOver(Value value) {
    if constexpr (std::is_same_v<Place, Value>) return value;
    else if constexpr (std::is_pointer_v<Place> && std::is_null_pointer_v<Value>) return nullptr;
    else if constexpr (std::is_pointer_v<Place>) {
        static_assert(std::is_pointer_v<Value>, "a number where the entry wants a pointer");
        return (Place)value;
    } else {
        static_assert(!std::is_pointer_v<Value>, "a pointer where the entry wants a number");
        static_assert(kIsReal<Place> == kIsReal<Value>, "a whole number where the entry wants a real one, or the other way round");
        return static_cast<Place>(value);
    }
}

struct AsTheEntry;
template <class Wanted = AsTheEntry, class Object, class Table, class Result, class... Places, class... Arguments>
auto CallVirtual(Object* object, Result(PVZRE_TABLE_CALL* Table::*entry)(void*, Places...), Arguments... arguments) {
    static_assert(sizeof...(Places) == sizeof...(Arguments), "the entry takes another number of arguments");
    void* const self = (void*)object;
    const Table* const table = *static_cast<const Table* const*>(self);
    if constexpr (std::is_same_v<Wanted, AsTheEntry> || std::is_void_v<Result>) return (table->*entry)(self, HandOver<Places>(arguments)...);
    else return HandOver<Wanted>((table->*entry)(self, HandOver<Places>(arguments)...));
}

// Every table of an object that can be deleted this way begins with it: 1 gives its memory back too.
struct DeletableTable {
    Entry<void*(int how)> Delete;  // 0x0
};
}  // namespace pvzre
