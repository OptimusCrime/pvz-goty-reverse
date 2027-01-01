// What a picture in memory works out from its pixels and keeps: marks for clear pixels, pixels in the screen's layout, runs of alike pixels, numbers of colours (re/framework_drawing.md).
#include <algorithm>

#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/blit_memory.h"

namespace pvzre {
inline bool D3DInterface_RecoverBits(void* card, MemoryPicture* picture) { return Same<bool>(static_cast<bool (*)(graphics::D3DInterface*, graphics::PixelImage*)>(pvzre::graphics::D3DInterface_RecoverBits), card, picture); }
bool Palette_Quantize(const std::uint32_t* bits, int width, int height, std::uint8_t* numbers, std::uint32_t* colours);

namespace {
constexpr int kLongestRun = 255;

int AlphaKind(std::uint32_t pixel) { return pixel >> 24 == 0 ? 0 : pixel >> 24 == 0xFF ? 2 : 1; }

// For each pixel how many of its row are alike from there on.
template <class Pixels, class Kind> void WriteRuns(std::uint8_t* runs, const MemoryPicture* picture, Pixels pixels, const Kind& kind) {
    for (int row = 0; row < picture->height; ++row, pixels = pixels.From(picture->width), runs += picture->width) {
        int run = 0;
        for (int i = picture->width - 1; i >= 0; --i) {
            run = i + 1 < picture->width && kind(pixels[i]) == kind(pixels[i + 1]) ? run + 1 : 1;
            runs[i] = static_cast<std::uint8_t>(std::min(run, kLongestRun));
        }
    }
}
// Colours times alpha, in the layout of the screen; alpha stays in the upper byte.
std::uint32_t InLayout(std::uint32_t pixel, const ScreenColours& screen) {
    const std::uint32_t alpha = pixel >> 24;
    std::uint32_t out = alpha << 24;
    for (int i = 0; i < 3; ++i) {
        const int shift = 16 - 8 * i;
        const std::uint32_t colour = (pixel & 0xFFu << shift) * (alpha + 1) >> 8;
        out |= colour >> (shift + 8 - screen.widths[i]) << screen.shifts[i] & screen.masks[i];
    }
    return out;
}
// And back, as far as it goes.
std::uint32_t FromLayout(std::uint32_t pixel, const ScreenColours& screen) {
    const std::uint32_t alpha = pixel >> 24;
    std::uint32_t out = 0;
    for (int i = 0; i < 3; ++i) out = out << 8 | (((pixel & screen.masks[i]) << 8) / (alpha + 1) & screen.masks[i]) << 8 >> (screen.shifts[i] + screen.widths[i]);
    return out | alpha << 24;
}
}  // namespace

void MemoryImage_CommitBits(MemoryPicture* picture) {
    if (!picture->isChanged || picture->isModeForced) return;
    const std::uint32_t* const from = picture->bits ? picture->bits : picture->colours;
    picture->hasClearPixels = !from;
    picture->isPartlyClear = false;
    const int count = picture->bits ? picture->width * picture->height : from ? kPaletteSize : 0;
    for (int i = 0; i < count; ++i) {
        const int kind = AlphaKind(from[i]);
        if (kind == 0) picture->hasClearPixels = true;
        if (kind == 1) picture->isPartlyClear = true;
    }
    picture->isChanged = false;
}
REPLACE_VOID(0x5AF4F0, 0, MemoryImage_CommitBits, ecx)

void* MemoryImage_GetNativeAlphaData(MemoryPicture* picture, const ScreenInterface* screen) {
    if (picture->native) return picture->native;
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    const std::uint32_t* const from = picture->colours ? picture->colours : CallVirtual(picture, &MemoryPictureTable::GetBits);
    const int count = picture->colours ? kPaletteSize : picture->width * picture->height;
    std::uint32_t* const native = NewBlock<std::uint32_t>(count);
    for (int i = 0; i < count; ++i) native[i] = InLayout(from[i], screen->colours);
    picture->native = native;
    return native;
}
REPLACE(0x5AF690, 4, MemoryImage_GetNativeAlphaData, ecx, s0)

std::uint8_t* MemoryImage_GetRLAlphaData(MemoryPicture* picture) {
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    if (picture->runs) return picture->runs;
    picture->runs = NewBlock<std::uint8_t>(picture->width * picture->height);
    if (picture->colours) WriteRuns(picture->runs, picture, NumberedPixels{picture->numbers, picture->colours}, AlphaKind);
    else WriteRuns(picture->runs, picture, PlainPixels{picture->native ? static_cast<const std::uint32_t*>(picture->native) : CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetBits)}, AlphaKind);
    return picture->runs;
}
REPLACE(0x5AF960, 0, MemoryImage_GetRLAlphaData, ecx)

std::uint8_t* MemoryImage_GetRLAdditiveData(MemoryPicture* picture, const ScreenInterface* screen) {
    if (picture->addedRuns) return picture->addedRuns;
    const auto isBright = [](std::uint32_t pixel) { return (pixel & 0xFFFFFF) != 0; };
    const std::uint32_t* const native = CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetNativeAlphaData, screen);
    picture->addedRuns = NewBlock<std::uint8_t>(picture->width * picture->height);
    if (picture->colours) WriteRuns(picture->addedRuns, picture, NumberedPixels{picture->numbers, native}, isBright);
    else WriteRuns(picture->addedRuns, picture, PlainPixels{native}, isBright);
    return picture->addedRuns;
}
REPLACE(0x5AFD40, 4, MemoryImage_GetRLAdditiveData, ecx, s0)

// The pixels; made anew from what is left of the picture if they were dropped.
std::uint32_t* MemoryImage_GetBits(MemoryPicture* picture) {
    if (picture->bits) return picture->bits;
    const int count = picture->width * picture->height;
    std::uint32_t* const bits = picture->bits = NewBlock<std::uint32_t>(count + 1);
    bits[count] = kPictureEnd;
    if (picture->colours) {
        for (int i = 0; i < count; ++i) bits[i] = picture->colours[picture->numbers[i]];
        FreeBlock(picture->numbers);
        FreeBlock(picture->colours);
        FreeBlock(picture->native);
    } else if (picture->native) {
        const ScreenInterface* const screen = InterfaceOf(g_newRecordsApp);
        for (int i = 0; i < count; ++i) bits[i] = FromLayout(static_cast<const std::uint32_t*>(picture->native)[i], screen->colours);
    } else if (!picture->texture || !D3DInterface_RecoverBits(CardOf(InterfaceOf(picture->app)), picture)) std::fill_n(bits, count, 0u);
    return bits;
}
REPLACE(0x5B04F0, 0, MemoryImage_GetBits, ecx)

// To at most 256 colours; if there are more, the picture stays as it is.
bool MemoryImage_Palletize(MemoryPicture* picture) {
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    if (picture->colours) return true;
    CallVirtual(picture, &MemoryPictureTable::GetBits);
    if (!picture->bits) return false;
    picture->numbers = NewBlock<std::uint8_t>(picture->width * picture->height);
    picture->colours = NewBlock<std::uint32_t>(kPaletteSize);
    const bool fits = Palette_Quantize(picture->bits, picture->width, picture->height, picture->numbers, picture->colours);
    if (fits) {
        FreeBlock(picture->bits);
        FreeBlock(picture->native);
    } else {
        FreeBlock(picture->numbers);
        FreeBlock(picture->colours);
    }
    picture->wantsColours = fits;
    return fits;
}
REPLACE(0x5BAD50, 0, MemoryImage_Palletize, ecx)
}  // namespace pvzre
