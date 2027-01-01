#pragma once
// A picture that lies in memory as pixels, and what making one needs (re/framework_pixels.md).
#include <cstring>

#include "layout.h"
#include "framework/graphics/drawing.h"
#include "framework/library.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
struct PixelImage {
    char unknown0[0x24];
    int width;                                // 0x24
    int height;                               // 0x28
    int rows;                                 // 0x2c
    int columns;                              // 0x30
    char unknown34[0x4];
    std::uint32_t* pixels;                    // 0x38
    int changes;                              // 0x3c: the graphics card's copy is renewed when this changes
    char unknown40[0x4];
    unsigned flags;                           // 0x44
    char unknown48[0x9];
    bool hasAlpha;                            // 0x51
    bool hasTransparency;                     // 0x52
    char unknown53[0x19];
};
static_assert(In32Bits(sizeof(PixelImage) == 0x6C));
struct MemoryPicture; MemoryPicture* MemoryImage_ConstructForThisApp(MemoryPicture* picture);
inline PixelImage* MemoryImage_Construct(PixelImage* image) { return Same<PixelImage*>(MemoryImage_ConstructForThisApp, image); }
void Image_FillEdges(void* picture);
void Graphics_Destruct(Graphics* g);

// A picture of this size without anything on it.
inline PixelImage* NewEmptyPicture(int width, int height) {
    constexpr std::uint32_t kEndMark = 0x4BEEFADE;  // behind the pixels, as the framework does it
    void* const room = Library_New(sizeof(PixelImage));
    PixelImage* const picture = room ? MemoryImage_Construct(static_cast<PixelImage*>(room)) : nullptr;
    picture->width = width;
    picture->height = height;
    const std::uint32_t count = static_cast<std::uint32_t>(width) * height;
    const std::uint32_t wanted = count + 1;
    std::uint32_t* const pixels = static_cast<std::uint32_t*>(Library_NewArray(wanted > 0x3FFFFFFF ? 0xFFFFFFFF : wanted * 4));
    picture->pixels = pixels;
    picture->hasAlpha = picture->hasTransparency = true;
    std::memset(pixels, 0, count * 4);
    pixels[count] = kEndMark;
    return picture;
}
// Drawing onto a picture instead of the window.
struct PageOn : Graphics {
    explicit PageOn(void* target) { Graphics_Construct(this, target); }
    PageOn(const PageOn&) = delete;
    ~PageOn() { Graphics_Destruct(this); }
};
}  // namespace pvzre
