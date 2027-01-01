// Pixels of a picture into a texture and back, in the four layouts the program uses (re/framework_textures.md).
#include <algorithm>
#include <cstring>

#include "framework/tables/picture_tables.h"
#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
namespace {
constexpr int kLockToWrite = 0x21, kLockToRead = 0x11;
constexpr std::uint32_t kAlphaFull = 0xFF000000;

std::uint32_t Same(std::uint32_t pixel) { return pixel; }
std::uint16_t To4444(std::uint32_t pixel) { return static_cast<std::uint16_t>((pixel >> 16 & 0xF000) | (pixel >> 12 & 0xF00) | (pixel >> 8 & 0xF0) | (pixel >> 4 & 0xF)); }
std::uint16_t To565(std::uint32_t pixel) { return static_cast<std::uint16_t>((pixel >> 8 & 0xF800) | (pixel >> 5 & 0x7E0) | (pixel >> 3 & 0x1F)); }
// The low bits stay empty, and what comes from 4444 is solid whatever its alpha was.
std::uint32_t From4444(std::uint16_t pixel) { return kAlphaFull | (pixel & 0xF000u) << 16 | (pixel & 0xF00u) << 12 | (pixel & 0xF0u) << 8 | (pixel & 0xFu) << 4; }
std::uint32_t From565(std::uint16_t pixel) { return kAlphaFull | (pixel & 0xF800u) << 8 | (pixel & 0x7E0u) << 5 | (pixel & 0x1Fu) << 3; }

std::uint32_t* PixelsAt(PixelImage* image, int x, int y) { return CallVirtual(image, &MemoryPictureTable::GetBits) + image->width * y + x; }

// One more pixel at the end of each row, if asked for: smoothing looks at it.
template <class Pixel, class Source, class Convert>
void CopyRows(Byte* to, int pitch, const Source* from, int step, int width, int height, bool repeatsLast, Convert convert) {
    for (int row = 0; row < height; ++row, from += step, to += pitch) {
        Pixel* pixel = std::transform(from, from + std::max(width, 0), reinterpret_cast<Pixel*>(to), convert);
        if (repeatsLast) pixel[0] = pixel[-1];
    }
}
template <class Pixel, class Convert>
void CopyImage(Byte* to, int pitch, PixelImage* image, int x, int y, int width, int height, bool repeatsLast, Convert convert) {
    if (image->colours) {
        const std::uint32_t* palette = image->colours;
        CopyRows<Pixel>(to, pitch, image->numbers + image->width * y + x, image->width, width, height, repeatsLast, [&](Byte number) { return convert(palette[number]); });
    } else CopyRows<Pixel>(to, pitch, PixelsAt(image, x, y), image->width, width, height, repeatsLast, convert);
}
template <class Pixel, class Convert>
void CopyBack(const Byte* from, int pitch, PixelImage* image, int x, int y, int width, int height, Convert convert) {
    std::uint32_t* to = PixelsAt(image, x, y);
    for (int row = 0; row < height; ++row, to += image->width, from += pitch) std::transform(reinterpret_cast<const Pixel*>(from), reinterpret_cast<const Pixel*>(from) + std::max(width, 0), to, convert);
}
}  // namespace

void D3DInterface_CopyTo8888(Byte* to, int pitch, PixelImage* image, int x, int y, int width, int height, bool repeatsLast) { CopyImage<std::uint32_t>(to, pitch, image, x, y, width, height, repeatsLast, Same); }
REPLACE_VOID(0x568C90, 0, D3DInterface_CopyTo8888, s0, s1, s2, s3, s4, s5, s6, s7)

void D3DInterface_CopyTo4444(Byte* to, int pitch, PixelImage* image, int x, int y, int width, int height, bool repeatsLast) { CopyImage<std::uint16_t>(to, pitch, image, x, y, width, height, repeatsLast, To4444); }
REPLACE_VOID(0x568EF0, 0, D3DInterface_CopyTo4444, s0, s1, s2, s3, s4, s5, s6, s7)

void D3DInterface_CopyTo565(Byte* to, int pitch, PixelImage* image, int x, int y, int width, int height, bool repeatsLast) { CopyImage<std::uint16_t>(to, pitch, image, x, y, width, height, repeatsLast, To565); }
REPLACE_VOID(0x569200, 0, D3DInterface_CopyTo565, s0, s1, s2, s3, s4, s5, s6, s7)

void D3DInterface_CopyToPalette8(Byte* to, int pitch, PixelImage* image, int x, int y, int width, int height, bool repeatsLast) {
    CopyRows<Byte>(to, pitch, image->numbers + image->width * y + x, image->width, width, height, repeatsLast, [](Byte number) { return number; });
}
REPLACE_VOID(0x5694F0, 0, D3DInterface_CopyToPalette8, s0, s1, s2, s3, s4, s5, s6, s7)

