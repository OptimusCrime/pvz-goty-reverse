// The libraries for pictures, sounds and packed files for the program of its own: what file_libraries.h declares, from the libraries of cmake/Libraries.cmake.
// Empty in pvzre.dll, where the original's own are called. Compared picture by picture and sound by sound: tools/check_unpacking.py.
#include "framework/misc/file_libraries.h"
#ifdef PVZRE_OWN_PROGRAM
#include <cstdio>
#include <new>

#include <ivorbisfile.h>
#include <png.h>
#include <zlib.h>
extern "C" {
#include <jpeglib.h>
}

#pragma warning(disable : 4611)  // coming back passes by destructors: nothing here has one

namespace pvzre {
int PakFileImage_Read(void* to, int size, int count, PackFile* file);

// PNG. Our record holds the place to come back to, the library's records hang on it.
namespace {
struct OwnPng : Png {
    png_structp library = nullptr;
    PackFile* file = nullptr;
};
OwnPng& Own(Png* png) { return *static_cast<OwnPng*>(png); }
png_infop Info(PngInfo* info) { return reinterpret_cast<png_infop>(info); }

void GoBack(png_structp library, png_const_charp) { std::longjmp(static_cast<OwnPng*>(png_get_error_ptr(library))->back, 1); }
void SayNothing(png_structp, png_const_charp) {}
void ReadBytes(png_structp library, png_bytep to, png_size_t count) {
    PackFile* const file = static_cast<OwnPng*>(png_get_io_ptr(library))->file;
    if (PakFileImage_Read(to, 1, static_cast<int>(count), file) != static_cast<int>(count)) png_error(library, "Read Error");
}
using Maker = png_structp(PNGAPI*)(png_const_charp, png_voidp, png_error_ptr, png_error_ptr);
Png* NewPng(Maker make) {
    auto* const png = new (std::nothrow) OwnPng;
    if (!png) return nullptr;
    png->library = make(PNG_LIBPNG_VER_STRING, png, GoBack, SayNothing);  // the caller's version is that of the original
    if (png->library) return png;
    delete png;
    return nullptr;
}
void Forget(Png** png) {
    delete static_cast<OwnPng*>(*png);
    *png = nullptr;
}
}  // namespace

PackFile* Png_FileOf(Png* png) { return Own(png).file; }
void Png_Error(Png* png, const char* message) { png_error(Own(png).library, message); }
Png* Png_NewReader(const char*, void*, void*, void*) { return NewPng(png_create_read_struct); }
// The way to read is always ReadBytes, the same as ImageLib_PngReadCallback with the library's own record.
void Png_SetReader(Png* png, PackFile* file, std::uintptr_t) {
    if (!png) return;  // the original's caller asks only afterwards
    Own(png).file = file;
    png_set_read_fn(Own(png).library, png, ReadBytes);
}
PngInfo* Png_NewInfo(Png* png) { return reinterpret_cast<PngInfo*>(png_create_info_struct(Own(png).library)); }
void Png_DeleteReader(Png** png, PngInfo** info, PngInfo**) {
    png_destroy_read_struct(&Own(*png).library, reinterpret_cast<png_infopp>(info), nullptr);
    Forget(png);
}
void Png_ReadInfo(Png* png, PngInfo* info) { png_read_info(Own(png).library, Info(info)); }
void Png_TakeHeader(Png* png, PngInfo* info, std::uint32_t* width, std::uint32_t* height, int* bits, int* kind, int* lines, int* packing, int* filter) {
    png_uint_32 across, down;
    png_get_IHDR(Own(png).library, Info(info), &across, &down, bits, kind, lines, packing, filter);
    *width = across;
    *height = down;
}
void Png_AllAsColours(Png* png) { png_set_expand(Own(png).library); }
void Png_FillAlpha(Png* png, std::uint32_t with, int behind) { png_set_filler(Own(png).library, with, behind); }
void Png_GreyAsColours(Png* png) { png_set_gray_to_rgb(Own(png).library); }
void Png_BlueFirst(Png* png) { png_set_bgr(Own(png).library); }
void Png_ReadRows(Png* png, std::uint32_t** rows, std::uint32_t** shownRows, int count) {
    png_read_rows(Own(png).library, reinterpret_cast<png_bytepp>(rows), reinterpret_cast<png_bytepp>(shownRows), count);
}
void Png_ReadEnd(Png* png, PngInfo* info) { png_read_end(Own(png).library, Info(info)); }

Png* Png_NewWriter(const char*, void*, void*, void*) { return NewPng(png_create_write_struct); }
void Png_DeleteWriter(Png** png, PngInfo** info) {
    png_destroy_write_struct(&Own(*png).library, reinterpret_cast<png_infopp>(info));
    Forget(png);
}
void Png_SetFile(Png* png, void* file) { png_init_io(Own(png).library, static_cast<std::FILE*>(file)); }
void Png_GiveBits(Png* png, PngInfo* info, const PngBits* bits) {
    const png_color_8 given{bits->red, bits->green, bits->blue, bits->grey, bits->alpha};
    png_set_sBIT(Own(png).library, Info(info), &given);
}
void Png_GiveHeader(Png* png, PngInfo* info, int width, int height, int bits, int kind, int lines, int packing, int filter) {
    png_set_IHDR(Own(png).library, Info(info), width, height, bits, kind, lines, packing, filter);
}
void Png_GiveDots(Png* png, PngInfo* info, int across, int down, int unit) { png_set_pHYs(Own(png).library, Info(info), across, down, unit); }
void Png_WriteInfo(Png* png, PngInfo* info) { png_write_info(Own(png).library, Info(info)); }
void Png_WriteRows(Png* png, const std::uint32_t* const* rows, int count) {
    png_write_rows(Own(png).library, reinterpret_cast<png_bytepp>(const_cast<std::uint32_t**>(rows)), count);
}
void Png_WriteEnd(Png* png, PngInfo* info) { png_write_end(Own(png).library, Info(info)); }

// JPEG. The same version as in the original, so our views of its records fit its own.
namespace {

static_assert(JPEG_LIB_VERSION == 62 && sizeof(jpeg_decompress_struct) == sizeof(JpegReader) && sizeof(jpeg_compress_struct) == sizeof(JpegWriter));
static_assert(offsetof(jpeg_decompress_struct, output_width) == offsetof(JpegReader, width) && offsetof(jpeg_decompress_struct, output_components) == offsetof(JpegReader, parts) &&
              offsetof(jpeg_decompress_struct, output_scanline) == offsetof(JpegReader, row) && offsetof(jpeg_memory_mgr, alloc_sarray) == offsetof(JpegMemory, rows));
static_assert(offsetof(jpeg_compress_struct, global_state) == offsetof(JpegWriter, state) && offsetof(jpeg_compress_struct, comp_info) == offsetof(JpegWriter, colourParts) &&
              offsetof(jpeg_compress_struct, quant_tbl_ptrs) == offsetof(JpegWriter, tables) && offsetof(jpeg_compress_struct, optimize_coding) == offsetof(JpegWriter, fitsCodes));
static_assert(sizeof(jpeg_error_mgr) <= offsetof(JpegErrorsWithWay, back) && sizeof(jpeg_error_mgr) <= offsetof(WriterErrors, back) && offsetof(jpeg_error_mgr, output_message) == offsetof(JpegErrorsWithWay, tell));
static_assert(sizeof(jpeg_source_mgr) == offsetof(JpegSource, file) && sizeof(JQUANT_TBL) == sizeof(StepTable) && offsetof(jpeg_component_info, h_samp_factor) == offsetof(ColourPart, across));
static_assert(sizeof(boolean) == sizeof(bool));  // our functions that the library calls answer with bool

j_decompress_ptr Library(JpegReader* jpeg) { return reinterpret_cast<j_decompress_ptr>(jpeg); }
j_compress_ptr Library(JpegWriter* jpeg) { return reinterpret_cast<j_compress_ptr>(jpeg); }
}  // namespace

JpegErrorsWithWay* Jpeg_UsualErrors(JpegErrorsWithWay* errors) { return reinterpret_cast<JpegErrorsWithWay*>(jpeg_std_error(reinterpret_cast<jpeg_error_mgr*>(errors))); }
void Jpeg_Delete(JpegReader* jpeg) { jpeg_destroy_decompress(Library(jpeg)); }
void Jpeg_MakeReader(JpegReader* jpeg, int version, std::size_t size) { jpeg_CreateDecompress(Library(jpeg), version, size); }
int Jpeg_ReadHeader(JpegReader* jpeg, int needsPicture) { return jpeg_read_header(Library(jpeg), needsPicture != 0); }
int Jpeg_Start(JpegReader* jpeg) { return jpeg_start_decompress(Library(jpeg)); }
int Jpeg_ReadRows(JpegReader* jpeg, std::uint8_t** rows, int count) { return static_cast<int>(jpeg_read_scanlines(Library(jpeg), rows, count)); }
int Jpeg_Finish(JpegReader* jpeg) { return jpeg_finish_decompress(Library(jpeg)); }
bool Jpeg_ResyncToRestart(JpegBase* jpeg, int wanted) { return jpeg_resync_to_restart(reinterpret_cast<j_decompress_ptr>(jpeg), wanted) != 0; }
void Jpeg_NothingToDo(JpegBase*) {}

WriterErrors* Jpeg_UsualErrorsToWrite(WriterErrors* errors) { return reinterpret_cast<WriterErrors*>(jpeg_std_error(reinterpret_cast<jpeg_error_mgr*>(errors))); }
void Jpeg_DeleteWriter(JpegWriter* jpeg) { jpeg_destroy_compress(Library(jpeg)); }
StepTable* Jpeg_NewTable(JpegWriter* jpeg) { return reinterpret_cast<StepTable*>(jpeg_alloc_quant_table(reinterpret_cast<j_common_ptr>(jpeg))); }
void Jpeg_MakeWriter(JpegWriter* jpeg, int version, std::size_t size) { jpeg_CreateCompress(Library(jpeg), version, size); }
void Jpeg_SetUsual(JpegWriter* jpeg) { jpeg_set_defaults(Library(jpeg)); }
void Jpeg_SetColours(JpegWriter* jpeg, int colours) { jpeg_set_colorspace(Library(jpeg), static_cast<J_COLOR_SPACE>(colours)); }
void Jpeg_SetFile(JpegWriter* jpeg, void* file) { jpeg_stdio_dest(Library(jpeg), static_cast<std::FILE*>(file)); }
void Jpeg_StartWriting(JpegWriter* jpeg, int writesTables) { jpeg_start_compress(Library(jpeg), writesTables != 0); }
int Jpeg_WriteRows(JpegWriter* jpeg, std::uint8_t** rows, int count) { return static_cast<int>(jpeg_write_scanlines(Library(jpeg), rows, count)); }
void Jpeg_FinishWriting(JpegWriter* jpeg) { jpeg_finish_compress(Library(jpeg)); }

// Ogg Vorbis
namespace {
static_assert(sizeof(OggVorbis_File) <= sizeof(OggFile) && alignof(OggVorbis_File) <= alignof(OggFile));
static_assert(offsetof(vorbis_info, channels) == offsetof(OggInfo, channels) && offsetof(vorbis_info, rate) == offsetof(OggInfo, rate));
OggVorbis_File* Library(OggFile* ogg) { return reinterpret_cast<OggVorbis_File*>(ogg); }
}  // namespace

int Ogg_OpenWith(SoundFile* file, OggFile* ogg, const char* start, int startLength, std::uintptr_t read, std::uintptr_t seek, std::uintptr_t close, std::uintptr_t tell) {
    // The library wants a long, which has 64 bits outside of Windows; of an int only the lower half would be set. It is always the same function.
    static int (*ourTell)(void*) = nullptr;
    ourTell = reinterpret_cast<int (*)(void*)>(tell);
    const ov_callbacks ways{reinterpret_cast<std::size_t (*)(void*, std::size_t, std::size_t, void*)>(read), reinterpret_cast<int (*)(void*, ogg_int64_t, int)>(seek),
                            reinterpret_cast<int (*)(void*)>(close), [](void* source) -> long { return ourTell(source); }};
    return ov_open_callbacks(file, Library(ogg), start, startLength, ways);
}
const OggInfo* Ogg_Info(OggFile* ogg, int part) { return reinterpret_cast<const OggInfo*>(ov_info(Library(ogg), part)); }
std::int64_t Ogg_Length(OggFile* ogg, int part) { return ov_pcm_total(Library(ogg), part); }
int Ogg_Read(OggFile* ogg, void* room, int length, int* part) { return static_cast<int>(ov_read(Library(ogg), static_cast<char*>(room), length, part)); }
int Ogg_Close(OggFile* ogg) { return ov_clear(Library(ogg)); }

// zlib
std::uint32_t Zlib_Crc32(std::uint32_t before, const void* bytes, std::uint32_t size) { return crc32(before, static_cast<const Bytef*>(bytes), size); }
int Zlib_Uncompress(void* to, int* size, const void* from, int packedSize) {
    uLongf room = *size;
    const int answer = uncompress(static_cast<Bytef*>(to), &room, static_cast<const Bytef*>(from), packedSize);
    *size = static_cast<int>(room);
    return answer;
}
}  // namespace pvzre
#endif  // PVZRE_OWN_PROGRAM
