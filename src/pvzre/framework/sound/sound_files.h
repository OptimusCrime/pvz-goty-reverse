#pragma once
// Files with sounds, and the buffers of DirectSound they are read into (re/framework_sound.md).
#include <cstdint>
#include <cstring>

#include "framework/sound/sound_shared.h"
#include "game/app/app_originals.h"

namespace pvzre {
inline const char* Name(std::uint32_t address) { return reinterpret_cast<const char*>(address); }  // of a text of the original's

struct SoundFile { void* unused[2]; void* onDisk; };
SoundFile* PakFileSound_Open(const char* name, const char* how);
int PakFileSound_Close(SoundFile* file);
int PakFileSound_Seek(SoundFile* file, int offset, int from);
int PakFileSound_Tell(SoundFile* file);
int PakFileSound_Read(void* room, int size, int count, SoundFile* file);
int PakFileSound_AtEnd(SoundFile* file);
enum SeekFrom : int { kFromStart = 0, kFromEnd = 2 };
inline const char* const kToRead = Name(0x6EE4F0);

// Files the game writes itself.
ORIGINAL(0x6A0FA1, void*, Disk_Open, (const char* name, const char* how), STACK(1) STACK(0))
ORIGINAL(0x6A14CA, int, Disk_Write, (const void* from, int size, int count, void* file), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Disk_Close, (void* file), STACK(0))
ORIGINAL(0x606B90, void, File_MakeFolders, (const Text* path), STACK(0))
ORIGINAL(0x606CA0, Text*, File_GetFolder, (Text* result, const Text* path, bool withSlash), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x606C70, Text*, File_GetFileName, (Text* result, const Text* path, bool withoutEnding), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x421E90, Text*, Text_JoinLetters, (Text* result, const Text* first, const char* second), STACK(1) REG(esi, 0) REG(edi, 2))
ORIGINAL(0x421F40, Text*, Text_Join, (Text* result, const Text* first, const Text* second), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x68EAD7, void*, NewArray, (int size), STACK(0))
ORIGINAL(0x6A00DB, void, FreeArray, (void* block), STACK(0))
inline const char* const kToWrite = Name(0x6EE534);

inline void String_Assign(Text* text, const Text* from) { String_AssignPart(text, from, 0, -1); }
inline int LengthOf(const Text& text) { return static_cast<int>(text.size); }
struct TextCopy : OwnText { explicit TextCopy(const Text* from) : OwnText("") { String_Assign(this, from); } };
struct NameWith : MadeText { NameWith(const Text* name, const char* ending) { Text_JoinLetters(this, name, ending); } };
inline const char* const kWavEnding = Name(0x7020D8);
inline const char* const kMp3Ending = Name(0x7020E8);
inline const char* const kOggEnding = Name(0x7020F0);
inline const char* const kAuEnding = Name(0x7020F8);
// The names of the parts of a wav.
constexpr int kTagLength = 4;
inline const char* const kRiffTag = Name(0x7020A0);
inline const char* const kWaveTag = Name(0x7020A8);
inline const char* const kFormatTag = Name(0x7020B0);
inline const char* const kDependsTag = Name(0x7020B8);  // the original's own: made from another file, whose name and time follow
inline const char* const kXorTag = Name(0x7020C0);      // the original's own: a byte that is laid over the samples
inline const char* const kDataTag = Name(0x7020C8);

// How samples are kept; the record of Windows.
struct SoundFormat {
    std::uint16_t kind = 1;       // plain samples
    std::uint16_t channels;
    std::uint32_t rate;           // samples a second
    std::uint32_t bytesASecond;
    std::uint16_t bytesASample;   // of all channels
    std::uint16_t bits;
    SoundFormat(int channels, std::uint32_t rate, int bits) : channels(static_cast<std::uint16_t>(channels)), rate(rate), bits(static_cast<std::uint16_t>(bits)) {
        bytesASample = static_cast<std::uint16_t>(this->channels * this->bits / 8);
        bytesASecond = bytesASample * rate;
    }
};
static_assert(sizeof(SoundFormat) == 0x10);
constexpr int kFormatRoom = 0x12;  // with the length of what may follow it

struct BufferWish { std::uint32_t size, flags, bytes, unused; const SoundFormat* format; };
static_assert(sizeof(BufferWish) == 0x14);
enum BufferFileCall : int { kDeviceNewBuffer = 0xC, kBufferFormat = 0x14, kBufferLock = 0x2C, kBufferSetFormat = 0x38, kBufferUnlock = 0x4C };

// A sound's buffer, new and empty; its length is kept.
inline bool NewSoundBuffer(SoundManager* manager, int sound, std::uint32_t bytes, const SoundFormat& format) {
    constexpr std::uint32_t kLoudnessPanAndRate = 0x80EA;
    const BufferWish wish{sizeof(BufferWish), kLoudnessPanAndRate, bytes, 0, &format};
    return CallSound<int>(manager->device, kDeviceNewBuffer, &wish, &manager->sounds[sound], static_cast<void*>(nullptr)) == 0;
}
// The room of a buffer, while it is written or read.
struct SoundRoom {
    void* buffer;
    std::uint8_t* bytes = nullptr;
    std::uint32_t length = 0;
    explicit SoundRoom(void* buffer) : buffer(buffer) {}
    bool Lock(std::uint32_t wanted) {
        constexpr int kStart = 0, kNoFlags = 0;
        return CallSound<int>(buffer, kBufferLock, kStart, wanted, &bytes, &length, static_cast<void*>(nullptr), static_cast<void*>(nullptr), kNoFlags) == 0;
    }
    bool Unlock() { return CallSound<int>(buffer, kBufferUnlock, bytes, length, static_cast<void*>(nullptr), 0) == 0; }
};
// How the samples of a finished buffer are kept.
inline SoundFormat FormatOf(void* buffer) {
    std::uint32_t size;
    CallSound<int>(buffer, kBufferFormat, static_cast<void*>(nullptr), 0, &size);
    void* const room = NewArray(static_cast<int>(size));
    std::memset(room, 0, kFormatRoom);
    CallSound<int>(buffer, kBufferFormat, room, size, static_cast<void*>(nullptr));
    const SoundFormat& read = *static_cast<const SoundFormat*>(room);
    const SoundFormat format(read.channels, read.rate, read.bits);
    FreeBlock(room);
    return format;
}

// The start of a wav; 0x24: what stands before the samples.
template <class Number> void WriteNumber(void* file, const Number& number) { Disk_Write(&number, sizeof number, 1, file); }
inline void WriteTag(void* file, const char* tag) { Disk_Write(tag, 1, kTagLength, file); }
inline void BeginWav(void* file, std::uint32_t bytes) {
    constexpr int kBefore = 0x24;
    WriteTag(file, kRiffTag);
    WriteNumber(file, bytes + kBefore);
    WriteTag(file, kWaveTag);
}
inline void WriteFormat(void* file, const SoundFormat& format) {
    WriteTag(file, kFormatTag);
    WriteNumber(file, static_cast<std::uint32_t>(sizeof format));
    WriteNumber(file, format.kind);
    WriteNumber(file, format.channels);
    WriteNumber(file, format.rate);
    WriteNumber(file, format.bytesASecond);
    WriteNumber(file, format.bytesASample);
    WriteNumber(file, format.bits);
}

// A sample of FMOD: what it says of itself, and its bytes.
constexpr int kNewSample = -1;
enum FmodSampleCall : int { kFmodLoadSample = 0x18, kFmodNewSample = 0x1C, kFmodFreeSample = 0x20, kFmodLockSample = 0x24, kFmodUnlockSample = 0x28, kFmodRepeatPart = 0x2C, kFmodSampleLength = 0x30, kFmodSampleDefaults = 0x34, kFmodSampleMode = 0x38 };
enum FmodSampleMode : int { kSampleOf8Bits = 8, kSampleMono = 0x20 };
inline int LoadFmodSample(const char* name) { return CallFmod(kFmodLoadSample, kNewSample, name, 0, 0); }
inline int FmodSampleRate(int sample) {
    int rate = 0;
    CallFmod(kFmodSampleDefaults, sample, &rate, 0, 0, 0);
    return rate;
}
inline int ChannelsOf(int mode) { return mode & kSampleMono ? 1 : 2; }
inline int BitsOf(int mode) { return mode & kSampleOf8Bits ? 8 : 16; }
struct FmodRoom {
    int sample;
    void *first, *second;
    int firstLength, secondLength;
    explicit FmodRoom(int sample) : sample(sample) {}
    bool Lock(int bytes, int from = 0) { return static_cast<char>(CallFmod(kFmodLockSample, sample, from, bytes, &first, &second, &firstLength, &secondLength)) != 0; }
    void Unlock() { CallFmod(kFmodUnlockSample, sample, first, second, firstLength, secondLength); }
};
}  // namespace pvzre
