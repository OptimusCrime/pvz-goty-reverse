#pragma once
// What the framework hands around everywhere: places, colours, texts, a canvas (re/records.md).
#include <cstddef>
#include <cstdint>

#include "layout.h"

namespace pvzre {
struct Rect { int x, y, width, height; };
struct Shift { int x, y; };
struct Colour { int red, green, blue, alpha; };
struct Text { int unused; union { char inside[16]; char* elsewhere; }; std::uint32_t size, capacity; };  // a string of the original's: below 16 letters of room they are inside
// Where and how something is drawn. A copy may move without the others noticing.
struct Graphics { void* table; void* target; float x, y; int clip[4], look[23]; };
static_assert(In32Bits(sizeof(Text) == 0x1C && sizeof(Graphics) == 0x7C));
struct WideText { int unused; union { char16_t inside[8]; char16_t* elsewhere; }; std::uint32_t size, capacity; };  // below 8 letters of room they are inside
static_assert(In32Bits(sizeof(WideText) == 0x1C && offsetof(WideText, size) == 0x14));
// A growing row of the library.
template <class T> struct Row {
    void* owner; int unused[2]; T* first; T* behind; T* room;
    int Count() const { return static_cast<int>(behind - first); }
};
}  // namespace pvzre
