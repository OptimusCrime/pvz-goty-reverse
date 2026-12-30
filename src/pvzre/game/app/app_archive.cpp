// The archive as three parts of the game reach it: reading definitions, music, and texts (re/resources.md).
#include "framework/misc/archive.h"

namespace pvzre {
namespace {
using DefinitionArchive = Archive<0x731C40>;
using MusicArchive = Archive<0x731C58>;
using TextArchive = Archive<0x731CA8>;
const char* const kAsText = reinterpret_cast<const char*>(0x6F9FC0);
}  // namespace

void* Pak_Interface() { return DefinitionArchive::Find(); }
REPLACE(0x447F20, 0, Pak_Interface, ecx)
ArchiveFile* Pak_FileOpen447f90(const char* name) { return DefinitionArchive::Open(name); }
REPLACE(0x447F90, 0, Pak_FileOpen447f90, eax)

void* Pak_Interface4603a0() { return MusicArchive::Find(); }
REPLACE(0x4603A0, 0, Pak_Interface4603a0, ecx)
ArchiveFile* Pak_FileOpen460410(const char* name) { return MusicArchive::Open(name); }
REPLACE(0x460410, 0, Pak_FileOpen460410, eax)
int Pak_CloseFile(ArchiveFile* file) { return MusicArchive::Close(file); }
REPLACE(0x460470, 0, Pak_CloseFile, esi)
int Pak_Seek(ArchiveFile* file, int from) { return MusicArchive::Seek(file, 0, from); }
REPLACE(0x4604B0, 0, Pak_Seek, edi, esi)
int Pak_Tell(ArchiveFile* file) { return MusicArchive::Tell(file); }
REPLACE(0x4604E0, 0, Pak_Tell, esi)
int Pak_Read(void* room, int count, ArchiveFile* file) { return MusicArchive::Read(room, count, file); }
REPLACE(0x460510, 0, Pak_Read, ebx, edi, esi)

void* Pak_Interface527510() { return TextArchive::Find(); }
REPLACE(0x527510, 0, Pak_Interface527510, ecx)
ArchiveFile* Pak_FileOpen527580(const char* name) { return TextArchive::Open(name, kAsText); }
REPLACE(0x527580, 0, Pak_FileOpen527580, eax)
}  // namespace pvzre
