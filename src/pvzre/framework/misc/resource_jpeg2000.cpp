// JPEG 2000 files with a library that is not delivered with the game; its functions are looked up when the first such file is read (re/framework_fonts.md).
#include <algorithm>
#include <iterator>

#include "framework/misc/resource_files.h"
#include "framework/misc/windows_calls.h"

namespace pvzre {
using namespace misc;
using namespace windows;
void ImageLib_UnloadJ2KLibrary();
namespace {
ORIGINAL(0x6A00DB, void, FreeRow, (void* block), STACK(0))
void*& g_library = *reinterpret_cast<void**>(0x731D9C);
bool& g_isFirst = *reinterpret_cast<bool*>(0x722446);
const bool& g_drawsOpaque = *reinterpret_cast<const bool*>(0x722B65);

enum Function : int { Version, Unlock, OpenOther, OpenFile, Close, Information, SizeAt, Decode, LastError, ErrorText, kFunctions };
constexpr const char* kNames[kFunctions] = {"_J2K_getVersion@0", "_J2K_Unlock@4", "_J2K_OpenCustom@8", "_J2K_OpenFile@4", "_J2K_Close@4", "_J2K_GetInfo@16", "_J2K_GetResolutionDimensions@16", "_J2K_Decode@20", "_J2K_getLastError@0", "_J2K_getErrorStr@4"};
void** const g_functions = reinterpret_cast<void**>(0x7E3ECC);
template <class Result, class... Arguments> Result Ask(Function function, Arguments... arguments) { return CallLibrary<Result>(g_functions, function * sizeof(void*), arguments...); }

// False when the library is too old or not whole.
bool FindFunctions() {
    constexpr int kOldest = 0x120000;
    for (int i = 0; i < kFunctions; ++i) g_functions[i] = Call<void*>(kFunctionOfLibrary, g_library, kNames[i]);
    for (int i = 0; i < kFunctions; ++i)
        if (!g_functions[i]) return false;
    return Ask<int>(Version) >= kOldest;
}
}  // namespace

// Slips of the original: except at the end the file stays open.
FilePicture* ImageLib_ReadJpeg2000(const Text* path) {
    constexpr std::uint32_t kReading[] = {0x636C80, 0x636CA0, 0x636CC0};  // ImageLib_J2KSeekCallback, ImageLib_J2KReadCallback, ImageLib_J2KCloseCallback
    if (!g_library) return nullptr;
    PackFile* const file = PakFileImage_Open(Letters(*path), "rb");
    if (!file) return nullptr;
    if (g_isFirst) {
        g_isFirst = false;
        if (!FindFunctions()) {
            ImageLib_UnloadJ2KLibrary();
            return nullptr;
        }
        Ask<int>(Unlock, Letters(*reinterpret_cast<const Text*>(0x7E39DC)));
    }
    void* const opened = Ask<void*>(OpenOther, file, &kReading[0]);
    if (!opened) {
        LocalText unused(Ask<const char*>(ErrorText, Ask<int>(LastError)));
        return nullptr;
    }
    int width, height, parts;
    if (Ask<int>(Information, opened, &width, &height, &parts) != 0) {
        Ask<int>(Close, opened);
        return nullptr;
    }
    Ask<int>(SizeAt, opened, 0, &width, &height);
    std::uint32_t* pixels = NewRow<std::uint32_t>(width * height);
    if (!pixels) {
        Ask<int>(Close, opened);
        return nullptr;
    }
    char how[] = "bpp=4,rl=0";
    int size = width * height * 4, rowBytes = width * 4;
    if (Ask<int>(Decode, opened, &pixels, &size, &how[0], &rowBytes) != 0) {
        Ask<int>(Close, opened);
        FreeRow(pixels);
        return nullptr;
    }
    Ask<int>(Close, opened);
    auto* const picture = ImageLib_ConstructImage(static_cast<FilePicture*>(NewBlock(sizeof(FilePicture))));
    picture->bits = pixels;
    picture->width = width;
    picture->height = height;
    if (g_drawsOpaque)
        for (int i = 0; i < width * height; ++i) picture->bits[i] |= 0xFF000000;
    PakFileImage_Close(file);
    return picture;
}
REPLACE(0x636CD0, 0, ImageLib_ReadJpeg2000, s0)
// Looked for in the current folder; the game comes without it.
void ImageLib_FindJ2KLibrary() {
    constexpr std::uint32_t kCurrentFolder = 0x6D516C, kLoadWide = 0x6D5168;
    constexpr int kLongest = 260;
    constexpr char16_t kFile[] = u"j2k-codec.dll";
    if (g_library) return;
    char16_t path[2 * kLongest]{};
    windows::Call<int>(kCurrentFolder, kLongest, path);
    char16_t* end = path;
    while (*end) ++end;
    if (end == path || end[-1] != u'\\') *end++ = u'\\';
    std::copy(std::begin(kFile), std::end(kFile), end);
    g_library = windows::Call<void*>(kLoadWide, path);
}
REPLACE_VOID(0x636B50, 0, ImageLib_FindJ2KLibrary, ecx)

void ImageLib_J2KCloseCallback(PackFile*) {}  // the reader closes it itself
REPLACE_VOID(0x636CC0, 4, ImageLib_J2KCloseCallback, s0)
}  // namespace pvzre
