// Pictures in the memory shared with other games (re/framework_drawing.md). The game switches that off at its start.
#include "framework/tables/picture_tables.h"
#include "framework/graphics/blit_surface.h"
#include "framework/library.h"
#include "framework/misc/shared_cache.h"

namespace pvzre {
using namespace misc;
SurfacePicture* DDImage_ConstructForInterface(SurfacePicture* picture);

namespace {
constexpr const char* kKind = "DDImage:";
constexpr int kPaletteBytes = kPaletteSize * sizeof(std::uint32_t);
// The number that says how the pixels follow; its upper half are the picture's own flags.
enum Layout : unsigned { kHasPalette = 1, kIsAnimated = 2, kFlagsShift = 16 };

int PixelsOf(const MemoryPicture* picture) { return picture->width * picture->height; }
int SizeOfEntry(const MemoryPicture* picture) {
    constexpr int kHead = 3 * sizeof(int), kCells = 2 * sizeof(int), kMarks = 7;
    const int pixels = PixelsOf(picture);
    return kHead + (picture->colours ? pixels + kPaletteBytes : pixels * static_cast<int>(sizeof(std::uint32_t))) + kCells + kMarks;
}
// What makes the entry old: the picture's file with any ending, or its alpha in a file beside it, "name_" or "_name".
void SendFilesToWatch(const Text* path, const Text* name) {
    const int slash = LastIndexOf(*path, '\\') > LastIndexOf(*path, '/') ? LastIndexOf(*path, '\\') : LastIndexOf(*path, '/');
    const int start = slash + 1;
    const LocalText file([=](Text* t) { String_Part(t, path, start, Length(*path) - start); });
    const LocalText folder([=](Text* t) { String_Part(t, path, 0, start); });
    const LocalText any([=](Text* t) { String_Concat(t, path, ".*\n"); });
    const LocalText twice([&](Text* t) { String_ConcatText(t, &any, path); });
    const LocalText behind([&](Text* t) { String_Concat(t, &twice, "_.*\n"); });
    const LocalText inFolder([&](Text* t) { String_ConcatText(t, &behind, &folder); });
    const LocalText line([&](Text* t) { String_Concat(t, &inFolder, "_"); });
    const LocalText before([&](Text* t) { String_ConcatText(t, &line, &file); });
    const LocalText all([&](Text* t) { String_Concat(t, &before, ".*"); });
    const LocalText kind([=](Text* t) { String_ConcatLetters(t, kKind, name); });
    SharedCache_SendRequest(g_sharedCache, path, &kind, &all);
}
}  // namespace

// Nothing if the picture is not there.
SurfacePicture* DDImage_ReadFromCache(const Text* path, const Text* name) {
    std::uint8_t* entry;
    int size;
    {
        const LocalText kind([=](Text* t) { String_ConcatLetters(t, kKind, name); });
        if (!SharedCache_OpenRead(g_sharedCache, path, &kind, &entry, &size)) return nullptr;
    }
    auto* const picture = DDImage_ConstructForInterface(static_cast<SurfacePicture*>(Library_New(sizeof(SurfacePicture))));
    EntryReader from(entry);
    from.Read(picture->width, picture->height);
    const int layout = from.Number();
    picture->flags = static_cast<unsigned>(layout >> kFlagsShift);
    const int pixels = PixelsOf(picture);
    if (layout & kHasPalette) {
        picture->colours = NewBlock<std::uint32_t>(kPaletteSize);
        picture->numbers = NewBlock<std::uint8_t>(pixels);
        from.Bytes(picture->colours, kPaletteBytes);
        from.Bytes(picture->numbers, pixels);
    } else {
        picture->bits = NewBlock<std::uint32_t>(pixels + 1);
        picture->bits[pixels] = kPictureEnd;
        from.Bytes(picture->bits, pixels * static_cast<int>(sizeof(std::uint32_t)));
    }
    from.Read(picture->columns, picture->rows);
    from.Read(picture->isModeForced, picture->hasClearPixels, picture->isPartlyClear, picture->changesOften, picture->dropsBits, picture->wantsColours, picture->isChanged);
    SharedCache_CloseRead(g_sharedCache, entry);
    return picture;
}
REPLACE(0x59D9B0, 0, DDImage_ReadFromCache, s0, s1)

void DDImage_WriteToCache(SurfacePicture* picture, const Text* path, const Text* name) {
    if (!SharedCache_IsConnected(g_sharedCache)) return;
    std::uint8_t* entry;
    {
        const LocalText kind([=](Text* t) { String_ConcatLetters(t, kKind, name); });
        entry = SharedCache_OpenWrite(g_sharedCache, path, &kind, SizeOfEntry(picture));
    }
    if (!entry) return;
    unsigned layout = picture->flags << kFlagsShift;
    if (picture->colours) layout |= kHasPalette;
    if (picture->animation) layout |= kIsAnimated;
    EntryWriter to(entry);
    to.Write(picture->width, picture->height, layout);
    if (picture->colours) {
        to.Bytes(picture->colours, kPaletteBytes);
        to.Bytes(picture->numbers, PixelsOf(picture));
    } else {
        CallVirtual<void*>(picture, &MemoryPictureTable::GetBits);
        to.Bytes(picture->bits, PixelsOf(picture) * static_cast<int>(sizeof(std::uint32_t)));
    }
    to.Write(picture->columns, picture->rows);
    to.Write(picture->isModeForced, picture->hasClearPixels, picture->isPartlyClear, picture->changesOften, picture->dropsBits, picture->wantsColours, picture->isChanged);
    SharedCache_Announce(g_sharedCache, entry);
    SharedCache_CloseWrite(g_sharedCache, entry);
    if (LastIndexOf(*path, '.') == kNotFound) return SendFilesToWatch(path, name);
    const LocalText kind([=](Text* t) { String_ConcatLetters(t, kKind, name); });
    SharedCache_SendRequest(g_sharedCache, path, &kind, path);
}
REPLACE_VOID(0x59DC90, 8, DDImage_WriteToCache, ecx, s0, s1)
}  // namespace pvzre
