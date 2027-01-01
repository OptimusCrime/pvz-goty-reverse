#pragma once
// A picture that lies in memory as pixels, and what making one needs (re/framework_pixels.md).
#include <cstring>

#include "framework/graphics/picture_record.h"
#include "layout.h"
#include "framework/graphics/drawing.h"
#include "framework/library.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
MemoryPicture* MemoryImage_ConstructForThisApp(MemoryPicture* picture);
void Image_FillEdges(void* picture);
void Graphics_Destruct(Graphics* g);

// A picture of this size without anything on it.
inline MemoryPicture* NewEmptyPicture(int width, int height) {
    constexpr std::uint32_t kEndMark = 0x4BEEFADE;  // behind the pixels, as the framework does it
    void* const room = Library_New(sizeof(MemoryPicture));
    MemoryPicture* const picture = room ? MemoryImage_ConstructForThisApp(static_cast<MemoryPicture*>(room)) : nullptr;
    picture->width = width;
    picture->height = height;
    const std::uint32_t count = static_cast<std::uint32_t>(width) * height;
    const std::uint32_t wanted = count + 1;
    std::uint32_t* const pixels = static_cast<std::uint32_t*>(Library_NewArray(wanted > 0x3FFFFFFF ? 0xFFFFFFFF : wanted * 4));
    picture->bits = pixels;
    picture->hasClearPixels = picture->isPartlyClear = true;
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
