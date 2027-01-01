#pragma once
// Buffers of bytes and letters read from files.
#include "layout.h"
#include <cstddef>
#include <cstdint>

namespace pvzre {
namespace misc {
// A growing row of the library.
template <class T> struct Row {
    void* owner; int unused[2]; T* first; T* behind; T* room;
    int Count() const { return static_cast<int>(behind - first); }
};
using Bytes = Row<std::uint8_t>;

// A letter of UTF-8 put together byte by byte.
struct Utf8Letter {
    int code = 0, more = 0, bytes = 1;  // more: how many are still missing
    int first[2] = {};                  // the first two bytes: they show whether a shorter form would have done
    // The ones at the start of the first byte say how many there are; more than five are not known.
    bool Start(int byte) {
        constexpr int kMasks[] = {0xC0, 0xE0, 0xF0, 0xF8, 0xFC};
        code = first[0] = byte;
        if (!(byte & 0x80)) return true;
        if ((byte & 0xC0) != 0xC0) return false;
        for (const int mask : kMasks) {
            if ((mask & byte) == (mask << 1 & mask)) {
                code = byte & ~mask;
                bytes = more + 1;
                return true;
            }
            ++more;
        }
        return false;
    }
    bool Add(int byte) {
        if ((byte & 0xC0) != 0x80) return false;
        if (bytes - 1 == more) first[1] = byte;
        code = code << 6 | (byte & 0x3F);
        --more;
        return true;
    }
    // No longer form than needed, no half of a pair, none of the two numbers that are no letters.
    bool IsGood() const {
        if (bytes == 1) return true;
        if (bytes == 2 && !(first[0] & 0x3E)) return false;
        const int low = 0x3F >> (bytes - 2);
        if (bytes > 2 && !(first[0] & low) && !(first[1] & 0x3F & ~low)) return false;
        return !(code >= 0xD800 && code <= 0xDFFF) && !(code >= 0xFFFE && code <= 0xFFFF);
    }
};
}  // namespace misc

// Letters out of a file or a text, one by one.
struct PackFile;
enum class Encoding : int { Ascii, Utf8, Utf16, Utf16Little, Utf16Big };
enum class LetterResult : int { Good = 0, Wrong = 1, Failed = 2, End = 3 };
struct EncodingParser {
    void* table;
    PackFile* file;
    misc::Row<char16_t> ahead;   // the next letter is the last one of them
    void* read;                  // the function for this kind of file
    bool encodingGiven, atStart, bytesTurned;
};
static_assert(In32Bits(offsetof(EncodingParser, read) == 0x20 && offsetof(EncodingParser, bytesTurned) == 0x26));

struct Buffer {
    void* table;
    misc::Bytes bytes;
    int bits, readAt, writeAt;  // used so far, and the two places, all in bits
};
static_assert(In32Bits(offsetof(Buffer, bits) == 0x1C && sizeof(Buffer) == 0x28));
}  // namespace pvzre
