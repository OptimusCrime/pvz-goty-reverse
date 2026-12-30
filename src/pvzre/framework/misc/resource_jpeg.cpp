// JPEG files with the library libjpeg, which comes back to where it began when something is wrong (re/framework_fonts.md).
#include <csetjmp>

#include "framework/misc/resource_files.h"

#pragma warning(disable : 4611)  // coming back passes by destructors: the function that begins has none

namespace pvzre {
using namespace misc;
struct JpegBase;
void ImageLib_JpegSetSource(JpegBase* jpeg, PackFile* file);
namespace {
struct JpegErrorsWithWay { union { char all[0xC4];
    std::uint32_t stop;
    AT(0x8, void*, tell);
    AT(0x84, std::jmp_buf, back);
}; };
struct JpegMemory { void* small; void* large; std::uint8_t** (*rows)(void* jpeg, int pool, int width, int count); };
struct JpegReader { union { char all[0x1B0];
    JpegErrorsWithWay* errors;
    AT(0x4, JpegMemory*, memory);
    AT(0x5C, std::uint32_t, width);  AT(0x60, std::uint32_t, height);
    AT(0x68, int, parts);  // of a pixel: grey or red, green, blue
    AT(0x78, std::uint32_t, row);
}; };
static_assert(sizeof(JpegReader) == 0x1B0 && sizeof(std::jmp_buf) == 0x40);
ORIGINAL(0x6A6DC0, void, Library_GoBack, (std::jmp_buf* back, int answer), STACK(1) STACK(0))
ORIGINAL(0x6586C0, JpegErrorsWithWay*, Jpeg_UsualErrors, (JpegErrorsWithWay* errors), STACK(0))
ORIGINAL(0x653A40, void, Jpeg_Delete, (JpegReader* jpeg), STACK(0))
ORIGINAL(0x652D80, void, Jpeg_MakeReader, (JpegReader* jpeg, int version, std::size_t size), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6531E0, int, Jpeg_ReadHeader, (JpegReader* jpeg, int needsPicture), STACK(1) STACK(0))
ORIGINAL(0x650A40, int, Jpeg_Start, (JpegReader* jpeg), STACK(0))
ORIGINAL(0x650CE0, int, Jpeg_ReadRows, (JpegReader* jpeg, std::uint8_t** rows, int count), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6533C0, int, Jpeg_Finish, (JpegReader* jpeg), STACK(0))

std::uint32_t Opaque(std::uint32_t red, std::uint32_t green, std::uint32_t blue) { return 0xFF000000 | red << 16 | green << 8 | blue; }
// Reads the picture row by row into the room for one of them.
void ReadPixels(JpegReader* jpeg, std::uint8_t** room, std::uint32_t* to) {
    const bool isGrey = jpeg->parts == 1;
    while (jpeg->row < jpeg->height) {
        Jpeg_ReadRows(jpeg, room, 1);
        const std::uint8_t* from = *room;
        for (std::uint32_t x = 0; x < jpeg->width; ++x, from += isGrey ? 1 : 3) *to++ = isGrey ? Opaque(from[0], from[0], from[0]) : Opaque(from[0], from[1], from[2]);
    }
}
}  // namespace

void ImageLib_ErrorExit(JpegReader* jpeg) {
    JpegErrorsWithWay* const errors = jpeg->errors;
    reinterpret_cast<void (*)(JpegReader*)>(errors->tell)(jpeg);
    Library_GoBack(&errors->back, 1);
}
REPLACE_VOID(0x633450, 0, ImageLib_ErrorExit, s0)

// Slip of the original: the pixels are not freed when the file breaks off.
FilePicture* ImageLib_ReadJpeg(const Text* path) {
    constexpr std::uint32_t kStop = 0x633450;  // ImageLib_ErrorExit
    constexpr int kVersion = 62, kForThisPicture = 1;
    PackFile* const file = PakFileImage_Open(Letters(*path), "rb");
    if (!file) return nullptr;
    JpegErrorsWithWay errors;
    JpegReader jpeg;
    jpeg.errors = Jpeg_UsualErrors(&errors);
    errors.stop = kStop;
    if (setjmp(errors.back)) {
        Jpeg_Delete(&jpeg);
        PakFileImage_Close(file);
        return nullptr;
    }
    Jpeg_MakeReader(&jpeg, kVersion, sizeof jpeg);
    ImageLib_JpegSetSource(reinterpret_cast<JpegBase*>(&jpeg), file);
    Jpeg_ReadHeader(&jpeg, 1);
    Jpeg_Start(&jpeg);
    std::uint8_t** const room = jpeg.memory->rows(&jpeg, kForThisPicture, jpeg.width * jpeg.parts, 1);
    std::uint32_t* const pixels = NewRow<std::uint32_t>(jpeg.width * jpeg.height);
    ReadPixels(&jpeg, room, pixels);
    auto* const picture = ImageLib_ConstructImage(static_cast<FilePicture*>(NewBlock(sizeof(FilePicture))));
    picture->width = jpeg.width;
    picture->height = jpeg.height;
    picture->bits = pixels;
    Jpeg_Finish(&jpeg);
    Jpeg_Delete(&jpeg);
    PakFileImage_Close(file);
    return picture;
}
REPLACE(0x636770, 0, ImageLib_ReadJpeg, s0)
}  // namespace pvzre
