// Files for the rest of the framework: from the archive if there is one, else from the disk. The original has these functions once per part that reads files.
#include "framework/misc/pack_shared.h"

namespace pvzre {
using namespace misc;
namespace {
enum class Part { Program, Xml, Sound, Picture };
template <Part> struct Shared { static windows::Handle& Mapping(); static PackInterface**& Memory(); };
template <std::uint32_t mapping, std::uint32_t memory> struct SharedAt {
    static PackInterface* Get() { return SharedInterface(*reinterpret_cast<windows::Handle*>(mapping), *reinterpret_cast<PackInterface***>(memory)); }
};
template <> struct Shared<Part::Program> : SharedAt<0x731CD4, 0x731CD8> {};
template <> struct Shared<Part::Xml> : SharedAt<0x731D00, 0x731D04> {};
template <> struct Shared<Part::Sound> : SharedAt<0x731D7C, 0x731D80> {};
template <> struct Shared<Part::Picture> : SharedAt<0x731D94, 0x731D98> {};

template <Part part> PackFile* Open(const char* path, const char* mode) {
    if (PackInterface* archives = Shared<part>::Get()) return CallVirtual<PackFile*>(archives, pack_slot::Open, path, mode);
    return NewDiskFile(path, mode);
}
template <Part part> int Close(PackFile* file) {
    if (PackInterface* archives = Shared<part>::Get()) return CallVirtual<int>(archives, pack_slot::Close, file);
    const int result = Disk_Close(file->disk);
    FreeBlock(file);
    return result;
}
template <Part part> int Seek(PackFile* file, int distance, int origin) {
    if (PackInterface* archives = Shared<part>::Get()) return CallVirtual<int>(archives, pack_slot::Seek, file, distance, origin);
    return Disk_Seek(file->disk, distance, origin);
}
template <Part part> int Tell(PackFile* file) {
    if (PackInterface* archives = Shared<part>::Get()) return CallVirtual<int>(archives, pack_slot::Tell, file);
    return Disk_Tell(file->disk);
}
template <Part part> int Read(void* room, int size, int count, PackFile* file) {
    if (PackInterface* archives = Shared<part>::Get()) return CallVirtual<int>(archives, pack_slot::Read, room, size, count, file);
    return Disk_Read(room, size, count, file->disk);
}
template <Part part> int AtEnd(PackFile* file) {
    if (PackInterface* archives = Shared<part>::Get()) return CallVirtual<int>(archives, pack_slot::AtEnd, file);
    return Disk_AtEnd(file->disk);
}
}  // namespace

PackInterface* PakFile_GetShared() { return Shared<Part::Program>::Get(); }
REPLACE(0x5CAD60, 0, PakFile_GetShared, eax)
PackFile* PakFile_Open(const char* path, const char* mode) { return Open<Part::Program>(path, mode); }
REPLACE(0x5CADF0, 0, PakFile_Open, s0, s1)
int PakFile_Close(PackFile* file) { return Close<Part::Program>(file); }
REPLACE(0x5CAEB0, 0, PakFile_Close, s0)
int PakFile_Seek(PackFile* file, int distance, int origin) { return Seek<Part::Program>(file, distance, origin); }
REPLACE(0x5CAF10, 0, PakFile_Seek, s0, s1, s2)
int PakFile_Tell(PackFile* file) { return Tell<Part::Program>(file); }
REPLACE(0x5CAF60, 0, PakFile_Tell, s0)
int PakFile_Read(void* room, int size, int count, PackFile* file) { return Read<Part::Program>(room, size, count, file); }
REPLACE(0x5CAFA0, 0, PakFile_Read, s0, s1, s2, s3)

PackInterface* PakFileXml_GetShared() { return Shared<Part::Xml>::Get(); }
REPLACE(0x5F4890, 0, PakFileXml_GetShared, eax)
PackFile* PakFileXml_Open(const char* path, const char* mode) { return Open<Part::Xml>(path, mode); }
REPLACE(0x5F4920, 0, PakFileXml_Open, s0, s1)
int PakFileXml_Close(PackFile* file) { return Close<Part::Xml>(file); }
REPLACE(0x5F49E0, 0, PakFileXml_Close, s0)
int PakFileXml_Seek(PackFile* file, int distance, int origin) { return Seek<Part::Xml>(file, distance, origin); }
REPLACE(0x5F4A40, 0, PakFileXml_Seek, s0, s1, s2)
int PakFileXml_Tell(PackFile* file) { return Tell<Part::Xml>(file); }
REPLACE(0x5F4A90, 0, PakFileXml_Tell, s0)
int PakFileXml_Read(void* room, int size, int count, PackFile* file) { return Read<Part::Xml>(room, size, count, file); }
REPLACE(0x5F4AD0, 0, PakFileXml_Read, s0, s1, s2, s3)
int PakFileXml_ReadChar(PackFile* file) {
    if (PackInterface* archives = Shared<Part::Xml>::Get()) return CallVirtual<int>(archives, pack_slot::ReadChar, file);
    return Disk_ReadChar(file->disk);
}
REPLACE(0x5F4B30, 0, PakFileXml_ReadChar, s0)
int PakFileXml_UnreadChar(int letter, PackFile* file) {
    if (PackInterface* archives = Shared<Part::Xml>::Get()) return CallVirtual<int>(archives, pack_slot::UnreadChar, letter, file);
    return Disk_UnreadChar(letter, file->disk);
}
REPLACE(0x5F4B70, 0, PakFileXml_UnreadChar, s0, s1)
int PakFileXml_AtEnd(PackFile* file) { return AtEnd<Part::Xml>(file); }
REPLACE(0x5F4BC0, 0, PakFileXml_AtEnd, s0)

PackInterface* PakFileSound_GetShared() { return Shared<Part::Sound>::Get(); }
REPLACE(0x627E60, 0, PakFileSound_GetShared, eax)
PackFile* PakFileSound_Open(const char* path, const char* mode) { return Open<Part::Sound>(path, mode); }
REPLACE(0x627EF0, 0, PakFileSound_Open, s0, s1)
int PakFileSound_Close(PackFile* file) { return Close<Part::Sound>(file); }
REPLACE(0x627FB0, 0, PakFileSound_Close, s0)
// Reading and seeking for the sounds: framework/sound/sound_libraries.cpp.

PackInterface* PakFileImage_GetShared() { return Shared<Part::Picture>::Get(); }
REPLACE(0x631D30, 0, PakFileImage_GetShared, eax)
PackFile* PakFileImage_Open(const char* path, const char* mode) { return Open<Part::Picture>(path, mode); }
REPLACE(0x631DC0, 0, PakFileImage_Open, s0, s1)
int PakFileImage_Close(PackFile* file) { return Close<Part::Picture>(file); }
REPLACE(0x631E80, 0, PakFileImage_Close, s0)
int PakFileImage_Seek(PackFile* file, int distance, int origin) { return Seek<Part::Picture>(file, distance, origin); }
REPLACE(0x631EE0, 0, PakFileImage_Seek, s0, s1, s2)
int PakFileImage_Tell(PackFile* file) { return Tell<Part::Picture>(file); }
REPLACE(0x631F30, 0, PakFileImage_Tell, s0)
int PakFileImage_Read(void* room, int size, int count, PackFile* file) { return Read<Part::Picture>(room, size, count, file); }
REPLACE(0x631F70, 0, PakFileImage_Read, s0, s1, s2, s3)
}  // namespace pvzre
