// Sounds once decoded are kept: as a wav of the player's, or in the memory shared with other programs, which this game leaves off (re/framework_sound.md).
#include <cstring>

#include "framework/sound/sound_files.h"

namespace pvzre {
bool DSoundManager_GetFileTime(SoundManager*, const Text* file, std::uint32_t* written);

namespace {
bool IsSound(int sound) { return static_cast<std::uint32_t>(sound) < kSounds; }
}  // namespace

// Writes a loaded sound as a wav, with the file it came from and a byte laid over the samples.
bool DSoundManager_CacheAsFile(SoundManager* manager, int sound, const Text* path, const Text* from) {
    constexpr std::uint8_t kMask = 0xF7;
    if (!LengthOf(*path) || !IsSound(sound)) return false;
    const std::uint32_t bytes = manager->fileTimes[sound];
    SoundRoom room(manager->sounds[sound]);
    if (!room.Lock(bytes)) return false;
    void* const file = Disk_Open(Letters(path), kToWrite);
    if (!file) {
        room.Unlock();
        return false;
    }
    BeginWav(file, bytes);
    WriteFormat(file, FormatOf(manager->sounds[sound]));

    std::uint32_t written[2] = {};
    DSoundManager_GetFileTime(manager, from, written);
    const auto length = static_cast<std::uint16_t>(LengthOf(*from));
    WriteTag(file, kDependsTag);
    WriteNumber(file, static_cast<std::uint32_t>(length + sizeof length + sizeof written));
    WriteNumber(file, length);
    Disk_Write(Letters(from), length, 1, file);
    WriteNumber(file, written);

    WriteTag(file, kXorTag);
    WriteNumber(file, static_cast<std::uint32_t>(sizeof kMask));
    WriteNumber(file, kMask);
    const auto turn = [&room] { for (std::uint32_t i = 0; i < room.length; ++i) room.bytes[i] ^= kMask; };
    turn();
    WriteTag(file, kDataTag);
    WriteNumber(file, bytes);
    Disk_Write(room.bytes, static_cast<int>(bytes), 1, file);
    Disk_Close(file);
    turn();
    return room.Unlock();
}
REPLACE(0x62A190, 12, DSoundManager_CacheAsFile, ecx, s0, s1, s2)

// The memory shared with other programs: entries by a kind and a name.
namespace {
struct SharedMemory;
SharedMemory* const g_shared = reinterpret_cast<SharedMemory*>(0x7E37E0);
const char* const kSoundKind = Name(0x701C1C);
constexpr int kRoomForFormat = 0x12;
}  // namespace
THIS_AND(0x612510, bool, SharedCache_IsConnected, (SharedMemory* memory), )
THIS_AND(0x612940, std::uint8_t*, SharedCache_OpenWrite, (SharedMemory* memory, const Text* name, const Text* kind, int size), STACK(3) STACK(2) STACK(1))
THIS_AND(0x612BF0, void, SharedCache_Announce, (SharedMemory* memory, std::uint8_t* entry), STACK(1))
THIS_AND(0x612AC0, void, SharedCache_CloseWrite, (SharedMemory* memory, std::uint8_t* entry), STACK(1))
THIS_AND(0x6128B0, void, SharedCache_SendRequest, (SharedMemory* memory, const Text* name, const Text* kind, const Text* words), STACK(3) STACK(2) STACK(1))
THIS_AND(0x612550, bool, SharedCache_OpenRead, (SharedMemory* memory, const Text* name, const Text* kind, std::uint8_t** entry, int* size), STACK(4) STACK(3) STACK(2) STACK(1))
THIS_AND(0x612780, void, SharedCache_CloseRead, (SharedMemory* memory, std::uint8_t* entry), STACK(1))
ORIGINAL(0x612CC0, void, SharedCache_WriteBytes, (std::uint8_t** at, const void* from, int length), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x612D30, void, SharedCache_ReadBytes, (std::uint8_t** at, void* to, int length), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6065E0, Text*, File_GetFullPath, (Text* result, const Text* path), STACK(1) STACK(0))
namespace {
struct FullPath : MadeText { explicit FullPath(const Text* path) { File_GetFullPath(this, path); } };
template <class Value> void Put(std::uint8_t*& at, const Value& value) { SharedCache_WriteBytes(&at, &value, sizeof value); }
template <class Value> Value Take(std::uint8_t*& at) {
    Value value;
    SharedCache_ReadBytes(&at, &value, sizeof value);
    return value;
}
}  // namespace

bool DSoundManager_WriteToCache(SoundManager* manager, int sound, const Text* name) {
    if (!SharedCache_IsConnected(g_shared)) return false;
    if (!LengthOf(*name) || !IsSound(sound)) return false;
    const int bytes = manager->fileTimes[sound];
    std::uint8_t* entry;
    {
        OwnText kind(kSoundKind);
        FullPath path(name);
        entry = SharedCache_OpenWrite(g_shared, &path, &kind, bytes + kRoomForFormat);
    }
    if (!entry) return false;
    std::uint8_t* at = entry;
    SoundRoom room(manager->sounds[sound]);
    if (!room.Lock(bytes)) return false;
    const SoundFormat format = FormatOf(manager->sounds[sound]);
    Put(at, bytes);
    Put(at, format.channels);
    Put(at, format.rate);
    Put(at, format.bits);
    Put(at, format.bytesASample);
    Put(at, format.bytesASecond);
    SharedCache_WriteBytes(&at, room.bytes, static_cast<int>(room.length));
    SharedCache_Announce(g_shared, entry);
    SharedCache_CloseWrite(g_shared, entry);
    if (!room.Unlock()) return false;
    OwnText kind(kSoundKind);
    FullPath path(name);
    NameWith request(&path, Name(0x6FD974));
    FullPath words(name);
    SharedCache_SendRequest(g_shared, &words, &kind, &request);
    return true;
}
REPLACE(0x62A600, 8, DSoundManager_WriteToCache, ecx, s0, s1)

bool DSoundManager_ReadFromCache(SoundManager* manager, int sound, const Text* name) {
    std::uint8_t* entry;
    int size;
    {
        OwnText kind(kSoundKind);
        FullPath path(name);
        if (!SharedCache_OpenRead(g_shared, &path, &kind, &entry, &size)) return false;
    }
    std::uint8_t* at = entry;
    const int bytes = Take<int>(at);
    const int channels = Take<std::uint16_t>(at);
    const auto rate = Take<std::uint32_t>(at);
    const int bits = Take<std::uint16_t>(at);
    Take<std::uint16_t>(at);  // both are worked out again
    Take<std::uint32_t>(at);
    manager->fileTimes[sound] = bytes;
    const bool made = NewSoundBuffer(manager, sound, bytes, SoundFormat(channels, rate, bits));
    SoundRoom room(manager->sounds[sound]);
    if (!made || !room.Lock(bytes)) {
        SharedCache_CloseRead(g_shared, entry);
        return false;
    }
    SharedCache_ReadBytes(&at, room.bytes, bytes);
    SharedCache_CloseRead(g_shared, entry);
    return room.Unlock();
}
REPLACE(0x62AA20, 8, DSoundManager_ReadFromCache, ecx, s0, s1)
}  // namespace pvzre
