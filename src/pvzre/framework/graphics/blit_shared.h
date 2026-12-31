#pragma once
// Pictures of the framework and what drawing pixel by pixel needs of them (re/framework_drawing.md, "A picture in memory"; re/framework_pixels.md).
#include <cstdint>

#include "game/records.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
// A picture in memory: pixels, or numbers of colours; the rest is worked out from them and thrown away when they change.
struct MemoryPicture { union { char all[0x6C];
    void* table;
    AT(0x24, int, width);
    AT(0x28, int, height);
    AT(0x2C, int, rows);                         // of its cells
    AT(0x30, int, columns);
    AT(0x34, const void*, animation);            // when which cell is shown, if they move
    AT(0x38, std::uint32_t*, bits);              // alpha, red, green, blue
    AT(0x3C, int, changes);
    AT(0x40, void*, texture);
    AT(0x44, unsigned, flags);
    AT(0x48, std::uint32_t*, colours);           // 256
    AT(0x4C, std::uint8_t*, numbers);            // of colours, one for each pixel
    AT(0x50, bool, isModeForced);                // the two marks below were given, not found out
    AT(0x51, bool, hasClearPixels);
    AT(0x52, bool, isPartlyClear);
    AT(0x53, bool, changesOften);
    AT(0x54, bool, dropsBits);                   // once there is a copy for the screen
    AT(0x55, bool, wantsColours);
    AT(0x58, void*, native);                     // pixels as the screen has them, colours times alpha
    AT(0x5C, std::uint8_t*, runs);               // for each pixel how many alike follow, for covering
    AT(0x60, std::uint8_t*, addedRuns);          // and for adding
    AT(0x64, bool, isChanged);
    AT(0x68, void*, app);
}; };
static_assert(sizeof(MemoryPicture) == 0x6C);

// Its functions, places in bytes in the table.
enum PictureSlot : int {
    kPictureFillRect = 0x8, kPictureBltRotated = 0x2C, kPictureNative = 0x44, kPictureRuns = 0x48, kPictureAddedRuns = 0x4C, kPicturePurgeBits = 0x50, kPictureDropSoftware = 0x54, kPictureDrop3D = 0x58,
    kPictureBitsChanged = 0x64, kPictureCommitBits = 0x68, kPictureGetBits = 0x7C, kPicturePalletize = 0x88
};

// The layout of the screen as the interface to the card keeps it: masks, how many bits each colour has, and how far up they lie.
struct ScreenColours { std::uint32_t masks[3], widths[3], shifts[3]; };
struct ScreenInterface { void* table; std::uint32_t bits; ScreenColours colours; };

constexpr std::uint32_t kPictureEnd = 0x4BEEFADE;  // a mark behind the last pixel
constexpr int kPaletteSize = 256;
constexpr std::uint32_t kRedBlue = 0xFF00FF, kGreen = 0xFF00, kSolid = 0xFF000000;

ORIGINAL(0x68EAD7, void*, Blit_NewBlock, (std::uint32_t size), STACK(0))
ORIGINAL(0x6A00DB, void, Blit_FreeBlock, (void* block), STACK(0))
ORIGINAL(0x6C0C00, MemoryPicture*, Blit_CastPicture, (void* picture, int offset, const void* from, const void* to, int throws), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))

template <class T> T* NewBlock(std::uint32_t count) { return static_cast<T*>(Blit_NewBlock(count * sizeof(T))); }
template <class T> void FreeBlock(T*& block) {
    Blit_FreeBlock(const_cast<void*>(static_cast<const void*>(block)));
    block = nullptr;
}
// The picture as one in memory; nothing if it is of another kind.
inline MemoryPicture* AsMemoryPicture(void* picture) {
    const auto pictureKind = reinterpret_cast<const void*>(0x72D494), memoryKind = reinterpret_cast<const void*>(0x72D2B4);
    return Blit_CastPicture(picture, 0, pictureKind, memoryKind, 0);
}
inline void* CardOf(ScreenInterface* screen) { return *reinterpret_cast<void**>(reinterpret_cast<char*>(screen) + 0x30); }  // what draws with 3D
inline ScreenInterface* InterfaceOf(void* app) { return *reinterpret_cast<ScreenInterface**>(static_cast<char*>(app) + 0x3A0); }
// Colours added up stop at the brightest: a table for 0 to 511.
inline const std::uint8_t* AddingTable(void* app) { return static_cast<const std::uint8_t*>(app) + 0x11D; }
inline bool IsSame(const Colour& a, const Colour& b) { return a.red == b.red && a.green == b.green && a.blue == b.blue && a.alpha == b.alpha; }
inline std::uint32_t AsPixel(const Colour& c) { return static_cast<std::uint32_t>(c.alpha) << 24 | static_cast<std::uint32_t>(c.red) << 16 | static_cast<std::uint32_t>(c.green) << 8 | static_cast<std::uint32_t>(c.blue); }

// A colour of a picture by its place: pixels as they are, or numbers of colours.
struct PlainPixels { const std::uint32_t* pixels; std::uint32_t operator[](int i) const { return pixels[i]; } PlainPixels From(int i) const { return {pixels + i}; } };
struct NumberedPixels { const std::uint8_t* numbers; const std::uint32_t* colours; std::uint32_t operator[](int i) const { return colours[numbers[i]]; } NumberedPixels From(int i) const { return {numbers + i, colours}; } };
}  // namespace pvzre
