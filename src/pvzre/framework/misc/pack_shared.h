#pragma once
// The reader of the game's archive: archives, their files, open files and searches (re/framework_base.md).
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
static_assert(sizeof(PackEntry) == 0x30);
struct PackPair { Text key; PackEntry entry; };  // the key in capitals with backslashes
struct PackFile { PackEntry* entry; int place; void* disk; };  // entry 0: an ordinary file
struct PackSearch { windows::Handle handle; Text last, pattern; };  // handle -1: still in the archive
struct ArchiveNode { ArchiveNode *next, *before; Archive archive; };
struct PackInterface {
    void* table;
    void* archivesOwner; int unused[4]; ArchiveNode* archives; std::uint32_t archiveCount;
    misc::Map<PackEntry> files;
};
static_assert(offsetof(PackInterface, archives) == 0x18 && offsetof(PackInterface, files) == 0x20 && sizeof(PackInterface) == 0x40);

// Places in its table of functions.
namespace pack_slot { constexpr int Open = 4, Close = 8, Seek = 0xC, Tell = 0x10, Read = 0x14, ReadChar = 0x18, UnreadChar = 0x1C, AtEnd = 0x28; }

namespace misc {
constexpr std::uint8_t kSecret = 0xF7;  // every byte of an archive is turned by it
enum Origin : int { kFromStart = 0, kFromHere = 1, kFromEnd = 2 };
// Files of the disk, by the library's functions
ORIGINAL(0x6A0FA1, void*, Disk_Open, (const char* path, const char* mode), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Disk_Close, (void* file), STACK(0))
ORIGINAL(0x6A1671, int, Disk_Seek, (void* file, int distance, int origin), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A1893, int, Disk_Tell, (void* file), STACK(0))
ORIGINAL(0x6A134B, int, Disk_Read, (void* room, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A58FC, int, Disk_ReadChar, (void* file), STACK(0))
ORIGINAL(0x6A553C, int, Disk_UnreadChar, (int letter, void* file), STACK(1) STACK(0))
ORIGINAL(0x6A5047, char*, Disk_ReadLine, (char* room, int letters, void* file), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A4B8F, int, Disk_AtEnd, (void* file), STACK(0))
ORIGINAL(0x6A154C, int, Library_PrintNumber, (char* room, const char* pattern, int number), STACK(2) STACK(1) STACK(0))

inline PackFile* NewDiskFile(const char* path, const char* mode) {
    void* const disk = Disk_Open(path, mode);
    return disk ? new (NewBlock(sizeof(PackFile))) PackFile{nullptr, 0, disk} : nullptr;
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
