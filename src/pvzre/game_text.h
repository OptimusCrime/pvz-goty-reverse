#pragma once
#include <cstddef>
#include <cstdint>

#if defined(PVZRE_OWN_PROGRAM) && UINTPTR_MAX > 0xFFFFFFFF && !defined(PVZRE_OWN_PLACES)
#define PVZRE_OWN_PLACES  // the program of its own with its variables in room of their own (game_data.h); with 64 bits there is no other way
#endif

namespace pvzre {
constexpr std::uint32_t kFirstPlace = 0x400000;  // where the original lies in memory
#ifdef PVZRE_OWN_PLACES
// Room for the constants of the player's own copy; own_program/player_copy.cpp fills it at the start. Its address is known from the beginning, so a constant may be made from a place in it
// before anything is there.
constexpr std::uint32_t kBehindPlaces = 0x85C000;
alignas(0x1000) inline std::byte g_playerCopy[kBehindPlaces - kFirstPlace];
inline std::uintptr_t InPlayerCopy(std::uintptr_t place) { return reinterpret_cast<std::uintptr_t>(g_playerCopy) + (place - kFirstPlace); }
#else
inline std::uintptr_t InPlayerCopy(std::uintptr_t place) { return place; }
#endif

// A text of the game by its place in the original's data. All of them go through here: the texts are the game's and are never in our sources, only read from the player's own copy.
inline const char* GameText(std::uintptr_t place) { return reinterpret_cast<const char*>(InPlayerCopy(place)); }
inline const char16_t* GameWideText(std::uintptr_t place) { return reinterpret_cast<const char16_t*>(InPlayerCopy(place)); }

// The name of such a text as a constant. It holds only the place; the text is looked up when it is used, not before the program starts.
// It can not be copied: handed on as it is (to a template, or to "...") the place would arrive instead of the text.
struct GameTextAt {
    std::uint32_t place;
    constexpr GameTextAt(std::uint32_t where) : place(where) {}
    GameTextAt(const GameTextAt&) = delete;
    GameTextAt& operator=(const GameTextAt&) = delete;
    const char* Letters() const { return GameText(place); }
    operator const char*() const { return Letters(); }
};
}  // namespace pvzre
