// PNG files with the library libpng, which comes back to where it began when something is wrong (re/framework_fonts.md).
#include <csetjmp>

#include "framework/library.h"
#include "framework/misc/file_libraries.h"
#include "framework/misc/resource_files.h"

#pragma warning(disable : 4611)  // coming back passes by destructors: the functions that begin have none

namespace pvzre {
using namespace misc;
namespace {
constexpr const char* kLibraryVersion = "1.0.5";
constexpr int kColoursWithAlpha = 6;
}  // namespace

void ImageLib_PngReadCallback(Png* png, void* to, int count) {
    PackFile* const file = Png_FileOf(png);
    if (PakFileImage_Read(to, 1, count, file) != count) Png_Error(png, "Read Error");
}
REPLACE_VOID(0x6320B0, 0, ImageLib_PngReadCallback, s0, s1, s2)

// Slips of the original: the reader is used before it is known to be there, and the pixels are not freed when the file breaks off.
FilePicture* ImageLib_ReadPng(const Text* path) {
    constexpr std::uint32_t kOpaque = 0xFF;
    constexpr int kBehindColours = 1;
    PackFile* const file = PakFileImage_Open(Letters(*path), "rb");
    if (!file) return nullptr;
    Png* png = Png_NewReader(kLibraryVersion, nullptr, nullptr, nullptr);
    Png_SetReader(png, file, PLACE_OF(0x6320B0, ImageLib_PngReadCallback));
    if (!png) {
        PakFileImage_Close(file);
        return nullptr;
    }
    PngInfo* info = Png_NewInfo(png);
    if (!info) {
        PakFileImage_Close(file);
        Png_DeleteReader(&png, nullptr, nullptr);
        return nullptr;
    }
    if (setjmp(png->back)) {
        Png_DeleteReader(&png, &info, nullptr);
        PakFileImage_Close(file);
        return nullptr;
    }
    Png_ReadInfo(png, info);
    std::uint32_t width, height;
    int bits, kind, lines;
    Png_TakeHeader(png, info, &width, &height, &bits, &kind, &lines, nullptr, nullptr);
    Png_AllAsColours(png);
    Png_FillAlpha(png, kOpaque, kBehindColours);
    Png_AllAsColours(png);
    Png_GreyAsColours(png);
    Png_BlueFirst(png);
    std::uint32_t* const pixels = NewRow<std::uint32_t>(width * height);
    std::uint32_t* row = pixels;
    for (std::uint32_t y = 0; y < height; ++y, row += width) Png_ReadRows(png, &row, nullptr, 1);
    Png_ReadEnd(png, info);
    Png_DeleteReader(&png, &info, nullptr);
    PakFileImage_Close(file);
    auto* const picture = ImageLib_ConstructImage(static_cast<FilePicture*>(Library_New(sizeof(FilePicture))));
    picture->width = width;
    picture->height = height;
    picture->bits = pixels;
    return picture;
}
REPLACE(0x6320F0, 0, ImageLib_ReadPng, s0)

bool ImageLib_WritePng(const Text* path, const FilePicture* picture, int dotsPerInch) {
    constexpr int kBits = 8, kPerMetre = 1;
    constexpr float kInchesInMetre = 39.370079f;
    void* const file = Library_OpenFile(Letters(*path), "wb");
    if (!file) return false;
    Png* png = Png_NewWriter(kLibraryVersion, nullptr, nullptr, nullptr);
    if (!png) {
        Library_CloseFile(file);
        return false;
    }
    PngInfo* info = Png_NewInfo(png);
    if (!info) {
        Library_CloseFile(file);
        Png_DeleteWriter(&png, nullptr);
        return false;
    }
    if (setjmp(png->back)) {
        Png_DeleteWriter(&png, &info);
        Library_CloseFile(file);
        return false;
    }
    Png_SetFile(png, file);
    PngBits bits;
    bits.red = bits.green = bits.blue = bits.alpha = kBits;
    Png_GiveBits(png, info, &bits);
    Png_BlueFirst(png);
    Png_GiveHeader(png, info, picture->width, picture->height, kBits, kColoursWithAlpha, 0, 0, 0);
    if (dotsPerInch != 0) {
        const float dots = static_cast<float>(static_cast<double>(dotsPerInch) * kInchesInMetre);
        const int perMetre = static_cast<int>(static_cast<std::int64_t>(dots));
        Png_GiveDots(png, info, perMetre, perMetre, kPerMetre);
    }
    Png_WriteInfo(png, info);
    for (int y = 0; y < picture->height; ++y) {
        const std::uint32_t* const row = picture->bits + y * picture->width;
        Png_WriteRows(png, &row, 1);
    }
    Png_WriteEnd(png, info);
    Png_DeleteWriter(&png, &info);
    Library_CloseFile(file);
    return true;
}
REPLACE(0x636360, 0, ImageLib_WritePng, s0, s1, s2)
}  // namespace pvzre
