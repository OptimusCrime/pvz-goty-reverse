#pragma once
// A picture of the framework, and one that lies in memory: the only description of both (re/framework_drawing.md, "A picture in memory"; re/framework_pixels.md).
#include <cstddef>
#include <cstdint>

#include "layout.h"
#include "framework/basic_records.h"
#include "framework/widgets/widget_records.h"

namespace pvzre::graphics {
struct TextureData;

// How the cells of a picture follow each other.
enum class CellOrder : int { None = 0, Once = 1, ForthAndBack = 2, Loop = 3 };
struct AnimInfo {
    CellOrder order;
    int usualDelay;    // of a cell without a time of its own
    int count;         // cells, forth and back
    Row<int> delays;
    Row<int> cells;    // which one is shown when
    int total;
};
static_assert(In32Bits(offsetof(AnimInfo, delays) == 0xC && offsetof(AnimInfo, cells) == 0x24 && sizeof(AnimInfo) == 0x40));

struct Image {
    void* table;
    bool drawn;
    Text name;
    int width, height;
    int rows, columns;    // of its cells
    AnimInfo* animation;  // when which cell is shown, if they move
};
static_assert(In32Bits(offsetof(Image, name) == 8 && offsetof(Image, width) == 0x24 && sizeof(Image) == 0x38));
}  // namespace pvzre::graphics

namespace pvzre {
// Pixels, or numbers of colours; the rest is worked out from them and thrown away when they change.
struct MemoryPicture : graphics::Image {
    std::uint32_t* bits;              // alpha, red, green, blue
    int changes;                      // the graphics card's copy is renewed when this changes
    graphics::TextureData* texture;
    unsigned flags;
    std::uint32_t* colours;           // 256
    std::uint8_t* numbers;            // of colours, one for each pixel
    bool isModeForced;                // the two marks below were given, not found out
    bool hasClearPixels;
    bool isPartlyClear;
    bool changesOften;
    bool dropsBits;                   // once there is a copy for the screen
    bool wantsColours;
    void* native;                     // pixels as the screen has them, colours times alpha
    std::uint8_t* runs;               // for each pixel how many alike follow, for covering
    std::uint8_t* addedRuns;          // and for adding
    bool isChanged;
    void* app;
};
static_assert(In32Bits(offsetof(MemoryPicture, bits) == 0x38 && offsetof(MemoryPicture, isModeForced) == 0x50 && offsetof(MemoryPicture, native) == 0x58 && sizeof(MemoryPicture) == 0x6C));
}  // namespace pvzre
