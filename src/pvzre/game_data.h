#pragma once
#include <cstdint>

namespace pvzre {
// What our code still keeps at the original's places, by kind. Nothing else turns such a number into an address, so that a program without these places only has to change what stands here.
// (Texts have their own: game_text.h. Functions: REPLACE and PLACE_OF in replace.h.)

// A variable, or a table that the original holds among its variables.
template <class Value> Value& GameVariable(std::uint32_t place) { return *reinterpret_cast<Value*>(static_cast<std::uintptr_t>(place)); }

// Something that is only handed on or compared and never read by its type: a class's table of functions, its type's record, an identifier for DirectX.
inline void* GameAddress(std::uint32_t place) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(place)); }

// Where the address of a function of Windows stands, in the original's table of imports.
inline void* WindowsFunction(std::uint32_t slot) { return GameAddress(slot); }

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
