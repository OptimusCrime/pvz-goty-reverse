#pragma once
#include <cstddef>
#include <cstdint>
#include "game_text.h"

namespace pvzre {
// What our code still keeps at the original's places, by kind. Nothing else turns such a number into an address, so that a program without these places only has to change what stands here.
// (Texts have their own: game_text.h. Functions: REPLACE and PLACE_OF in replace.h.)

#ifdef PVZRE_OWN_PLACES
// The program of its own may keep its variables in room of its own. They lie twice as far apart as in the original: with 64 bits what holds addresses grows, at most to twice its size
// (tools/check_places.py). Each is reached from its own beginning. What they hold before anything runs: game/tables/first_values.cpp.
constexpr std::uintptr_t kFirstVariable = 0x71F000, kBehindVariables = 0x7E7000, kApart = 2;
alignas(16) inline std::byte g_variables[(kBehindVariables - kFirstVariable) * kApart];
// The functions of Windows and Steam, in the order of the original's table of imports, each as wide as an address.
constexpr std::uintptr_t kFirstImport = 0x6D5000, kBehindImports = 0x6D5498;
inline void* g_imports[(kBehindImports - kFirstImport) / sizeof(std::uint32_t)];
#endif

// Something that is only handed on or compared and never read by its type: a class's table of functions, its type's record, an identifier for DirectX; or the address of a variable.
inline void* GameAddress(std::uintptr_t place) {
#ifdef PVZRE_OWN_PLACES
    if (place >= kFirstVariable && place < kBehindVariables) return g_variables + (place - kFirstVariable) * kApart;
    if (place >= kFirstImport && place < kBehindImports) return &g_imports[(place - kFirstImport) / sizeof(std::uint32_t)];
#endif
    return reinterpret_cast<void*>(InPlayerCopy(place));
}

// A variable, or a table that the original holds among its variables.
template <class Value> Value& GameVariable(std::uintptr_t place) { return *static_cast<Value*>(GameAddress(place)); }

// Where the address of a function of Windows stands, in the original's table of imports.
inline void* WindowsFunction(std::uintptr_t slot) { return GameAddress(slot); }

// The same as a constant outside of functions. It holds only the place, so nothing has to run before the program's start to fill it; an ordinary pointer would be empty until then.
// It can not be copied: handed on as it is (to a template, or to "...") the place would arrive instead of the address. There, say At().
template <class Value> struct GamePlace {
    std::uint32_t place;
    constexpr GamePlace(std::uint32_t where) : place(where) {}
    GamePlace(const GamePlace&) = delete;
    GamePlace& operator=(const GamePlace&) = delete;
    Value* At() const { return static_cast<Value*>(GameAddress(place)); }
    operator Value*() const { return At(); }
    Value* operator->() const { return At(); }
};
using WindowsPlace = GamePlace<void>;  // for WindowsFunction
}  // namespace pvzre
