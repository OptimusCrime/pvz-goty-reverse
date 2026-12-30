// JPEG files written with the library libjpeg, with the maker's own steps of quality (re/framework_fonts.md).
#include <algorithm>
#include <csetjmp>

#include "framework/misc/resource_files.h"
#include "framework/misc/resource_jpeg_steps.h"

#pragma warning(disable : 4611)  // coming back passes by destructors: the function that begins has none

namespace pvzre {
using namespace misc;
struct JpegWriter;
namespace {
enum Message : int { WrongState = 20, NoSuchTable = 31 };
struct WriterErrors { union { char all[0xC4];
    void (*stop)(JpegWriter* jpeg);
    AT(0x14, int, message);  AT(0x18, int, number);
    AT(0x84, std::jmp_buf, back);
}; };
struct StepTable { std::uint16_t steps[64]; bool isWritten; };
struct ColourPart { int number, index, across, down; };  // how many samples a block has
static_assert(sizeof(std::jmp_buf) == 0x40 && offsetof(StepTable, isWritten) == 0x80);
}  // namespace
struct JpegWriter { union { char all[0x168];
    WriterErrors* errors;
    AT(0x14, int, state);
    AT(0x1C, std::uint32_t, width);  AT(0x20, std::uint32_t, height);
    AT(0x24, int, parts);  AT(0x28, int, colours);
    AT(0x44, ColourPart*, colourParts);
    AT_LIST(0x48, StepTable*, tables, [4]);
    AT(0xB2, bool, fitsCodes);  // to the picture, in two passes
}; };
static_assert(sizeof(JpegWriter) == 0x168);
namespace {
ORIGINAL(0x6A00DB, void, FreeRow, (void* block), STACK(0))
ORIGINAL(0x6A0FA1, void*, Disk_OpenFile, (const char* path, const char* mode), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Disk_CloseFile, (void* file), STACK(0))
ORIGINAL(0x6586C0, WriterErrors*, Jpeg_UsualErrorsToWrite, (WriterErrors* errors), STACK(0))
ORIGINAL(0x653A40, void, Jpeg_DeleteWriter, (JpegWriter* jpeg), STACK(0))
ORIGINAL(0x658240, StepTable*, Jpeg_NewTable, (JpegWriter* jpeg), STACK(0))
ORIGINAL(0x6538D0, void, Jpeg_MakeWriter, (JpegWriter* jpeg, int version, std::size_t size), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x657460, void, Jpeg_SetUsual, (JpegWriter* jpeg), STACK(0))
ORIGINAL(0x6576C0, void, Jpeg_SetColours, (JpegWriter* jpeg, int colours), STACK(1) STACK(0))
ORIGINAL(0x658400, void, Jpeg_SetFile, (JpegWriter* jpeg, void* file), STACK(1) STACK(0))
ORIGINAL(0x657CD0, void, Jpeg_StartWriting, (JpegWriter* jpeg, int writesTables), STACK(1) STACK(0))
ORIGINAL(0x657D90, int, Jpeg_WriteRows, (JpegWriter* jpeg, std::uint8_t** rows, int count), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x653B00, void, Jpeg_FinishWriting, (JpegWriter* jpeg), STACK(0))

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
    constexpr std::uint32_t kStop = 0x633450;  // ImageLib_ErrorExit
    constexpr int kVersion = 62, kParts = 3, kHalf = 50;
    void* const file = Disk_OpenFile(Letters(*path), "wb");
    if (!file) return false;
    WriterErrors errors;
    JpegWriter jpeg;
    jpeg.errors = Jpeg_UsualErrorsToWrite(&errors);
    errors.stop = reinterpret_cast<void (*)(JpegWriter*)>(kStop);
    if (setjmp(errors.back)) {
        Jpeg_DeleteWriter(&jpeg);
        Disk_CloseFile(file);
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
    std::uint8_t* row = static_cast<std::uint8_t*>(NewRowOfBytes(picture->width * kParts));
    const std::uint32_t* from = picture->bits;
    for (int y = 0; y < picture->height; ++y) {
        std::uint8_t* to = row;
        for (int x = 0; x < picture->width; ++x) {
            const std::uint32_t pixel = *from++;
            for (int shift = 16; shift >= 0; shift -= 8) *to++ = static_cast<std::uint8_t>(pixel >> shift);
        }
        Jpeg_WriteRows(&jpeg, &row, 1);
    }
    FreeRow(row);
    Jpeg_FinishWriting(&jpeg);
    Jpeg_DeleteWriter(&jpeg);
    Disk_CloseFile(file);
    return true;
}
REPLACE(0x633640, 0, ImageLib_WriteJpeg, s0, s1, s2)
}  // namespace pvzre
