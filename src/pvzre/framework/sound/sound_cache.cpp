// Sounds once decoded are kept: as a wav of the player's, or in the memory shared with other programs, which this game leaves off (re/framework_sound.md).
#include <cstring>

#include "game_data.h"
#include "framework/library.h"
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
    void* const file = Library_OpenFile(Letters(path), kToWrite);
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
    Library_WriteFile(Letters(from), length, 1, file);
    WriteNumber(file, written);

    WriteTag(file, kXorTag);
    WriteNumber(file, static_cast<std::uint32_t>(sizeof kMask));
    WriteNumber(file, kMask);
    const auto turn = [&room] { for (std::uint32_t i = 0; i < room.length; ++i) room.bytes[i] ^= kMask; };
    turn();
    WriteTag(file, kDataTag);
    WriteNumber(file, bytes);
    Library_WriteFile(room.bytes, static_cast<int>(bytes), 1, file);
    Library_CloseFile(file);
    turn();
    return room.Unlock();
}
REPLACE(0x62A190, 12, DSoundManager_CacheAsFile, ecx, s0, s1, s2)

// The memory shared with other programs: entries by a kind and a name.
struct SharedCache;
namespace {
constexpr GamePlace<SharedCache> g_shared{0x7E37E0};
constexpr GameTextAt kSoundKind{0x701C1C};
constexpr int kRoomForFormat = 0x12;
}  // namespace
bool SharedCache_IsConnected(SharedCache* cache);
std::uint8_t* SharedCache_OpenWrite(SharedCache* cache, const Text* name, const Text* kind, int size);
bool SharedCache_Announce(SharedCache* cache, std::uint8_t* entry);
void SharedCache_CloseWrite(SharedCache* cache, std::uint8_t* entry);
void SharedCache_SendRequest(SharedCache* cache, const Text* name, const Text* kind, const Text* words);
bool SharedCache_OpenRead(SharedCache* cache, const Text* name, const Text* kind, std::uint8_t** entry, int* size);
void SharedCache_CloseRead(SharedCache* cache, std::uint8_t* entry);
void SharedCache_WriteBytes(std::uint8_t** at, const void* from, int length);
void SharedCache_ReadBytes(std::uint8_t** at, void* to, int length);
Text* File_GetFullPath(Text* result, const Text* path);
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
    NameWith request(&path, GameText(0x6FD974));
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
