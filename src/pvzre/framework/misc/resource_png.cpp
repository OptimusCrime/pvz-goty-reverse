// PNG files with the library libpng, which comes back to where it began when something is wrong (re/framework_fonts.md).
#include <csetjmp>

#include "framework/misc/resource_files.h"

#pragma warning(disable : 4611)  // coming back passes by destructors: the functions that begin have none

namespace pvzre {
using namespace misc;
namespace {
struct Png { std::jmp_buf back; };  // its record begins with the place to come back to
struct PngInfo;
struct PngBits { std::uint8_t red, green, blue, grey, alpha; };
constexpr const char* kLibraryVersion = "1.0.5";
constexpr int kColoursWithAlpha = 6;

ORIGINAL(0x657EC0, void, Png_Error, (Png* png, const char* message), STACK(1) STACK(0))
ORIGINAL(0x650DD0, Png*, Png_NewReader, (const char* version, void* errors, void* onError, void* onWarning), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x653860, void, Png_SetReader, (Png* png, PackFile* file, std::uint32_t read), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x653670, PngInfo*, Png_NewInfo, (Png* png), STACK(0))
ORIGINAL(0x6520C0, void, Png_DeleteReader, (Png** png, PngInfo** info, PngInfo** endInfo), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x650FA0, void, Png_ReadInfo, (Png* png, PngInfo* info), STACK(1) STACK(0))
ORIGINAL(0x648020, void, Png_TakeHeader, (Png* png, PngInfo* info, std::uint32_t* width, std::uint32_t* height, int* bits, int* kind, int* lines, int* packing, int* filter), STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6493A0, void, Png_AllAsColours, (Png* png), STACK(0))
ORIGINAL(0x656830, void, Png_FillAlpha, (Png* png, std::uint32_t with, int behind), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6493C0, void, Png_GreyAsColours, (Png* png), STACK(0))
ORIGINAL(0x656810, void, Png_BlueFirst, (Png* png), STACK(0))
ORIGINAL(0x651B80, void, Png_ReadRows, (Png* png, std::uint32_t** rows, std::uint32_t** shownRows, int count), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x651C90, void, Png_ReadEnd, (Png* png, PngInfo* info), STACK(1) STACK(0))

ORIGINAL(0x6A0FA1, void*, Disk_OpenFile, (const char* path, const char* mode), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Disk_CloseFile, (void* file), STACK(0))
ORIGINAL(0x648740, Png*, Png_NewWriter, (const char* version, void* errors, void* onError, void* onWarning), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x648D20, void, Png_DeleteWriter, (Png** png, PngInfo** info), STACK(1) STACK(0))
ORIGINAL(0x6537D0, void, Png_SetFile, (Png* png, void* file), STACK(1) STACK(0))
ORIGINAL(0x652990, void, Png_GiveBits, (Png* png, PngInfo* info, const PngBits* bits), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x652620, void, Png_GiveHeader, (Png* png, PngInfo* info, int width, int height, int bits, int kind, int lines, int packing, int filter), STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x652910, void, Png_GiveDots, (Png* png, PngInfo* info, int across, int down, int unit), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x648150, void, Png_WriteInfo, (Png* png, PngInfo* info), STACK(1) STACK(0))
ORIGINAL(0x648850, void, Png_WriteRows, (Png* png, const std::uint32_t* const* rows, int count), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6485C0, void, Png_WriteEnd, (Png* png, PngInfo* info), STACK(1) STACK(0))
}  // namespace

void ImageLib_PngReadCallback(Png* png, void* to, int count) {
    constexpr int kFileAt = 0x54;
    PackFile* const file = *reinterpret_cast<PackFile**>(reinterpret_cast<char*>(png) + kFileAt);
    if (PakFileImage_Read(to, 1, count, file) != count) Png_Error(png, "Read Error");
}
REPLACE_VOID(0x6320B0, 0, ImageLib_PngReadCallback, s0, s1, s2)

// Slips of the original: the reader is used before it is known to be there, and the pixels are not freed when the file breaks off.
FilePicture* ImageLib_ReadPng(const Text* path) {
    constexpr std::uint32_t kRead = 0x6320B0, kOpaque = 0xFF;  // ImageLib_PngReadCallback
    constexpr int kBehindColours = 1;
    PackFile* const file = PakFileImage_Open(Letters(*path), "rb");
    if (!file) return nullptr;
    Png* png = Png_NewReader(kLibraryVersion, nullptr, nullptr, nullptr);
    Png_SetReader(png, file, kRead);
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
    auto* const picture = ImageLib_ConstructImage(static_cast<FilePicture*>(NewBlock(sizeof(FilePicture))));
    picture->width = width;
    picture->height = height;
    picture->bits = pixels;
    return picture;
}
REPLACE(0x6320F0, 0, ImageLib_ReadPng, s0)

bool ImageLib_WritePng(const Text* path, const FilePicture* picture, int dotsPerInch) {
    constexpr int kBits = 8, kPerMetre = 1;
    constexpr float kInchesInMetre = 39.370079f;
    void* const file = Disk_OpenFile(Letters(*path), "wb");
    if (!file) return false;
    Png* png = Png_NewWriter(kLibraryVersion, nullptr, nullptr, nullptr);
    if (!png) {
        Disk_CloseFile(file);
        return false;
    }
    PngInfo* info = Png_NewInfo(png);
    if (!info) {
        Disk_CloseFile(file);
        Png_DeleteWriter(&png, nullptr);
        return false;
    }
    if (setjmp(png->back)) {
        Png_DeleteWriter(&png, &info);
        Disk_CloseFile(file);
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
    Disk_CloseFile(file);
    return true;
}
REPLACE(0x636360, 0, ImageLib_WritePng, s0, s1, s2)
}  // namespace pvzre
