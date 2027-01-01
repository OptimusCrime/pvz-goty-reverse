// A row of bytes that is written and read bit by bit: saved levels, players, recordings, lists (re/framework_base.md).
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/file_shared.h"

namespace pvzre {
using namespace misc;
namespace {
constexpr int kByteOrderMark = 0xFEFF;
inline void Bytes_Construct(Bytes* bytes) { return Same<void>(containers::ByteVector_Construct, bytes); }
inline void Bytes_Free(Bytes* bytes) { return Same<void>(containers::ByteVector_Free, bytes); }
inline void Bytes_Clear(Bytes* bytes) { return Same<void>(containers::ByteVector_Clear, bytes); }
inline void Bytes_Add(Bytes* bytes, const std::uint8_t* value) { return Same<void>(containers::ByteVector_AddLast, bytes, value); }
inline void Bytes_InsertRange(Bytes* bytes, void* owner, std::uint8_t* at, const void* from, const void* to, int /*kind*/) { pvzre::containers::ByteVector_InsertRange(reinterpret_cast<containers::ByteVector*>(bytes), containers::PlaceAt<containers::BytePlace>(owner, at), reinterpret_cast<const containers::Byte*>(from), reinterpret_cast<const containers::Byte*>(to)); }
constexpr GamePlace<void> g_bufferTable{0x701F7C};

void NoteLength(Buffer* buffer) { if (buffer->writeAt > buffer->bits) buffer->bits = buffer->writeAt; }
}  // namespace
void Buffer_WriteByte(Buffer* buffer, std::uint8_t value);
void Buffer_WriteBytes(Buffer* buffer, const std::uint8_t* from, int count);
std::uint8_t Buffer_ReadByte(Buffer* buffer);
void Buffer_WriteShort(Buffer* buffer, std::int16_t value);
std::int16_t Buffer_ReadShort(Buffer* buffer);

Buffer* Buffer_Construct(Buffer* buffer) {
    buffer->table = g_bufferTable;
    Bytes_Construct(&buffer->bytes);
    buffer->bits = buffer->readAt = buffer->writeAt = 0;
    return buffer;
}
REPLACE(0x63C200, 0, Buffer_Construct, ecx)
void Buffer_Destruct(Buffer* buffer) {
    buffer->table = g_bufferTable;
    Bytes_Free(&buffer->bytes);
    Library_Delete(buffer->bytes.owner);
}
REPLACE_VOID(0x63C260, 0, Buffer_Destruct, ecx)
Buffer* Buffer_Delete(Buffer* buffer, int flags) {
    Buffer_Destruct(buffer);
    if (flags & 1) Library_Delete(buffer);
    return buffer;
}
REPLACE(0x616C40, 4, Buffer_Delete, ecx, s0)

void Buffer_SeekFront(Buffer* buffer) { buffer->readAt = 0; }
REPLACE_VOID(0x63C3E0, 0, Buffer_SeekFront, ecx)
void Buffer_Clear(Buffer* buffer) {
    buffer->readAt = buffer->writeAt = buffer->bits = 0;
    buffer->bytes.behind = buffer->bytes.first;
}
REPLACE_VOID(0x63C400, 0, Buffer_Clear, ecx)

// Lowest bit first, from any bit on.
void Buffer_WriteByte(Buffer* buffer, std::uint8_t value) {
    const int bit = buffer->writeAt % 8;
    if (bit == 0) Bytes_Add(&buffer->bytes, &value);
    else {
        buffer->bytes.first[buffer->writeAt / 8] |= static_cast<std::uint8_t>(value << bit);
        const auto rest = static_cast<std::uint8_t>(value >> (8 - bit));
        Bytes_Add(&buffer->bytes, &rest);
    }
    buffer->writeAt += 8;
    NoteLength(buffer);
}
REPLACE_VOID(0x63C480, 4, Buffer_WriteByte, ecx, s0)
void Buffer_WriteBits(Buffer* buffer, std::uint32_t value, int count) {
    for (int i = 0; i < count; ++i) {
        if (buffer->writeAt % 8 == 0) {
            constexpr std::uint8_t kNothing = 0;
            Bytes_Add(&buffer->bytes, &kNothing);
        }
        if (value & 1u << (i & 31)) buffer->bytes.first[buffer->writeAt / 8] |= static_cast<std::uint8_t>(1 << buffer->writeAt % 8);
        ++buffer->writeAt;
    }
    NoteLength(buffer);
}
REPLACE_VOID(0x63C5B0, 8, Buffer_WriteBits, ecx, s0, s1)
void Buffer_WriteBoolean(Buffer* buffer, bool value) { Buffer_WriteByte(buffer, value); }
REPLACE_VOID(0x63C6B0, 4, Buffer_WriteBoolean, ecx, s0)
void Buffer_WriteShort(Buffer* buffer, std::int16_t value) {
    Buffer_WriteByte(buffer, static_cast<std::uint8_t>(value));
    Buffer_WriteByte(buffer, static_cast<std::uint8_t>(value >> 8));
}
REPLACE_VOID(0x63C6D0, 4, Buffer_WriteShort, ecx, s0)
void Buffer_WriteLong(Buffer* buffer, std::uint32_t value) {
    for (int shift = 0; shift < 32; shift += 8) Buffer_WriteByte(buffer, static_cast<std::uint8_t>(value >> shift));
}
REPLACE_VOID(0x63C700, 4, Buffer_WriteLong, ecx, s0)
void Buffer_WriteString(Buffer* buffer, const Text* text) {
    Buffer_WriteShort(buffer, static_cast<std::int16_t>(Length(*text)));
    for (int i = 0; i < Length(*text); ++i) Buffer_WriteByte(buffer, static_cast<std::uint8_t>(Letters(*text)[i]));
}
REPLACE_VOID(0x63C750, 4, Buffer_WriteString, ecx, s0)
void Buffer_WriteLine(Buffer* buffer, const Text* text) {
    LocalText line([&](Text* t) { String_Concat(t, text, "\r\n"); });
    Buffer_WriteBytes(buffer, reinterpret_cast<const std::uint8_t*>(Letters(line)), Length(*text) + 2);
}
REPLACE_VOID(0x63C7B0, 4, Buffer_WriteLine, ecx, s0)
void Buffer_WriteBytes(Buffer* buffer, const std::uint8_t* from, int count) {
    for (int i = 0; i < count; ++i) Buffer_WriteByte(buffer, from[i]);
}
REPLACE_VOID(0x63C840, 8, Buffer_WriteBytes, ecx, s0, s1)

// The place for reading stays where it was.
void Buffer_SetData(Buffer* buffer, const std::uint8_t* from, int count) {
    Bytes_Clear(&buffer->bytes);
    constexpr int kAnyKind = 0;  // the library's mark for the kind of iterator; nobody reads it
    Bytes_InsertRange(&buffer->bytes, &buffer->bytes, buffer->bytes.first, from, from + count, kAnyKind);
    buffer->bits = buffer->bytes.Count() * 8;
}
REPLACE_VOID(0x63C880, 8, Buffer_SetData, ecx, s0, s1)

// Behind the end everything is 0 and the place stays.
std::uint8_t Buffer_ReadByte(Buffer* buffer) {
    if ((buffer->readAt + 7) / 8 >= buffer->bytes.Count()) return 0;
    const int bit = buffer->readAt % 8, at = buffer->readAt / 8;
    const std::uint8_t* bytes = buffer->bytes.first;
    buffer->readAt += 8;
    return bit == 0 ? bytes[at] : static_cast<std::uint8_t>(bytes[at] >> bit | bytes[at + 1] << (8 - bit));
}
REPLACE(0x63C900, 0, Buffer_ReadByte, ecx)
int Buffer_ReadBits(Buffer* buffer, int count, bool isSigned) {
    const int length = buffer->bytes.Count();
    std::uint32_t value = 0;
    bool last = false;
    for (int i = 0; i < count; ++i) {
        const int at = buffer->readAt / 8;
        if (at >= length) break;
        last = buffer->bytes.first[at] & 1 << buffer->readAt % 8;
        if (last) value |= 1u << (i & 31);
        ++buffer->readAt;
    }
    if (isSigned && last)
        for (int i = count; i < 32; ++i) value |= 1u << (i & 31);
    return static_cast<int>(value);
}
REPLACE(0x63CA80, 8, Buffer_ReadBits, ecx, s0, s1)
bool Buffer_ReadBoolean(Buffer* buffer) { return Buffer_ReadByte(buffer) != 0; }
REPLACE(0x63CBB0, 0, Buffer_ReadBoolean, ecx)
std::int16_t Buffer_ReadShort(Buffer* buffer) {
    const int low = Buffer_ReadByte(buffer);
    return static_cast<std::int16_t>(low | Buffer_ReadByte(buffer) << 8);
}
REPLACE(0x63CBD0, 0, Buffer_ReadShort, ecx)
int Buffer_ReadLong(Buffer* buffer) {
    std::uint32_t value = 0;
    for (int shift = 0; shift < 32; shift += 8) value |= static_cast<std::uint32_t>(Buffer_ReadByte(buffer)) << shift;
    return static_cast<int>(value);
}
REPLACE(0x63CC10, 0, Buffer_ReadLong, ecx)
Text* Buffer_ReadString(Buffer* buffer, Text* result) {
    LocalText made;
    const int length = Buffer_ReadShort(buffer);
    for (int i = 0; i < length; ++i) String_AddChar(&made, static_cast<char>(Buffer_ReadByte(buffer)));
    return String_Copy(result, &made);
}
REPLACE(0x63CC70, 4, Buffer_ReadString, ecx, s0)
Text* Buffer_ReadLine(Buffer* buffer, Text* result) {
    LocalText made;
    for (;;) {
        const auto letter = static_cast<char>(Buffer_ReadByte(buffer));
        if (letter == 0 || letter == '\n') break;
        if (letter != '\r') String_AddChar(&made, letter);
    }
    return String_Copy(result, &made);
}
REPLACE(0x63CD30, 4, Buffer_ReadLine, ecx, s0)
void Buffer_ReadBytes(Buffer* buffer, std::uint8_t* to, int count) {
    for (int i = 0; i < count; ++i) to[i] = Buffer_ReadByte(buffer);
}
REPLACE_VOID(0x63CDF0, 8, Buffer_ReadBytes, ecx, s0, s1)

std::uint8_t* Buffer_GetData(Buffer* buffer) { return buffer->bytes.Count() == 0 ? nullptr : buffer->bytes.first; }
REPLACE(0x63CE30, 0, Buffer_GetData, ecx)
int Buffer_GetLength(Buffer* buffer) { return (buffer->bits + 7) / 8; }
REPLACE(0x63CE80, 0, Buffer_GetLength, ecx)
bool Buffer_AtEnd(Buffer* buffer) { return buffer->readAt >= buffer->bits; }
REPLACE(0x63CEA0, 0, Buffer_AtEnd, ecx)

// One letter of UTF-8: the number of bytes it takes, 0 for one that is wrong.
int Buffer_DecodeUtf8Char(const std::uint8_t** from, int left, char16_t* letter) {
    if (left == 0) return 0;
    const std::uint8_t* at = *from;
    Utf8Letter reader;
    if (!reader.Start(*at++)) return 0;
    while (reader.more > 0 && at - *from < left)
        if (!reader.Add(*at++)) return 0;
    if (reader.more > 0 || !reader.IsGood()) return 0;
    const int bytes = static_cast<int>(at - *from);
    *letter = static_cast<char16_t>(reader.code);
    *from = at;
    return bytes;
}
REPLACE(0x63BF50, 0, Buffer_DecodeUtf8Char, s0, s1, s2)

WideText* Buffer_ToWideString(Buffer* buffer, WideText* result) {
    const std::uint8_t* at = Buffer_GetData(buffer);
    int left = Buffer_GetLength(buffer);
    bool first = true;
    LocalWideText made;
    WideString_Reserve(&made, left);
    while (left > 0) {
        char16_t letter;
        const int bytes = Buffer_DecodeUtf8Char(&at, left, &letter);
        if (bytes == 0) break;
        left -= bytes;
        const bool mark = first && letter == kByteOrderMark;
        first = false;
        if (!mark) WideString_AppendRepeated(&made, 1, letter);
    }
    return CopyWide(result, made);
}
REPLACE(0x63C2A0, 4, Buffer_ToWideString, ecx, s0)
}  // namespace pvzre
