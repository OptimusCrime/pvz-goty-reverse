#pragma once
// The reader of the game's archive: archives, their files, open files and searches (re/framework_base.md).
#include "layout.h"
#include "framework/library.h"
#include "framework/misc/text_maps.h"
#include "framework/misc/windows_calls.h"

namespace pvzre {
struct Archive { windows::Handle file, mapping; const std::uint8_t* bytes; };  // mapped into memory whole
struct PackEntry {
    Archive* archive;
    Text name;
    std::uint32_t time[2];
    int start, size;
};
static_assert(In32Bits(sizeof(PackEntry) == 0x30));
struct PackPair { Text key; PackEntry entry; };  // the key in capitals with backslashes
struct PackFile { PackEntry* entry; int place; void* disk; };  // entry 0: an ordinary file
struct PackSearch { windows::Handle handle; Text last, pattern; };  // handle -1: still in the archive
struct ArchiveNode { ArchiveNode *next, *before; Archive archive; };
struct PackInterface {
    void* table;
    void* archivesOwner; int unused[4]; ArchiveNode* archives; std::uint32_t archiveCount;
    misc::Map<PackEntry> files;
};
static_assert(In32Bits(offsetof(PackInterface, archives) == 0x18 && offsetof(PackInterface, files) == 0x20 && sizeof(PackInterface) == 0x40));

// Places in its table of functions.
namespace pack_slot { constexpr int Open = 4, Close = 8, Seek = 0xC, Tell = 0x10, Read = 0x14, ReadChar = 0x18, UnreadChar = 0x1C, AtEnd = 0x28; }

namespace misc {
constexpr std::uint8_t kSecret = 0xF7;  // every byte of an archive is turned by it
enum Origin : int { kFromStart = 0, kFromHere = 1, kFromEnd = 2 };
// Files of the disk, by the library's functions

inline PackFile* NewDiskFile(const char* path, const char* mode) {
    void* const disk = Library_OpenFile(path, mode);
    return disk ? new (Library_New(sizeof(PackFile))) PackFile{nullptr, 0, disk} : nullptr;
}
// The parts of the program find the one interface through memory shared under a name with the number of the process.
inline PackInterface* SharedInterface(windows::Handle& mapping, PackInterface**& memory) {
    if (!mapping) {
        char name[256];
        Library_PrintNumber(name, "gPakInterfaceP_%d", windows::Call<int>(windows::kProcessId));
        mapping = windows::Call<windows::Handle>(windows::kCreateMapping, windows::kNoFile, nullptr, 4, 0, 4, name);
        memory = windows::Call<PackInterface**>(windows::kMapView, mapping, 0xF001F, 0, 0, 4);
    }
    return *memory;
}
}  // namespace misc
}  // namespace pvzre