void D3DInterface_CopyFrom8888(const Byte* from, int pitch, PixelImage* image, int x, int y, int width, int height) { CopyBack<std::uint32_t>(from, pitch, image, x, y, width, height, Same); }
REPLACE_VOID(0x568E30, 0, D3DInterface_CopyFrom8888, s0, s1, s2, s3, s4, s5, s6)

void D3DInterface_CopyFrom4444(const Byte* from, int pitch, PixelImage* image, int x, int y, int width, int height) { CopyBack<std::uint16_t>(from, pitch, image, x, y, width, height, From4444); }
REPLACE_VOID(0x569100, 0, D3DInterface_CopyFrom4444, s0, s1, s2, s3, s4, s5, s6)

void D3DInterface_CopyFrom565(const Byte* from, int pitch, PixelImage* image, int x, int y, int width, int height) { CopyBack<std::uint16_t>(from, pitch, image, x, y, width, height, From565); }
REPLACE_VOID(0x569400, 0, D3DInterface_CopyFrom565, s0, s1, s2, s3, s4, s5, s6)

// The card's palettes have red and blue the other way round.
void D3DInterface_CopyFromPalette8(const Byte* from, int pitch, PixelImage* image, int x, int y, int width, int height, void* palette) {
    std::uint32_t colours[0x100];
    std::uint32_t* to = PixelsAt(image, x, y);
    CallDirectX(palette, kPaletteRead, 0, 0, static_cast<int>(std::size(colours)), colours);
    for (int row = 0; row < height; ++row, to += image->width, from += pitch)
        for (int i = 0; i < width; ++i) to[i] = SwappedRedBlue(colours[from[i]]);
}
REPLACE_VOID(0x5695B0, 0, D3DInterface_CopyFromPalette8, s0, s1, s2, s3, s4, s5, s6, s7)

// Where the picture ends before the texture does, its last column and row are drawn once more.
void D3DInterface_CopyImageToTexture(void* texture, PixelImage* image, int x, int y, int width, int height, int format) {
    if (!texture) return;
    SurfaceDescription surface;
    surface.size = sizeof surface;
    if (!Check(CallDirectX(texture, kSurfaceLock, 0, &surface, kLockToWrite, 0), call_name::Lock)) return;
    const int columns = std::min(width, image->width - x), rows = std::min(height, image->height - y);
    if (columns > 0 && rows > 0) {
        const auto copy = [&](auto how) { how(surface.bits, surface.pitch, image, x, y, columns, rows, columns < width); };
        switch (format) {
            case k8888: copy(D3DInterface_CopyTo8888); break;
            case k4444: copy(D3DInterface_CopyTo4444); break;
            case k565: copy(D3DInterface_CopyTo565); break;
            case kNumbered: copy(D3DInterface_CopyToPalette8); break;
        }
        if (rows < height) {
            Byte* behind = surface.bits + surface.pitch * rows;
            std::memcpy(behind, behind - surface.pitch, surface.pitch);
        }
    }
    Check(CallDirectX(texture, kSurfaceUnlock, 0), call_name::Unlock);
}
REPLACE_VOID(0x569710, 0, D3DInterface_CopyImageToTexture, s0, s1, s2, s3, s4, s5, s6)

// The pixels of a picture that has only its textures left. No, if there are none or the picture has changed since.
bool D3DInterface_RecoverBits(D3DInterface* /*card*/, PixelImage* image) {
    const TextureData* data = image->texture;
    if (!data || data->changes != image->changes) return false;
    for (int row = 0; row < data->down; ++row)
        for (int column = 0; column < data->across; ++column) {
            const TexturePiece& piece = data->pieces.first[row * data->across + column];
            SurfaceDescription surface;
            surface.size = sizeof surface;
            if (!Check(CallDirectX(piece.texture, kSurfaceLock, 0, &surface, kLockToRead, 0), call_name::Lock)) return false;
            const int x = column * data->pieceWidth, y = row * data->pieceHeight, width = std::min(image->width - x, piece.width), height = std::min(image->height - y, piece.height);
            switch (data->format) {
                case k8888: D3DInterface_CopyFrom8888(surface.bits, surface.pitch, image, x, y, width, height); break;
                case k4444: D3DInterface_CopyFrom4444(surface.bits, surface.pitch, image, x, y, width, height); break;
                case k565: D3DInterface_CopyFrom565(surface.bits, surface.pitch, image, x, y, width, height); break;
                case kNumbered: D3DInterface_CopyFromPalette8(surface.bits, surface.pitch, image, x, y, width, height, data->palette); break;
            }
            Check(CallDirectX(piece.texture, kSurfaceUnlock, 0), call_name::Unlock);
        }
    return true;
}
REPLACE(0x56CCF0, 4, D3DInterface_RecoverBits, ecx, s0)
}  // namespace pvzre::graphics
