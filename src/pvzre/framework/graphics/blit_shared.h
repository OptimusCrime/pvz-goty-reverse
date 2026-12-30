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
}  // namespace pvzre
