#pragma once
// The libraries for pictures, sounds and packed files inside the original: libpng, libjpeg, Tremor (Ogg Vorbis) and zlib, each function once under one name.
// With PVZRE_OWN_PROGRAM (docs/own_program.md) they are plain functions that call the libraries of cmake/Libraries.cmake: file_libraries_own.cpp.
//
// png and jpeg come back to where the caller began (setjmp) when something is wrong with a file.
#include <csetjmp>
#include <cstddef>
#include <cstdint>
#include "layout.h"
#include "framework/library.h"
#include "game/records.h"

#ifdef PVZRE_OWN_PROGRAM
#pragma push_macro("ORIGINAL")
#undef ORIGINAL
#define ORIGINAL(address, result, name, parameters, places) result name parameters;
#endif

namespace pvzre {
struct PackFile;
struct SoundFile;

// PNG
struct Png { std::jmp_buf back; };  // its record begins with the place to come back to
struct PngInfo;
struct PngBits { std::uint8_t red, green, blue, grey, alpha; };
ORIGINAL(0x657EC0, void, Png_Error, (Png* png, const char* message), STACK(1) STACK(0))
ORIGINAL(0x650DD0, Png*, Png_NewReader, (const char* version, void* errors, void* onError, void* onWarning), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x653860, void, Png_SetReader, (Png* png, PackFile* file, std::uintptr_t read), STACK(2) STACK(1) STACK(0))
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

ORIGINAL(0x648740, Png*, Png_NewWriter, (const char* version, void* errors, void* onError, void* onWarning), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x648D20, void, Png_DeleteWriter, (Png** png, PngInfo** info), STACK(1) STACK(0))
ORIGINAL(0x6537D0, void, Png_SetFile, (Png* png, void* file), STACK(1) STACK(0))
ORIGINAL(0x652990, void, Png_GiveBits, (Png* png, PngInfo* info, const PngBits* bits), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x652620, void, Png_GiveHeader, (Png* png, PngInfo* info, int width, int height, int bits, int kind, int lines, int packing, int filter), STACK(8) STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x652910, void, Png_GiveDots, (Png* png, PngInfo* info, int across, int down, int unit), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x648150, void, Png_WriteInfo, (Png* png, PngInfo* info), STACK(1) STACK(0))
ORIGINAL(0x648850, void, Png_WriteRows, (Png* png, const std::uint32_t* const* rows, int count), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6485C0, void, Png_WriteEnd, (Png* png, PngInfo* info), STACK(1) STACK(0))
#ifdef PVZRE_OWN_PROGRAM
PackFile* Png_FileOf(Png* png);
#else
inline PackFile* Png_FileOf(Png* png) {
    constexpr int kFileAt = 0x54;
    return *reinterpret_cast<PackFile**>(reinterpret_cast<char*>(png) + kFileAt);
}
#endif

// JPEG, reading. JpegBase is what the records for reading and for writing have in common.
struct JpegBase;
struct JpegErrors { void (*stop)(JpegBase*); void (*warn)(JpegBase*, int level); void* others[3]; int message; };
struct JpegRoom { void* (*small)(JpegBase*, int pool, std::size_t size); };
struct JpegSource {
    const std::uint8_t* next; std::size_t left; void* functions[5];
    PackFile* file; std::uint8_t* room; bool atStart;
};
struct JpegBase { JpegErrors* errors; JpegRoom* rooms; void* unused[2]; int unused10[2]; JpegSource* source; };
static_assert(In32Bits(offsetof(JpegErrors, message) == 0x14 && offsetof(JpegBase, source) == 0x18 && offsetof(JpegSource, file) == 0x1C && sizeof(JpegSource) == 0x28));
struct JpegErrorsWithWay {
    std::uintptr_t stop;                      // 0x0
    void* unused4;
    void* tell;                               // 0x8
    void* unusedC[2];
    int message[23];                          // 0x14: its number, what stands in it, and how many there were
    void* words;                              // 0x70: of all messages
    int lastWords;
    void* moreWords;
    int placesOfMore[2];
    std::jmp_buf back;                        // 0x84
};
static_assert(In32Bits(sizeof(JpegErrorsWithWay) == 0xc4));
struct JpegMemory { void* small; void* large; std::uint8_t** (*rows)(void* jpeg, int pool, int width, int count); };
struct JpegReader {
    JpegErrorsWithWay* errors;                // 0x0
    JpegMemory* memory;                       // 0x4
    void* unused8[2];
    int unused10[2];
    JpegSource* source;                       // 0x18
    int unused1C[7];
    double brightness;                        // 0x38
    char unused40[0x1C];
    std::uint32_t width;                      // 0x5c
    std::uint32_t height;                     // 0x60
    int unused64;
    int parts;                                // 0x68: of a pixel: grey or red, green, blue
    int unused6C[2];
    void* unused74;
    std::uint32_t row;                        // 0x78
    char unused7C[sizeof(void*) == 4 ? 0x134 : 0x1BC];
};
static_assert(In32Bits(sizeof(JpegReader) == 0x1B0 && sizeof(std::jmp_buf) == 0x40));
ORIGINAL(0x6586C0, JpegErrorsWithWay*, Jpeg_UsualErrors, (JpegErrorsWithWay* errors), STACK(0))
ORIGINAL(0x653A40, void, Jpeg_Delete, (JpegReader* jpeg), STACK(0))
ORIGINAL(0x652D80, void, Jpeg_MakeReader, (JpegReader* jpeg, int version, std::size_t size), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6531E0, int, Jpeg_ReadHeader, (JpegReader* jpeg, int needsPicture), STACK(1) STACK(0))
ORIGINAL(0x650A40, int, Jpeg_Start, (JpegReader* jpeg), STACK(0))
ORIGINAL(0x650CE0, int, Jpeg_ReadRows, (JpegReader* jpeg, std::uint8_t** rows, int count), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6533C0, int, Jpeg_Finish, (JpegReader* jpeg), STACK(0))
bool Jpeg_ResyncToRestart(JpegBase* jpeg, int wanted);  // these two are only handed to the library, by their place
void Jpeg_NothingToDo(JpegBase* jpeg);

// JPEG, writing
struct JpegWriter;
struct WriterErrors {
    void (*stop)(JpegWriter* jpeg);           // 0x0
    void* unused4[4];
    int message;                              // 0x14
    int number;                               // 0x18
    int unused1C[21];
    void* words;                              // 0x70: of all messages
    int lastWords;
    void* moreWords;
    int placesOfMore[2];
    std::jmp_buf back;                        // 0x84
};
static_assert(In32Bits(sizeof(WriterErrors) == 0xc4));
struct StepTable { std::uint16_t steps[64]; bool isWritten; };
struct ColourPart { int number, index, across, down; };  // how many samples a block has
static_assert(In32Bits(sizeof(std::jmp_buf) == 0x40 && offsetof(StepTable, isWritten) == 0x80));
struct JpegWriter {
    WriterErrors* errors;                     // 0x0
    void* unused4[3];
    int unused10;
    int state;                                // 0x14
    void* target;                             // 0x18
    std::uint32_t width;                      // 0x1c
    std::uint32_t height;                     // 0x20
    int parts;                                // 0x24
    int colours;                              // 0x28
    double brightness;                        // 0x30
    int unused38[3];
    ColourPart* colourParts;                  // 0x44
    StepTable* tables[4];                     // 0x48
    void* unused58[8];
    char unused78[0x30];
    int unusedA8;
    void* unusedAC;
    bool unusedB0[2];
    bool fitsCodes;                           // 0xb2: to the picture, in two passes
    char unusedB3[sizeof(void*) == 4 ? 0xB5 : 0xF5];
};
static_assert(In32Bits(sizeof(JpegWriter) == 0x168));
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

// Ogg Vorbis
#ifdef PVZRE_OWN_PROGRAM
struct OggFile { alignas(8) char all[0x400]; };  // room enough for the record of today's version
#else
struct OggFile { char all[0x12C]; };
#endif
struct OggInfo { int version, channels; std::uint32_t rate; };
ORIGINAL(0x647840, int, Ogg_OpenWith, (SoundFile* file, OggFile* ogg, const char* start, int startLength, std::uintptr_t read, std::uintptr_t seek, std::uintptr_t close, std::uintptr_t tell), STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x647E10, const OggInfo*, Ogg_Info, (OggFile* ogg, int part), STACK(1) STACK(0))
ORIGINAL(0x6478A0, std::int64_t, Ogg_Length, (OggFile* ogg, int part), STACK(1) STACK(0))
ORIGINAL(0x647E80, int, Ogg_Read, (OggFile* ogg, void* room, int length, int* part), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6476E0, int, Ogg_Close, (OggFile* ogg), STACK(0))

// zlib
ORIGINAL(0x637A60, std::uint32_t, Zlib_Crc32, (std::uint32_t before, const void* bytes, std::uint32_t size), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x637C10, int, Zlib_Uncompress, (void* to, int* size, const void* from, int packedSize), STACK(3) STACK(2) STACK(1) STACK(0))
}  // namespace pvzre

#ifdef PVZRE_OWN_PROGRAM
#pragma pop_macro("ORIGINAL")
#endif
