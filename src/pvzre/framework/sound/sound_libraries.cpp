// The two libraries for music: small calls, how many use them, and letting them go; the file functions for sounds (re/framework_sound.md, re/framework_small.md).
#include <cstdio>

#include "framework/sound/sound_files.h"
#include "framework/sound/sound_library_calls.h"
#include "game/object_calls.h"

namespace pvzre {
namespace {
void* const kBassTable = reinterpret_cast<void*>(0x702C98);
void* const kFmodTable = reinterpret_cast<void*>(0x702C90);
void* const g_unloadLibrary = reinterpret_cast<void*>(0x6D50C0);
void* const g_countDown = reinterpret_cast<void*>(0x6D50C4);
int* const g_bassUsers = reinterpret_cast<int*>(0x731D88);
int* const g_fmodUsers = reinterpret_cast<int*>(0x731D90);
constexpr int kModulePlace = 0x80000000;  // the place is a row and a position of the score

void LetGo(void*& library, int* users) {
    if (!library || CallLibrary<int>(g_countDown, 0, users) > 0) return;
    if (void* gone = library) CallVirtual<void>(gone, kDelete, 1);
    library = nullptr;
}
void Unload(MusicLibrary* library, void* table) {
    library->table = table;
    if (library->library) CallLibrary<int>(g_unloadLibrary, 0, library->library);
}
}  // namespace

int Bass_SetAmplify(MusicLibrary* bass, std::uint32_t module, int amplify) {
    CallLibrary<int>(bass, kBassAttribute, module, 0, amplify);
    return 1;
}
REPLACE(0x62C410, 8, Bass_SetAmplify, ecx, s0, s1)

int Bass_PlayFromStart(MusicLibrary* bass, std::uint32_t handle) { return CallLibrary<int>(bass, kBassPlay, handle, 1); }
REPLACE(0x62C440, 4, Bass_PlayFromStart, ecx, s0)

int Bass_PlayAt(MusicLibrary* bass, std::uint32_t handle, int place, std::uint32_t flags, int) {
    const int where = (place & 0xFFFF) | kModulePlace;
    CallLibrary<int>(bass, kBassStop, handle);
    CallLibrary<int>(bass, kBassSetPlace, handle, static_cast<std::int64_t>(where));
    CallLibrary<int>(bass, kBassFlags, handle, flags);
    return CallLibrary<int>(bass, kBassPlay, handle, 0);
}
REPLACE(0x62C460, 16, Bass_PlayAt, ecx, s0, s1, s2, s3)

int Bass_Resume(MusicLibrary* bass, std::uint32_t handle) { return CallLibrary<int>(bass, kBassPlay, handle, 0); }
REPLACE(0x62C4C0, 4, Bass_Resume, ecx, s0)

int Bass_PlayWithFlags(MusicLibrary* bass, std::uint32_t handle, int fromStart, std::uint32_t flags) {
    CallLibrary<int>(bass, kBassFlags, handle, flags);
    return CallLibrary<int>(bass, kBassPlay, handle, fromStart);
}
REPLACE(0x62C4E0, 12, Bass_PlayWithFlags, ecx, s0, s1, s2)

void Bass_ReleaseReference() { LetGo(g_scorePlayer, g_bassUsers); }
REPLACE_VOID(0x62C5A0, 0, Bass_ReleaseReference, ecx)

void FMod_ReleaseReference() { LetGo(g_fmod, g_fmodUsers); }
REPLACE_VOID(0x62E2E0, 0, FMod_ReleaseReference, ecx)

void Bass_Destruct(MusicLibrary* bass) { Unload(bass, kBassTable); }
REPLACE_VOID(0x62C3E0, 0, Bass_Destruct, ecx)

void FMod_Destruct(MusicLibrary* fmod) { Unload(fmod, kFmodTable); }
REPLACE_VOID(0x62E220, 0, FMod_Destruct, ecx)

MusicLibrary* Bass_Delete(MusicLibrary* bass, int how) {
    Bass_Destruct(bass);
    if (how & 1) Widget_FreeBlock(bass);
    return bass;
}
REPLACE(0x62C3B0, 4, Bass_Delete, ecx, s0)

MusicLibrary* FMod_Delete(MusicLibrary* fmod, int how) {
    FMod_Destruct(fmod);
    if (how & 1) Widget_FreeBlock(fmod);
    return fmod;
}
REPLACE(0x62E1F0, 4, FMod_Delete, ecx, s0)

// Files for the decoders of ogg: out of the archive if it is there, else of the disk.
namespace {

void* Archive() { return **reinterpret_cast<void***>(0x731D80); }
enum ArchiveCall : int { kOpen = 4, kClose = 8, kSeek = 0xC, kTell = 0x10, kRead = 0x14, kAtEnd = 0x28 };
}  // namespace
ORIGINAL(0x6A1671, int, Sound_DiskSeek, (void* file, int offset, int from), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A1893, int, Sound_DiskTell, (void* file), STACK(0))
ORIGINAL(0x6A134B, int, Sound_DiskRead, (void* room, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A4B8F, int, Sound_DiskAtEnd, (void* file), STACK(0))

// The archive is found through a piece of shared memory with the number of this process in its name.
int Sound_FindArchive() {
    static void*& g_shared = *reinterpret_cast<void**>(0x731D7C);
    static void**& g_view = *reinterpret_cast<void***>(0x731D80);
    void* const processNumber = reinterpret_cast<void*>(0x6D5080);
    void* const makeShared = reinterpret_cast<void*>(0x6D507C);
    void* const showShared = reinterpret_cast<void*>(0x6D5078);
    if (!g_shared) {
        constexpr int kReadAndWrite = 4, kEverything = 0xF001F, kSize = sizeof(void*);
        char name[0x104];
        std::snprintf(name, sizeof name, "gPakInterfaceP_%d", CallLibrary<int>(processNumber, 0));
        g_shared = CallLibrary<void*>(makeShared, 0, -1, 0, kReadAndWrite, 0, kSize, name);
        g_view = CallLibrary<void**>(showShared, 0, g_shared, kEverything, 0, 0, kSize);
    }
    return reinterpret_cast<int>(*g_view);
}
REPLACE(0x627E60, 0, Sound_FindArchive, ecx)

SoundFile* PakFileSound_Open(const char* name, const char* how) {
    if (Sound_FindArchive()) return CallVirtual<SoundFile*>(Archive(), kOpen, name, how);
    void* const onDisk = Disk_Open(name, how);
    if (!onDisk) return nullptr;
    auto* const file = static_cast<SoundFile*>(Widget_NewBlock(sizeof(SoundFile)));
    *file = {};
    file->onDisk = onDisk;
    return file;
}
REPLACE(0x627EF0, 0, PakFileSound_Open, s0, s1)

int PakFileSound_Close(SoundFile* file) {
    if (Sound_FindArchive()) return CallVirtual<int>(Archive(), kClose, file);
    const int result = Disk_Close(file->onDisk);
    Widget_FreeBlock(file);
    return result;
}
REPLACE(0x627FB0, 0, PakFileSound_Close, s0)

int PakFileSound_Seek(SoundFile* file, int offset, int from) {
    if (Sound_FindArchive()) return CallVirtual<int>(Archive(), kSeek, file, offset, from);
    return Sound_DiskSeek(file->onDisk, offset, from);
}
REPLACE(0x628010, 0, PakFileSound_Seek, s0, s1, s2)

int PakFileSound_Tell(SoundFile* file) {
    if (Sound_FindArchive()) return CallVirtual<int>(Archive(), kTell, file);
    return Sound_DiskTell(file->onDisk);
}
REPLACE(0x628060, 0, PakFileSound_Tell, s0)

int PakFileSound_Read(void* room, int size, int count, SoundFile* file) {
    if (Sound_FindArchive()) return CallVirtual<int>(Archive(), kRead, room, size, count, file);
    return Sound_DiskRead(room, size, count, file->onDisk);
}
REPLACE(0x6280A0, 0, PakFileSound_Read, s0, s1, s2, s3)

int PakFileSound_AtEnd(SoundFile* file) {
    if (Sound_FindArchive()) return CallVirtual<int>(Archive(), kAtEnd, file);
    return Sound_DiskAtEnd(file->onDisk);
}
REPLACE(0x628100, 0, PakFileSound_AtEnd, s0)

// For the decoder: the offset has 64 bits, only the lower half is used.
int PakFileSound_SeekCallback(SoundFile* maybeFile, int offset, int, int from) { return maybeFile ? PakFileSound_Seek(maybeFile, offset, from) : -1; }
REPLACE(0x628F20, 0, PakFileSound_SeekCallback, s0, s1, s2, s3)
}  // namespace pvzre
