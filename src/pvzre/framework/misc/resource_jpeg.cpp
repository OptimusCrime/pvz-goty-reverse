// JPEG files with the library libjpeg, which comes back to where it began when something is wrong (re/framework_fonts.md).
#include <csetjmp>

#include "framework/library.h"
#include "framework/misc/file_libraries.h"
#include "framework/misc/resource_files.h"

#pragma warning(disable : 4611)  // coming back passes by destructors: the function that begins has none

namespace pvzre {
using namespace misc;
namespace {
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

// What the JPEG library asks for bytes.
constexpr int kJpegRoom = 0x1000;

void ImageLib_JpegInitSource(JpegBase* jpeg) { jpeg->source->atStart = true; }
REPLACE_VOID(0x636580, 0, ImageLib_JpegInitSource, s0)
bool ImageLib_JpegFillBuffer(JpegBase* jpeg) {
    enum Message : int { kEmptyFile = 42, kFileEnds = 120 };
    JpegSource* const source = jpeg->source;
    std::uint32_t count = PakFileImage_Read(source->room, 1, kJpegRoom, source->file);
    if (count == 0) {
        if (source->atStart) {
            jpeg->errors->message = kEmptyFile;
            jpeg->errors->stop(jpeg);
        }
        jpeg->errors->message = kFileEnds;
        jpeg->errors->warn(jpeg, -1);
        source->room[0] = 0xFF;  // the mark for the end of a picture
        source->room[1] = 0xD9;
        count = 2;
    }
    source->next = source->room;
    source->left = count;
    source->atStart = false;
    return true;
}
REPLACE(0x6365A0, 0, ImageLib_JpegFillBuffer, s0)
void ImageLib_JpegSkipInput(JpegBase* jpeg, int count) {
    JpegSource* const source = jpeg->source;
    if (count <= 0) return;
    while (count > static_cast<int>(source->left)) {
        count -= source->left;
        ImageLib_JpegFillBuffer(jpeg);
    }
    source->next += count;
    source->left -= count;
}
REPLACE_VOID(0x636660, 0, ImageLib_JpegSkipInput, s0, s1)
void ImageLib_JpegSetSource(JpegBase* jpeg, PackFile* file) {
    const std::uintptr_t functions[] = {PLACE_OF(0x636580, ImageLib_JpegInitSource), PLACE_OF(0x6365A0, ImageLib_JpegFillBuffer), PLACE_OF(0x636660, ImageLib_JpegSkipInput),
                                       PLACE_OF(0x656570, Jpeg_ResyncToRestart), PLACE_OF(0x677070, Jpeg_NothingToDo)};
    if (!jpeg->source) {
        jpeg->source = static_cast<JpegSource*>(jpeg->rooms->small(jpeg, 0, sizeof(JpegSource)));
        jpeg->source->room = static_cast<std::uint8_t*>(jpeg->rooms->small(jpeg, 0, kJpegRoom));
    }
    JpegSource* const source = jpeg->source;
    for (int i = 0; i < 5; ++i) source->functions[i] = reinterpret_cast<void*>(functions[i]);
    source->file = file;
    source->left = 0;
    source->next = nullptr;
}
REPLACE_VOID(0x6366C0, 0, ImageLib_JpegSetSource, s0, s1)

void ImageLib_ErrorExit(JpegReader* jpeg) {
    JpegErrorsWithWay* const errors = jpeg->errors;
    reinterpret_cast<void (*)(JpegReader*)>(errors->tell)(jpeg);
    Library_GoBack(&errors->back, 1);
}
REPLACE_VOID(0x633450, 0, ImageLib_ErrorExit, s0)

// Slip of the original: the pixels are not freed when the file breaks off.
FilePicture* ImageLib_ReadJpeg(const Text* path) {
    constexpr int kVersion = 62, kForThisPicture = 1;
    PackFile* const file = PakFileImage_Open(Letters(*path), "rb");
    if (!file) return nullptr;
    JpegErrorsWithWay errors;
    JpegReader jpeg;
    jpeg.errors = Jpeg_UsualErrors(&errors);
    errors.stop = PLACE_OF(0x633450, ImageLib_ErrorExit);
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
    auto* const picture = ImageLib_ConstructImage(static_cast<FilePicture*>(Library_New(sizeof(FilePicture))));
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
