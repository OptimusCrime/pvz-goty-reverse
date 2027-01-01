#pragma once
// Pictures of the framework and what drawing pixel by pixel needs of them (re/framework_drawing.md, "A picture in memory"; re/framework_pixels.md).
#include <cstdint>

#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/records.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
// A picture in memory: pixels, or numbers of colours; the rest is worked out from them and thrown away when they change.
struct MemoryPicture {
    void* table;                              // 0x0
    char unknown4[0x20];
    int width;                                // 0x24
    int height;                               // 0x28
    int rows;                                 // 0x2c: of its cells
    int columns;                              // 0x30
    const void* animation;                    // 0x34: when which cell is shown, if they move
    std::uint32_t* bits;                      // 0x38: alpha, red, green, blue
    int changes;                              // 0x3c
    void* texture;                            // 0x40
    unsigned flags;                           // 0x44
    std::uint32_t* colours;                   // 0x48: 256
    std::uint8_t* numbers;                    // 0x4c: of colours, one for each pixel
    bool isModeForced;                        // 0x50: the two marks below were given, not found out
    bool hasClearPixels;                      // 0x51
    bool isPartlyClear;                       // 0x52
    bool changesOften;                        // 0x53
    bool dropsBits;                           // 0x54: once there is a copy for the screen
    bool wantsColours;                        // 0x55
    void* native;                             // 0x58: pixels as the screen has them, colours times alpha
    std::uint8_t* runs;                       // 0x5c: for each pixel how many alike follow, for covering
    std::uint8_t* addedRuns;                  // 0x60: and for adding
    bool isChanged;                           // 0x64
    void* app;                                // 0x68
};
static_assert(In32Bits(sizeof(MemoryPicture) == 0x6C));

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


template <class T> T* NewBlock(std::uint32_t count) { return static_cast<T*>(Library_NewArray(count * sizeof(T))); }
template <class T> void FreeBlock(T*& block) {
    Library_DeleteArray(const_cast<void*>(static_cast<const void*>(block)));
    block = nullptr;
}
// The picture as one in memory; nothing if it is of another kind.
inline MemoryPicture* AsMemoryPicture(void* picture) {
    const auto pictureKind = GameAddress(0x72D494), memoryKind = GameAddress(0x72D2B4);
    return static_cast<MemoryPicture*>(Library_CastTo(picture, 0, pictureKind, memoryKind, 0));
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
