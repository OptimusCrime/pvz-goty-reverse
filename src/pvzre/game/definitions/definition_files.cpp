// Compiled files: found, read whole, unpacked and checked. A number over all tables of fields tells whether file and program are of the same version (re/file_formats.md, "Compiled files").
#include "game/definitions/definition_shared.h"
#include "game/effects/particle_shared.h"

namespace pvzre {
namespace definitions {
ORIGINAL(0x637A60, std::uint32_t, Zlib_Crc32, (std::uint32_t before, const void* bytes, std::uint32_t size), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x637C10, int, Zlib_Uncompress, (void* to, int* size, const void* from, int packedSize), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x447F20, void*, Pak_Interface, (), REG(eax, 0))
ORIGINAL(0x447F90, struct PackedFile*, Pak_FileOpen, (const char* path), REG(eax, 0))
ORIGINAL(0x6A1671, int, Crt_fseek, (void* file, int to, int from), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A1893, int, Crt_ftell, (void* file), STACK(0))
ORIGINAL(0x6A134B, int, Crt_fread, (void* to, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Crt_fclose, (void* file), STACK(0))
ORIGINAL(0x6A1EC4, void, Crt_exit, (int code), STACK(0))
ORIGINAL(0x421E90, Text*, String_Concat, (Text* result, const Text* first, const char* second), STACK(1) REG(esi, 0) REG(edi, 2))
ORIGINAL(0x4498A0, Text*, String_ConcatBehind, (Text* result, const char* first, const Text* second), STACK(2) REG(esi, 0) REG(edi, 1))
ORIGINAL(0x607010, Text*, Text_FormatWord, (Text* result, const char* pattern, const char* word), STACK(2) STACK(1) STACK(0))

struct PackedFile { void* archive; int place; void* own; };  // own: a file beside the archive
namespace {
constexpr std::uint32_t kPackedMark = 0xDEADFED4;
constexpr std::uint32_t kPackedHead = 8;  // the mark and the size once unpacked
struct PackedHead { std::uint32_t mark; int size; char bytes[1]; };
// What the archive offers for its files; places in its table.
enum ArchiveCall { kArchiveClose = 0x8, kArchiveSeek = 0xC, kArchiveTell = 0x10, kArchiveRead = 0x14 };
constexpr int kFromStart = 0, kFromEnd = 2;

inline void* Archive() { return **reinterpret_cast<void***>(0x731C44); }
// A file, in the archive or beside it.
class OpenFile {
public:
    explicit OpenFile(const char* path) : file(Pak_FileOpen(path)) {}
    ~OpenFile() {
        if (!file) return;
        if (Pak_Interface()) {
            CallVirtual<int>(Archive(), kArchiveClose, file);
            return;
        }
        Crt_fclose(file->own);
        Crt_Delete(file);
    }
    OpenFile(const OpenFile&) = delete;
    explicit operator bool() const { return file != nullptr; }
    void Seek(int to, int from) { Pak_Interface() ? CallVirtual<int>(Archive(), kArchiveSeek, file, to, from) : Crt_fseek(file->own, to, from); }
    int Tell() { return Pak_Interface() ? CallVirtual<int>(Archive(), kArchiveTell, file) : Crt_ftell(file->own); }
    int Read(void* to, int size) { return Pak_Interface() ? CallVirtual<int>(Archive(), kArchiveRead, to, 1, size, file) : Crt_fread(to, 1, size, file->own); }

private:
    PackedFile* const file;
};
// A block of the program's memory.
class Block {
public:
    explicit Block(char* at = nullptr) : at(at) {}
    ~Block() { Free(); }
    Block(const Block&) = delete;
    void Free() { if (at) Crt_Free(at); at = nullptr; }
    char* at;
};
}  // namespace

// The names of a choice, each with its number.
std::uint32_t Compiled_ChecksumTable(const NamedNumber* table, std::uint32_t sum) {
    for (; table->name; ++table) {
        sum = Zlib_Crc32(sum, table->name, static_cast<std::uint32_t>(std::strlen(table->name)));
        sum = Zlib_Crc32(sum, &table->number, sizeof table->number);
    }
    return sum;
}
REPLACE(0x448940, 0, Compiled_ChecksumTable, eax, ecx)

// Each layout counts once, however often it is used.
std::uint32_t Compiled_Checksum(std::uint32_t sum, const RecordLayout* layout, EffectList* seen) {
    const std::uint32_t mark = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(layout));
    for (const EffectLink* link = seen->first; link; link = link->next) if (link->id == mark) return sum;
    effects::List_AddLast(seen, &mark);
    sum = Zlib_Crc32(sum, &layout->size, sizeof layout->size);
    EachField(*layout, [&](const FieldLayout& field) {
        sum = Zlib_Crc32(sum, &field.type, sizeof field.type);
        sum = Zlib_Crc32(sum, &field.offset, sizeof field.offset);
        if (field.type == FieldType::Choice || field.type == FieldType::Flags) sum = Compiled_ChecksumTable(static_cast<const NamedNumber*>(field.more), sum);
        else if (field.type == FieldType::List) sum = Compiled_Checksum(sum, static_cast<const RecordLayout*>(field.more), seen);
    });
    return sum;
}
REPLACE(0x448990, 0, Compiled_Checksum, s0, s1, s2)

std::uint32_t Compiled_ChecksumOfKind(const RecordLayout* layout) {
    EffectList seen{};
    const std::uint32_t sum = Compiled_Checksum(Zlib_Crc32(0, nullptr, 0) + 1, layout, &seen);
    effects::ClearList(seen);
    return sum;
}
REPLACE(0x448A40, 0, Compiled_ChecksumOfKind, s0)

// Whether all of it came out is not asked here: what is missing stays 0.
char* Compiled_Inflate(const PackedHead* packed, int packedSize, int* size) {
    if (packed->mark != kPackedMark) return nullptr;
    char* const bytes = static_cast<char*>(NewArray(packed->size));
    std::memset(bytes, 0, packed->size);
    int unpacked = packed->size;
    Zlib_Uncompress(bytes, &unpacked, packed->bytes, packedSize - static_cast<int>(kPackedHead));
    *size = packed->size;
    return bytes;
}
REPLACE(0x448AB0, 0, Compiled_Inflate, esi, s0, s1)

// False for anything that is not exactly what the layout asks for.
bool Compiled_ReadFile(const Text* path, const RecordLayout* layout, char* record) {
    Block packed;
    int packedSize;
    {
        OpenFile file(CharactersOf(*path));
        if (!file) return false;
        file.Seek(0, kFromEnd);
        packedSize = file.Tell();
        file.Seek(0, kFromStart);
        packed.at = static_cast<char*>(NewArray(packedSize));
        std::memset(packed.at, 0, packedSize);
        if (file.Read(packed.at, packedSize) != packedSize) packedSize = -1;
    }
    if (packedSize < 0) return false;
    int size = 0;
    Block bytes(static_cast<std::uint32_t>(packedSize) < kPackedHead ? nullptr : Compiled_Inflate(reinterpret_cast<const PackedHead*>(packed.at), packedSize, &size));
    packed.Free();
    if (!bytes.at) return false;
    const std::uint32_t expected = Compiled_ChecksumOfKind(layout);
    if (static_cast<std::uint32_t>(size) < layout->size + sizeof expected) return false;
    std::uint32_t sum;
    std::memcpy(&sum, bytes.at, sizeof sum);
    if (sum != expected) return false;
    Stream stream = bytes.at + sizeof sum;
    std::memcpy(record, stream, layout->size);
    stream += layout->size;
    return Compiled_ReadFields(&stream, layout, record) && stream == bytes.at + size;
}
REPLACE(0x448B10, 0, Compiled_ReadFile, eax, s0, s1)

Text* Compiled_FileName(Text* result, const Text* name) {
    OwnText path;
    String_ConcatBehind(&path, "compiled\\", name);
    return String_Concat(result, &path, ".compiled");
}
REPLACE(0x448D20, 0, Compiled_FileName, ebx, s0)

// Without the file the game can not go on: it says so and ends.
bool Definition_Load(const Text* name, const RecordLayout* layout, void* record) {
    OwnText path;
    Compiled_FileName(&path, name);
    if (Compiled_ReadFile(&path, layout, static_cast<char*>(record))) return true;
    {
        OwnText words;
        Text_FormatWord(&words, reinterpret_cast<const char*>(0x6EE650), CharactersOf(path));
        App_ErrorBox(CharactersOf(words), reinterpret_cast<const char*>(0x6EE648));
    }
    Crt_exit(0);
    return false;
}
REPLACE(0x448DA0, 0, Definition_Load, s0, s1, s2)

// Everything that reading has allocated. Texts and lists of nothing were never allocated.
void Definition_Free(const RecordLayout* layout, char* record) {
    EachField(*layout, [&](const FieldLayout& field) {
        void*& at = *reinterpret_cast<void**>(record + field.offset);
        const int count = reinterpret_cast<const RecordList*>(&at)->count;
        switch (field.type) {
            case FieldType::Text: if (*static_cast<const char*>(at)) Crt_Free(at); break;
            case FieldType::List: {
                const RecordLayout& part = *static_cast<const RecordLayout*>(field.more);
                for (int i = 0; i < count; ++i) Definition_Free(&part, static_cast<char*>(at) + part.size * i);
                Crt_Free(at);
                break;
            }
            case FieldType::Curve: if (count != 0) Crt_Free(at); break;
            default: return;
        }
        at = nullptr;
    });
}
REPLACE_VOID(0x448FF0, 0, Definition_Free, s0, s1)
}  // namespace definitions
}  // namespace pvzre
