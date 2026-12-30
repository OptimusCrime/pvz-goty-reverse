#pragma once
// A picture that lies in memory as pixels, and what making one needs (re/framework_pixels.md).
#include <cstring>

#include "game/tables.h"
#include "replace.h"

namespace pvzre {
struct PixelImage { union { char all[0x6C];
    AT(0x24, int, width);
    AT(0x28, int, height);
    AT(0x2C, int, rows);
    AT(0x30, int, columns);
    AT(0x38, std::uint32_t*, pixels);
    AT(0x3C, int, changes);        // the graphics card's copy is renewed when this changes
    AT(0x44, unsigned, flags);
    AT(0x51, bool, hasAlpha);
    AT(0x52, bool, hasTransparency);
}; };
static_assert(sizeof(PixelImage) == 0x6C);
ORIGINAL(0x69FD92, void*, Picture_New, (int size), STACK(0))
ORIGINAL(0x68EAD7, void*, Picture_NewPixels, (std::uint32_t size), STACK(0))
struct MemoryPicture; MemoryPicture* MemoryImage_ConstructForThisApp(MemoryPicture* picture);
inline PixelImage* MemoryImage_Construct(PixelImage* image) { return Same<PixelImage*>(MemoryImage_ConstructForThisApp, image); }
ORIGINAL(0x5210D0, void, Image_FillEdges, (void* picture), REG(edi, 0))
ORIGINAL(0x59E760, void, Graphics_Construct, (Graphics* g, void* target), STACK(1) REG(ecx, 0))
ORIGINAL(0x59E8C0, void, Graphics_Destruct, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59F180, void, Graphics_DrawImage, (Graphics* g, void* picture, int x, int y), STACK(3) STACK(2) STACK(1) REG(ecx, 0))

// A picture of this size without anything on it.
inline PixelImage* NewEmptyPicture(int width, int height) {
    constexpr std::uint32_t kEndMark = 0x4BEEFADE;  // behind the pixels, as the framework does it
    void* const room = Picture_New(sizeof(PixelImage));
    PixelImage* const picture = room ? MemoryImage_Construct(static_cast<PixelImage*>(room)) : nullptr;
    picture->width = width;
    picture->height = height;
    const std::uint32_t count = static_cast<std::uint32_t>(width) * height;
    const std::uint32_t wanted = count + 1;
    std::uint32_t* const pixels = static_cast<std::uint32_t*>(Picture_NewPixels(wanted > 0x3FFFFFFF ? 0xFFFFFFFF : wanted * 4));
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
