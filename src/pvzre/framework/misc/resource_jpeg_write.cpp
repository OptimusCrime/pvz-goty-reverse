// JPEG files written with the library libjpeg, with the maker's own steps of quality (re/framework_fonts.md).
#include <algorithm>
#include <csetjmp>

#include "framework/library.h"
#include "framework/misc/file_libraries.h"
#include "framework/misc/resource_files.h"
#include "framework/misc/resource_jpeg_steps.h"

#pragma warning(disable : 4611)  // coming back passes by destructors: the function that begins has none

namespace pvzre {
using namespace misc;
void ImageLib_ErrorExit(JpegReader* jpeg);
namespace {
enum Message : int { WrongState = 20, NoSuchTable = 31 };
void Complain(JpegWriter* jpeg, Message message, int number) {
    jpeg->errors->message = message;
    jpeg->errors->number = number;
    jpeg->errors->stop(jpeg);
}
}  // namespace

// Between two steps of quality their numbers are mixed. Slip of the original: in the upper half always with the finest step instead of the next one (the larger of two numbers is taken, not the smaller).
void ImageLib_SetJpegQuality(JpegWriter* jpeg, int which, const JpegStep* steps, int quality) {
    constexpr int kBest = 100, kApart = 10, kHalf = 50, kBeforeWriting = 100, kTables = 4, kLargest = 0xFF;
    quality = std::clamp(quality, 0, kBest);
    if (jpeg->state != kBeforeWriting) Complain(jpeg, WrongState, jpeg->state);
    if (which < 0 || which >= kTables) Complain(jpeg, NoSuchTable, which);
    StepTable*& table = jpeg->tables[which];
    if (!table) table = Jpeg_NewTable(jpeg);
    const bool isUpperHalf = quality > kHalf;
    const int first = quality / kApart + isUpperHalf, second = isUpperHalf ? kJpegSteps - 1 : first + 1;
    const int share = quality % kApart * kApart;
    for (int i = 0; i < 64; ++i) {
        const int mixed = (steps[first][i] * (kBest - share) + steps[second][i] * share) / kBest;
        table->steps[i] = static_cast<std::uint16_t>(std::clamp(mixed, 1, kLargest));
    }
    table->isWritten = false;
}
REPLACE_VOID(0x633490, 0, ImageLib_SetJpegQuality, s0, s1, s2, s3)

// Slip of the original: the room for a row is not freed when writing breaks off.
bool ImageLib_WriteJpeg(const Text* path, const FilePicture* picture, int quality) {
    enum Colours : int { RedGreenBlue = 2, BrightnessAndColours = 3 };
    constexpr int kVersion = 62, kParts = 3, kHalf = 50;
    void* const file = Library_OpenFile(Letters(*path), "wb");
    if (!file) return false;
    WriterErrors errors;
    JpegWriter jpeg;
    jpeg.errors = Jpeg_UsualErrorsToWrite(&errors);
    errors.stop = reinterpret_cast<void (*)(JpegWriter*)>(PLACE_OF(0x633450, ImageLib_ErrorExit));
    if (setjmp(errors.back)) {
        Jpeg_DeleteWriter(&jpeg);
        Library_CloseFile(file);
        return false;
    }
    Jpeg_MakeWriter(&jpeg, kVersion, sizeof jpeg);
    jpeg.width = picture->width;
    jpeg.height = picture->height;
    jpeg.parts = kParts;
    jpeg.colours = RedGreenBlue;
    Jpeg_SetUsual(&jpeg);
    jpeg.fitsCodes = true;
    Jpeg_SetColours(&jpeg, BrightnessAndColours);
    ImageLib_SetJpegQuality(&jpeg, 0, kBrightnessSteps, quality);
    ImageLib_SetJpegQuality(&jpeg, 1, kColourSteps, quality);
    if (quality > kHalf) jpeg.colourParts[0].across = jpeg.colourParts[0].down = 1;  // colours as fine as the brightness
    Jpeg_SetFile(&jpeg, file);
    Jpeg_StartWriting(&jpeg, 1);
    std::uint8_t* row = static_cast<std::uint8_t*>(Library_NewArray(picture->width * kParts));
    const std::uint32_t* from = picture->bits;
    for (int y = 0; y < picture->height; ++y) {
        std::uint8_t* to = row;
        for (int x = 0; x < picture->width; ++x) {
            const std::uint32_t pixel = *from++;
            for (int shift = 16; shift >= 0; shift -= 8) *to++ = static_cast<std::uint8_t>(pixel >> shift);
        }
        Jpeg_WriteRows(&jpeg, &row, 1);
    }
    Library_DeleteArray(row);
    Jpeg_FinishWriting(&jpeg);
    Jpeg_DeleteWriter(&jpeg);
    Library_CloseFile(file);
    return true;
}
REPLACE(0x633640, 0, ImageLib_WriteJpeg, s0, s1, s2)
}  // namespace pvzre
