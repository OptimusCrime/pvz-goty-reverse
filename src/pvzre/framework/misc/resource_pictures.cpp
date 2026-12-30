// Pictures out of files: which file belongs to a name, transparency from a second one, TGA, and how the JPEG library gets its bytes (re/resources.md).
#include <cstddef>
#include <new>

#include "framework/misc/resource_files.h"
#include "game/object_calls.h"

namespace pvzre {
using namespace misc;
FilePicture* ImageLib_ReadPng(const Text* path);
FilePicture* ImageLib_ReadGif(const Text* path);
FilePicture* ImageLib_ReadTga(const Text* path);
FilePicture* ImageLib_FindImage(const Text* path, bool withAlpha);
namespace {
ORIGINAL(0x6A00DB, void, FreeRow, (void* block), STACK(0))
ORIGINAL(0x6A0DB3, int, Library_CompareNoCase, (const char* a, const char* b), STACK(1) STACK(0))
ORIGINAL(0x6320F0, FilePicture*, ReadPng, (const Text* path), STACK(0))
ORIGINAL(0x636770, FilePicture*, ReadJpeg, (const Text* path), STACK(0))
ORIGINAL(0x636CD0, FilePicture*, ReadJpeg2000, (const Text* path), STACK(0))
Text& g_pathRead = *reinterpret_cast<Text*>(0x7E39F8);       // the file read last
Text& g_alphaPathRead = *reinterpret_cast<Text*>(0x7E39C0);  // and the one with its transparency
}  // namespace

FilePicture* ImageLib_ConstructImage(FilePicture* picture) {
    picture->table = reinterpret_cast<void*>(0x702F30);
    picture->width = picture->height = 0;
    picture->bits = nullptr;
    return picture;
}
REPLACE(0x631FD0, 0, ImageLib_ConstructImage, ecx)
void ImageLib_DestructImage(FilePicture* picture) {
    picture->table = reinterpret_cast<void*>(0x702F30);
    FreeRow(picture->bits);
}
REPLACE_VOID(0x632040, 0, ImageLib_DestructImage, ecx)
FilePicture* ImageLib_DeleteImage(FilePicture* picture, int flags) {
    ImageLib_DestructImage(picture);
    if (flags & 1) FreeBlock(picture);
    return picture;
}
REPLACE(0x632010, 4, ImageLib_DeleteImage, ecx, s0)

FilePicture* ImageLib_ReadTga(const Text* path) {
    constexpr std::uint8_t kBits = 32, kKind = 0x28;  // with transparency, from the top down; nothing else is read
    PackFile* const file = PakFileImage_Open(Letters(*path), "rb");
    if (!file) return nullptr;
    const auto read = [file](auto& value) { PakFileImage_Read(&value, sizeof value, 1, file); };
    std::uint8_t small;
    std::uint16_t number, width = 0, height = 0;
    std::uint8_t bits = kBits, kind = kKind;
    for (int i = 0; i < 3; ++i) read(small);  // length of the name, colours, how packed
    read(number); read(number); read(small);  // the table of colours
    read(number); read(number);               // where it begins
    read(width); read(height);
    read(bits); read(kind);
    if (bits != kBits || kind != kKind) {
        PakFileImage_Close(file);
        return nullptr;
    }
    auto* const picture = ImageLib_ConstructImage(static_cast<FilePicture*>(NewBlock(sizeof(FilePicture))));
    picture->width = width;
    picture->height = height;
    picture->bits = NewRow<std::uint32_t>(width * height);
    PakFileImage_Read(picture->bits, sizeof(std::uint32_t), picture->width * picture->height, file);
    PakFileImage_Close(file);
    return picture;
}
REPLACE(0x632340, 0, ImageLib_ReadTga, s0)

namespace {
constexpr std::uint32_t kColors = 0xFFFFFF;
struct Ending { const char* letters; FilePicture* (*read)(const Text* path); };
constexpr Ending kEndings[] = {{".tga", ImageLib_ReadTga}, {".jpg", ReadJpeg}, {".gif", ImageLib_ReadGif}, {".jp2", ReadJpeg2000}, {".j2k", ReadJpeg2000}, {".png", ReadPng}};

// name.gif: transparency in _name.gif, else in name_.gif.
FilePicture* FindAlpha(const Text* path, int slash, const Text& name) {
    LocalText kept(static_cast<const Text*>(&g_pathRead));
    FilePicture* alpha;
    {
        LocalText last([&](Text* t) { String_Part(t, path, slash + 1, Length(*path) - slash - 1); });
        LocalText folder([&](Text* t) { String_Part(t, path, 0, slash + 1); });
        LocalText start([&](Text* t) { String_Concat(t, &folder, "_"); });
        LocalText whole([&](Text* t) { String_ConcatText(t, &start, &last); });
        alpha = ImageLib_FindImage(&whole, false);
    }
    if (!alpha) {
        LocalText whole([&](Text* t) { String_Concat(t, &name, "_"); });
        alpha = ImageLib_FindImage(&whole, false);
    }
    String_AssignString(&g_alphaPathRead, &g_pathRead);
    String_AssignString(&g_pathRead, &kept);
    return alpha;
}
// Without a picture of its own the transparency is drawn in one colour.
FilePicture* Join(FilePicture* picture, FilePicture* alpha) {
    if (!picture) {
        const std::uint32_t color = *reinterpret_cast<const std::uint32_t*>(0x7230DC);
        const int count = alpha->width * alpha->height;
        for (int i = 0; i < count; ++i) alpha->bits[i] = (alpha->bits[i] & 0xFF) << 24 | color;
        return alpha;
    }
    if (picture->width == alpha->width && picture->height == alpha->height) {
        const int count = picture->width * picture->height;
        for (int i = 0; i < count; ++i) picture->bits[i] = (picture->bits[i] & kColors) | alpha->bits[i] << 24;
    }
    CallVirtual<void*>(alpha, kDelete, 1);
    return picture;
}
}  // namespace
// Tries the kinds one after the other, or only that of the ending.
FilePicture* ImageLib_FindImage(const Text* path, bool withAlpha) {
    if (!*reinterpret_cast<const bool*>(0x722447)) withAlpha = false;
    const int dot = LastIndexOf(*path, '.'), back = LastIndexOf(*path, '\\'), forward = LastIndexOf(*path, '/'), slash = back > forward ? back : forward;
    LocalText ending, name;
    if (dot > slash) {
        {
            LocalText part([&](Text* t) { String_Part(t, path, dot, Length(*path) - dot); });
            String_AssignString(&ending, &part);
        }
        LocalText part([&](Text* t) { String_Part(t, path, 0, dot); });
        String_AssignString(&name, &part);
    } else String_AssignString(&name, path);
    FilePicture* picture = nullptr;
    String_AssignC(&g_pathRead, "");
    for (const Ending& kind : kEndings) {
        if (picture) break;
        if (Library_CompareNoCase(Letters(static_cast<const Text&>(ending)), kind.letters) != 0 && Length(ending) != 0) continue;
        {
            LocalText whole([&](Text* t) { String_Concat(t, &name, kind.letters); });
            String_AssignString(&g_pathRead, &whole);
        }
        picture = kind.read(&g_pathRead);
    }
    if (!withAlpha) return picture;
    FilePicture* const alpha = FindAlpha(path, slash, *path);
    return alpha ? Join(picture, alpha) : picture;
}
REPLACE(0x6370E0, 0, ImageLib_FindImage, s0, s1)

// What the JPEG library asks for bytes.
struct JpegBase;
struct JpegErrors { void (*stop)(JpegBase*); void (*warn)(JpegBase*, int level); void* others[3]; int message; };
struct JpegRoom { void* (*small)(JpegBase*, int pool, std::size_t size); };
struct JpegSource {
    const std::uint8_t* next; std::uint32_t left; void* functions[5];
    PackFile* file; std::uint8_t* room; bool atStart;
};
struct JpegBase { JpegErrors* errors; JpegRoom* rooms; int unused[4]; JpegSource* source; };
static_assert(offsetof(JpegErrors, message) == 0x14 && offsetof(JpegBase, source) == 0x18 && offsetof(JpegSource, file) == 0x1C && sizeof(JpegSource) == 0x28);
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
    constexpr std::uint32_t kFunctions[] = {0x636580, 0x6365A0, 0x636660, 0x656570, 0x677070};
    if (!jpeg->source) {
        jpeg->source = static_cast<JpegSource*>(jpeg->rooms->small(jpeg, 0, sizeof(JpegSource)));
        jpeg->source->room = static_cast<std::uint8_t*>(jpeg->rooms->small(jpeg, 0, kJpegRoom));
    }
    JpegSource* const source = jpeg->source;
    for (int i = 0; i < 5; ++i) source->functions[i] = reinterpret_cast<void*>(kFunctions[i]);
    source->file = file;
    source->left = 0;
    source->next = nullptr;
}
REPLACE_VOID(0x6366C0, 0, ImageLib_JpegSetSource, s0, s1)

// The library for JPEG 2000 is not delivered.
void ImageLib_UnloadJ2KLibrary() {
    void*& library = *reinterpret_cast<void**>(0x731D9C);
    if (!library) return;
    windows::Call<int>(windows::kFreeLibrary, library);
    library = nullptr;
    *reinterpret_cast<bool*>(0x722446) = true;
}
REPLACE_VOID(0x636C30, 0, ImageLib_UnloadJ2KLibrary, ecx)
void ImageLib_SetJ2KText(const Text* text) { String_AssignString(reinterpret_cast<Text*>(0x7E39DC), text); }
REPLACE_VOID(0x636C60, 0, ImageLib_SetJ2KText, s0)
int ImageLib_J2KSeekCallback(PackFile* file, int to) { return PakFileImage_Seek(file, to, 0); }
REPLACE(0x636C80, 8, ImageLib_J2KSeekCallback, s0, s1)
int ImageLib_J2KReadCallback(void* room, int count, PackFile* file) { return PakFileImage_Read(room, 1, count, file); }
REPLACE(0x636CA0, 12, ImageLib_J2KReadCallback, s0, s1, s2)
}  // namespace pvzre
