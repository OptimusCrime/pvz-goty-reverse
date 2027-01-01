#pragma once
// Tables of virtual functions made from our own functions. Each kind of object has a function that makes its table: a copy of the table of the kind below it, and then the entries
// that are its own (our_widget_tables.cpp and the like):
//
//   ButtonTable MakeButtonTable() {
//       ButtonTable table{kWidgetTable.Ours()};
//       table.Delete = Ours<ButtonWidget_Delete>;
//
// The object goes over as void* and comes out as what our function takes; the other arguments must fit the entry as in a call (HandOver in virtual_call.h).
#include <cstdint>
#include <cstdlib>
#include "framework/tables/virtual_call.h"
#include "game_data.h"

namespace pvzre {
template <class Result, class... Places> using EntryPointer = Result(PVZRE_TABLE_CALL*)(void* self, Places...);

// A free function can not take its object in ecx as the original's do; __fastcall with an unused second argument does the same.
#ifdef _M_IX86
template <class Result, class... Places> using Bridge = Result(__fastcall*)(void* self, int unused, Places...);
#define PVZRE_BRIDGE(...) __fastcall Call(void* self, int, __VA_ARGS__)
#else
template <class Result, class... Places> using Bridge = EntryPointer<Result, Places...>;
#define PVZRE_BRIDGE(...) Call(void* self, __VA_ARGS__)
#endif

// What one of our functions takes in this place.
template <class Wanted, class Value> Wanted Receive(Value value) {
    if constexpr (std::is_reference_v<Wanted>) return *HandOver<std::remove_reference_t<Wanted>*>(value);
    else return HandOver<Wanted>(value);
}

template <auto function> struct OurFunction {
    template <class Result, class... Places> struct As {
        template <class Given, class Self, class... Wanted> static Result Hand(Given (*ours)(Self, Wanted...), void* self, Places... arguments) {
            static_assert(sizeof...(Wanted) == sizeof...(Places), "our function takes another number of arguments than the entry");
            if constexpr (std::is_void_v<Result>) ours(Receive<Self>(self), Receive<Wanted>(arguments)...);
            else return HandOver<Result>(ours(Receive<Self>(self), Receive<Wanted>(arguments)...));
        }
        static Result PVZRE_BRIDGE(Places... arguments) { return Hand(function, self, arguments...); }
    };
    template <class Result, class... Places> operator EntryPointer<Result, Places...>() const {
        const Bridge<Result, Places...> bridge = &As<Result, Places...>::Call;
        return reinterpret_cast<EntryPointer<Result, Places...>>(bridge);
    }
};
template <auto function> inline constexpr OurFunction<function> Ours{};

// A function that recording steps in front of (framework/app/recorded.h): the entry leads to its place in the original, where the hook stands while something is recorded.
template <std::uintptr_t place, auto function> struct HookedFunction {
#ifdef _M_IX86
    template <class Result, class... Places> operator EntryPointer<Result, Places...>() const { return reinterpret_cast<EntryPointer<Result, Places...>>(GameAddress(place)); }
#else
    template <class Result, class... Places> operator EntryPointer<Result, Places...>() const { return OurFunction<function>(); }
#endif
};
template <std::uintptr_t place, auto function> inline constexpr HookedFunction<place, function> Hooked{};

// Entries without a function of their own: what the original does there is nothing, or to say yes.
enum class Answer { Nothing, Yes, NotThere };
template <Answer answer> struct NoFunction {
    template <class Result, class... Places> struct As {
        static Result PVZRE_BRIDGE(Places...) {
            (void)self;
            if constexpr (answer == Answer::NotThere) std::abort();
            else if constexpr (answer == Answer::Yes) return true;
            else return Result();
        }
    };
    template <class Result, class... Places> operator EntryPointer<Result, Places...>() const {
        const Bridge<Result, Places...> bridge = &As<Result, Places...>::Call;
        return reinterpret_cast<EntryPointer<Result, Places...>>(bridge);
    }
};
inline constexpr NoFunction<Answer::Nothing> DoesNothing{};
inline constexpr NoFunction<Answer::Yes> SaysYes{};
inline constexpr NoFunction<Answer::NotThere> NotThere{};  // every kind above has one of its own; calling this is a mistake
inline constexpr NoFunction<Answer::NotThere> LeftOut{};   // adverts, licence, sign-in of testers and the crash report: nothing of ours comes here

// Where the table of one kind lies. An object's first word points there.
//
// In the original's process that is the original's own table. The 32-bit program of its own writes ours to the same place (Fill), so that its objects can be compared with the
// original's byte by byte; elsewhere the table lies where the compiler puts it.
template <class Table, Table (*make)()> struct TablePlace {
    std::uintptr_t original;
    const Table& Ours() const {
        static const Table table = make();
        return table;
    }
    void Fill() const { GameVariable<Table>(original) = Ours(); }
#ifdef _M_IX86
    operator void*() const { return GameAddress(original); }
#else
    operator void*() const { return const_cast<Table*>(&Ours()); }
#endif
};
}  // namespace pvzre
