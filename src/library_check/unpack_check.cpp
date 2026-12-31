// Unpacks pictures, sounds and packed definitions with our own readers (framework/misc/resource_png, _jpeg) and the libraries for the program of its own (file_libraries_own.cpp).
// tools/check_unpacking.py hands over one file after the other and compares the result with the original's.
//   in:  the last four letters of the name (".png", ".jpg", ".ogg", "iled" of .compiled), length (4 bytes), the file
//   out: two numbers (width and height, channels and rate, or zlib's answer and length) and the length, 4 bytes each, then pixels, samples or bytes; all 0 if it can not be read
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>

#include <fcntl.h>
#include <io.h>

#include "framework/misc/file_libraries.h"
#include "framework/misc/resource_files.h"

namespace pvzre {
FilePicture* ImageLib_ReadPng(const Text* path);
FilePicture* ImageLib_ReadJpeg(const Text* path);
}  // namespace pvzre
using namespace pvzre;

namespace {
using Bytes = std::vector<std::uint8_t>;
struct Unpacked { std::uint32_t first = 0, second = 0; Bytes bytes; };

class Source {
public:
    explicit Source(const Bytes& bytes) : bytes_(bytes) {}
    std::size_t Read(void* to, std::size_t count) {
        const std::size_t n = std::min(count, bytes_.size() - at_);
        if (n) std::memcpy(to, bytes_.data() + at_, n);
        at_ += n;
        return n;
    }
    bool Seek(std::int64_t distance, int origin) {
        const std::int64_t start = origin == SEEK_SET ? 0 : origin == SEEK_CUR ? static_cast<std::int64_t>(at_) : static_cast<std::int64_t>(bytes_.size());
        const std::int64_t to = start + distance;
        if (to < 0 || to > static_cast<std::int64_t>(bytes_.size())) return false;
        at_ = static_cast<std::size_t>(to);
        return true;
    }
    std::size_t Tell() const { return at_; }

private:
    const Bytes& bytes_;
    std::size_t at_ = 0;
};

int PakFileSound_Read(void* to, int size, int count, Source* file) { return size ? static_cast<int>(file->Read(to, std::size_t{1} * size * count)) / size : 0; }
int PakFileSound_SeekCallback(Source* file, std::int64_t distance, int origin) { return file->Seek(distance, origin) ? 0 : -1; }
int PakFileSound_Close(Source*) { return 0; }
int PakFileSound_Tell(Source* file) { return static_cast<int>(file->Tell()); }

Source* g_source;  // the file that every name leads to

bool Take(FilePicture* picture, Unpacked& result) {
    if (!picture) return false;
    result.first = picture->width;
    result.second = picture->height;
    const auto* const bytes = reinterpret_cast<const std::uint8_t*>(picture->bits);
    result.bytes.assign(bytes, bytes + std::size_t{4} * picture->width * picture->height);
    Library_DeleteArray(picture->bits);
    Library_Delete(picture);
    return true;
}

bool ReadOgg(Source& source, Unpacked& result) {
    constexpr int kWholeFile = -1, kPiece = 0x10000;
    OggFile sound;
    if (Ogg_OpenWith(reinterpret_cast<SoundFile*>(&source), &sound, nullptr, 0, PLACE_OF(0, PakFileSound_Read), PLACE_OF(0, PakFileSound_SeekCallback), PLACE_OF(0, PakFileSound_Close),
                     PLACE_OF(0, PakFileSound_Tell)) < 0) return false;
    const OggInfo* const info = Ogg_Info(&sound, kWholeFile);
    result.first = info->channels;
    result.second = info->rate;
    for (;;) {
        const std::size_t length = result.bytes.size();
        result.bytes.resize(length + kPiece);
        int part;
        const int read = Ogg_Read(&sound, result.bytes.data() + length, kPiece, &part);
        result.bytes.resize(length + std::max(read, 0));
        if (read <= 0) break;
    }
    Ogg_Close(&sound);
    return true;
}

// A mark, the length and what zlib packed (game/definitions/definition_files.cpp).
bool ReadDefinition(const Bytes& file, Unpacked& result) {
    constexpr std::size_t kHead = 8;
    if (file.size() < kHead) return false;
    int length;
    std::memcpy(&length, file.data() + 4, sizeof length);
    result.bytes.resize(length);
    result.first = Zlib_Uncompress(result.bytes.data(), &length, file.data() + kHead, static_cast<int>(file.size() - kHead));
    result.second = length;
    return true;
}

bool Read(void* to, std::size_t count) { return std::fread(to, 1, count, stdin) == count; }
void Write(const void* from, std::size_t count) { std::fwrite(from, 1, count, stdout); }
}  // namespace

// The archive's functions, with the one file for every name.
namespace pvzre {
PackFile* PakFileImage_Open(const char*, const char*) { return reinterpret_cast<PackFile*>(g_source); }
int PakFileImage_Close(PackFile*) { return 0; }
int PakFileImage_Read(void* to, int size, int count, PackFile* file) { return static_cast<int>(reinterpret_cast<Source*>(file)->Read(to, std::size_t{1} * size * count)) / size; }
FilePicture* ImageLib_ConstructImage(FilePicture* picture) { return picture; }
}  // namespace pvzre

int main() {
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    char kind[4];
    for (std::uint32_t length; Read(kind, sizeof kind) && Read(&length, sizeof length);) {
        Bytes file(length);
        if (!Read(file.data(), length)) return 1;
        Unpacked result;
        Source source(file);
        const std::string_view name(kind, sizeof kind);
        g_source = &source;
        alignas(Text) char noName[sizeof(Text)] = {};
        const Text& path = *reinterpret_cast<const Text*>(noName);
        const bool isRead = name == ".png" ? Take(ImageLib_ReadPng(&path), result) : name == ".jpg" ? Take(ImageLib_ReadJpeg(&path), result)
                          : name == ".ogg" ? ReadOgg(source, result) : name == "iled" && ReadDefinition(file, result);
        if (!isRead) result = {};
        const std::uint32_t head[] = {result.first, result.second, static_cast<std::uint32_t>(result.bytes.size())};
        Write(head, sizeof head);
        Write(result.bytes.data(), result.bytes.size());
        std::fflush(stdout);
    }
}
