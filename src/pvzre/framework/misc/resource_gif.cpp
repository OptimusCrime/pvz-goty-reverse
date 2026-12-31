// The first picture of a GIF file (re/resources.md).
#include "framework/library.h"
#include "framework/misc/resource_files.h"

namespace pvzre {
using namespace misc;
int ImageLib_ReadGifBlock(PackFile* file, std::uint8_t* to) {
    std::uint8_t length = 0;
    PakFileImage_Read(&length, 1, 1, file);
    PakFileImage_Read(to, 1, length, file);
    return length;
}
REPLACE(0x632550, 0, ImageLib_ReadGifBlock, s0, s1)
namespace {
constexpr int kNone = -1;
constexpr std::uint8_t kOwnColors = 0x80, kInterlaced = 0x40;
template <class T> void Read(PackFile* file, T& value) { PakFileImage_Read(&value, sizeof value, 1, file); }

struct Colors { std::uint8_t* bytes = nullptr; int count = 0; };  // three bytes each
int CountOfColors(std::uint8_t flags) { return 1 << ((flags & 7) + 1); }
void Spread(const std::uint8_t* from, std::uint32_t* to, int count) {
    for (int i = 0; i < count; ++i, from += 3) to[i] = 0xFF000000 | from[0] << 16 | from[1] << 8 | from[2];
}

// Blocks before the picture: which colour is clear, remarks, how often it is repeated.
void SkipExtension(PackFile* file, int& clearColor) {
    enum Kind : std::uint8_t { kControl = 0xF9, kRemark = 0xFE, kProgram = 0xFF };
    std::uint8_t kind;
    Read(file, kind);
    std::uint8_t block[0x688];
    if (kind == kControl) {
        while (ImageLib_ReadGifBlock(file, block) > 0) {}
        if (block[0] & 1) clearColor = block[3];
    } else if (kind == kRemark) {
        char* remark = nullptr;  // read into a room for the first part only, and thrown away
        for (int length; (length = ImageLib_ReadGifBlock(file, block)) > 0;) {
            if (!remark) {
                remark = NewRow<char>(length + 1);
                remark[0] = 0;
            }
            block[length] = 0;
            char* end = remark;
            while (*end) ++end;
            for (int i = 0; (end[i] = static_cast<char>(block[i])) != 0;) ++i;
        }
        if (remark) Library_Delete(remark);
    } else if (kind == kProgram) {
        ImageLib_ReadGifBlock(file, block);
        while (ImageLib_ReadGifBlock(file, block) > 0) {}
    } else {
        while (ImageLib_ReadGifBlock(file, block) > 0) {}
    }
}

// Numbers of 3 to 12 bits, each for a row of colours: a colour or an earlier row and one more colour.
class Unpacker {
    static constexpr int kMost = 0x1000;
    PackFile* file;
    std::uint8_t* const block = NewRow<std::uint8_t>(0x100);
    std::int16_t* const before = NewRow<std::int16_t>(kMost);
    std::uint8_t* const last = NewRow<std::uint8_t>(kMost);
    std::uint8_t* const waiting = NewRow<std::uint8_t>(kMost + 1);
    std::uint8_t* top = waiting;       // colours still to be given out, the next one last
    const std::uint8_t* from = nullptr;
    int left = 0;                      // of the block
    int bits = 0, bitCount = 0;
    std::uint8_t firstBits;
    int clear, end, next, size, mask, previous = kNone;
    std::uint8_t first = 0;            // colour of the row before

