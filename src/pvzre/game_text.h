#pragma once
#include <cstdint>

namespace pvzre {
// A text of the game by its place in the original's data. All of them go through here: the texts are the game's and are never in our sources, only read from the player's own copy.
inline const char* GameText(std::uint32_t place) { return reinterpret_cast<const char*>(static_cast<std::uintptr_t>(place)); }
inline const char16_t* GameWideText(std::uint32_t place) { return reinterpret_cast<const char16_t*>(static_cast<std::uintptr_t>(place)); }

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
