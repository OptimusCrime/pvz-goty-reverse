#pragma once
// Pictures of the framework and what drawing pixel by pixel needs of them (re/framework_drawing.md, "A picture in memory"; re/framework_pixels.md).
#include <cstdint>

#include "framework/app/program_record.h"
#include "framework/graphics/direct3d_shared.h"
#include "framework/graphics/picture_record.h"
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/records.h"
#include "game/tables.h"
#include "replace.h"
#include "framework/graphics/kind_of.h"

namespace pvzre {

// The layout of the screen as the interface to the card keeps it: masks, how many bits each colour has, and how far up they lie.
struct ScreenColours { std::uint32_t masks[3], widths[3], shifts[3]; };
// The beginning of graphics::DDInterface.
struct ScreenInterface { void* table; std::uint32_t bits; ScreenColours colours; };

constexpr std::uint32_t kPictureEnd = 0x4BEEFADE;  // a mark behind the last pixel
constexpr int kPaletteSize = 256;
constexpr std::uint32_t kRedBlue = 0xFF00FF, kGreen = 0xFF00, kSolid = 0xFF000000;

template <class T> T* NewBlock(std::uint32_t count) { return static_cast<T*>(Library_NewArray(count * sizeof(T))); }
template <class T> void FreeBlock(T*& block) {
    Library_DeleteArray(const_cast<void*>(static_cast<const void*>(block)));
    block = nullptr;
}
// The picture as one in memory; nothing if it is of another kind.
inline MemoryPicture* AsMemoryPicture(void* picture) { return static_cast<MemoryPicture*>(PictureInMemory(picture)); }
inline const graphics::DDInterface& AllOf(const ScreenInterface* screen) { return *reinterpret_cast<const graphics::DDInterface*>(screen); }
inline graphics::DDInterface& AllOf(ScreenInterface* screen) { return *reinterpret_cast<graphics::DDInterface*>(screen); }
inline void* CardOf(ScreenInterface* screen) { return AllOf(screen).card; }  // what draws with 3D
inline ScreenInterface* InterfaceOf(void* app) { return reinterpret_cast<ScreenInterface*>(static_cast<Program*>(app)->device); }
// Colours added up stop at the brightest: a table for 0 to 511.
inline const std::uint8_t* AddingTable(void* app) { return reinterpret_cast<const std::uint8_t*>(static_cast<Program*>(app)->letters); }
inline bool IsSame(const Colour& a, const Colour& b) { return a.red == b.red && a.green == b.green && a.blue == b.blue && a.alpha == b.alpha; }
inline std::uint32_t AsPixel(const Colour& c) { return static_cast<std::uint32_t>(c.alpha) << 24 | static_cast<std::uint32_t>(c.red) << 16 | static_cast<std::uint32_t>(c.green) << 8 | static_cast<std::uint32_t>(c.blue); }

// A colour of a picture by its place: pixels as they are, or numbers of colours.
struct PlainPixels { const std::uint32_t* pixels; std::uint32_t operator[](int i) const { return pixels[i]; } PlainPixels From(int i) const { return {pixels + i}; } };
struct NumberedPixels { const std::uint8_t* numbers; const std::uint32_t* colours; std::uint32_t operator[](int i) const { return colours[numbers[i]]; } NumberedPixels From(int i) const { return {numbers + i, colours}; } };
}  // namespace pvzre