    void StartAgain() {
        size = firstBits + 1;
        mask = (1 << size) - 1;
        next = clear + 2;
        previous = kNone;
    }
    bool FillBits() {
        while (bitCount < size) {
            if (left == 0) {
                PakFileImage_Tell(file);
                left = ImageLib_ReadGifBlock(file, block);
                if (left <= 0) return false;
                from = block;
            }
            bits += *from++ << bitCount;
            bitCount += 8;
            --left;
        }
        return true;
    }
    bool Unpack() {
        while (top == waiting) {
            if (!FillBits()) return false;
            int number = bits & mask;
            bits >>= size;
            bitCount -= size;
            if (number > next || number == end) return false;
            if (number == clear) {
                StartAgain();
                continue;
            }
            if (previous == kNone) {
                *top++ = last[number];
                previous = number;
                first = static_cast<std::uint8_t>(number);
                continue;
            }
            const int whole = number;
            if (number >= next) {
                *top++ = first;
                number = previous;
            }
            while (number >= clear) {
                *top++ = last[number];
                number = before[number];
            }
            first = last[number];
            if (next >= kMost) return false;
            *top++ = first;
            before[next] = static_cast<std::int16_t>(previous);
            last[next] = first;
            ++next;
            if (!(next & mask) && next < kMost) {
                ++size;
                mask += next;
            }
            previous = whole;
        }
        return true;
    }
public:
    explicit Unpacker(PackFile* f) : file(f) {
        Read(file, firstBits);
        clear = 1 << firstBits;
        end = clear + 1;
        StartAgain();
        for (int i = 0; i < clear; ++i) {
            before[i] = 0;
            last[i] = static_cast<std::uint8_t>(i);
        }
    }
    Unpacker(const Unpacker&) = delete; Unpacker& operator=(const Unpacker&) = delete;
    ~Unpacker() {
        Library_Delete(waiting);
        Library_Delete(last);
        Library_Delete(before);
        Library_Delete(block);
    }
    // The next colour, or none.
    int Next() { return Unpack() ? *--top : kNone; }
};

// The order of the lines: one after the other, or every eighth, the ones between, and so on.
struct Lines {
    bool interlaced;
    int height, line = 0, round = 0;
    void Next() {
        constexpr int kSteps[] = {8, 8, 4, 2}, kStarts[] = {4, 2, 1};
        if (!interlaced) {
            ++line;
            return;
        }
        line += kSteps[round];
        if (round < 3 && line >= height) line = kStarts[round++];
    }
};

FilePicture* ReadPicture(PackFile* file, Colors& shared, int clearColor) {
    std::uint16_t left, top;
    std::int16_t width, height;
    std::uint8_t flags;
    Read(file, left); Read(file, top); Read(file, width); Read(file, height); Read(file, flags);
    const bool own = flags & kOwnColors;
    const int count = own ? CountOfColors(flags) : shared.count;
    auto* const colors = NewRow<std::uint32_t>(count);
    if (width == 0 || height == 0) return nullptr;
    if (own) {
        auto* const bytes = NewRow<std::uint8_t>(count * 3);
        PakFileImage_Tell(file);
        PakFileImage_Read(bytes, 1, count * 3, file);
        Spread(bytes, colors, count);
        Library_Delete(bytes);
    } else Spread(shared.bytes, colors, count);
    if (shared.bytes) {
        Library_DeleteArray(shared.bytes);
        shared.bytes = nullptr;
    }
    std::uint32_t* bits;
    {
        Unpacker unpacker(file);
        bits = NewRow<std::uint32_t>(width * height);
        Lines lines{(flags & kInterlaced) != 0, height};
        for (int y = 0; y < height; ++y, lines.Next()) {
            std::uint32_t* to = bits + width * lines.line;
            int x = 0;
            for (; x < width; ++x) {
                const int color = unpacker.Next();
                if (color == kNone) break;
                *to++ = color == clearColor ? 0 : colors[color];
            }
            if (x < width) break;
        }
    }
    Library_Delete(colors);
    auto* const picture = ImageLib_ConstructImage(static_cast<FilePicture*>(Library_New(sizeof(FilePicture))));
    picture->width = width;
    picture->height = height;
    picture->bits = bits;
    PakFileImage_Close(file);
    return picture;
}
}  // namespace

FilePicture* ImageLib_ReadGif(const Text* path) {
    enum Mark : std::uint8_t { kExtension = 0x21, kPicture = 0x2C, kEnd = 0x3B };
    PackFile* const file = PakFileImage_Open(Letters(*path), "rb");
    if (!file) return nullptr;
    char kind[8];
    PakFileImage_Read(kind, 1, 6, file);
    const auto is = [&kind](const char* name) { for (int i = 0; name[i]; ++i) if (kind[i] != name[i]) return false; return true; };
    if (!is("GIF87") && !is("GIF89")) return nullptr;  // slip of the original: the file stays open
    std::uint16_t width, height;
    std::uint8_t flags, background, mark;
    Read(file, width); Read(file, height); Read(file, flags); Read(file, background); Read(file, mark);
    Colors shared;
    if (flags & kOwnColors) {
        shared.count = CountOfColors(flags);
        shared.bytes = NewRow<std::uint8_t>(shared.count * 3);
        PakFileImage_Read(shared.bytes, 1, shared.count * 3, file);
    }
    int clearColor = kNone;
    while (PakFileImage_Read(&mark, 1, 1, file) != 0 && mark != kEnd) {
        if (mark == kExtension) SkipExtension(file, clearColor);
        else if (mark == kPicture) return ReadPicture(file, shared, clearColor);
    }
    PakFileImage_Close(file);
    return nullptr;
}
REPLACE(0x632590, 0, ImageLib_ReadGif, s0)
}  // namespace pvzre
