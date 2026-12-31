// Reading files with sounds: wav, au and ogg, and what FMOD reads (re/framework_sound.md).
#include <cstring>

#include "framework/library.h"
#include "framework/sound/sound_files.h"

namespace pvzre {
bool DSoundManager_GetFileTime(SoundManager*, const Text* file, std::uint32_t* written);

namespace {
constexpr int kNoSamples = 0;
struct Tag {
    char letters[kTagLength + 1] = {};
    void Read(SoundFile* file) { PakFileSound_Read(letters, 1, kTagLength, file); }
    bool Is(const char* other) const { return std::strcmp(letters, other) == 0; }
};
template <class Number> int ReadNumber(SoundFile* file, Number& number) { return PakFileSound_Read(&number, sizeof number, 1, file); }
bool GiveUp(SoundFile* file) {
    PakFileSound_Close(file);
    return false;
}
// Is the wav made from a file that has not changed since?
bool IsUpToDate(SoundManager* manager, SoundFile* file) {
    constexpr int kLongestName = 0xFF;
    std::uint16_t length;
    char name[kLongestName + 1];
    std::uint32_t before[2], now[2] = {};
    ReadNumber(file, length);
    if (length > kLongestName) length = kLongestName;
    PakFileSound_Read(name, length, 1, file);
    name[length] = 0;
    PakFileSound_Read(before, sizeof before, 1, file);
    {
        OwnText original(name);
        DSoundManager_GetFileTime(manager, &original, now);
    }
    return before[0] == now[0] && before[1] == now[1];
}
bool ReadSamples(SoundManager* manager, int sound, SoundFile* file, std::uint32_t bytes, const SoundFormat& format, std::uint8_t mask) {
    manager->fileTimes[sound] = static_cast<int>(bytes);
    if (!NewSoundBuffer(manager, sound, bytes, format)) return GiveUp(file);
    SoundRoom room(manager->sounds[sound]);
    if (!room.Lock(bytes)) return GiveUp(file);
    const int read = PakFileSound_Read(room.bytes, 1, static_cast<int>(bytes), file);
    PakFileSound_Close(file);
    for (int i = 0; i < static_cast<int>(bytes); ++i) room.bytes[i] ^= mask;
    return room.Unlock() && read == static_cast<int>(bytes);
}
}  // namespace

// Parts it does not know are skipped. In most cases of trouble the file stays open, as in the original.
bool DSoundManager_LoadWav(SoundManager* manager, int sound, const Text* name) {
    constexpr int kPlainSamples = 1;
    SoundFile* const file = PakFileSound_Open(Letters(name), kToRead);
    if (!file) return false;
    Tag tag;
    tag.Read(file);
    if (!tag.Is(kRiffTag)) return false;
    std::uint32_t length;
    ReadNumber(file, length);
    tag.Read(file);
    if (!tag.Is(kWaveTag)) return false;

    std::uint16_t kind, bytesASample, bits = 16, channels = 1;
    std::uint32_t rate = 22050, bytesASecond;
    std::uint8_t mask = 0;
    while (!PakFileSound_AtEnd(file)) {
        tag.Read(file);
        if (!ReadNumber(file, length)) return false;
        const int start = PakFileSound_Tell(file);
        if (tag.Is(kFormatTag)) {
            ReadNumber(file, kind);
            ReadNumber(file, channels);
            ReadNumber(file, rate);
            ReadNumber(file, bytesASecond);
            ReadNumber(file, bytesASample);
            ReadNumber(file, bits);
            if (kind != kPlainSamples) return false;
        } else if (tag.Is(kDependsTag)) {
            if (!IsUpToDate(manager, file)) return false;
        } else if (tag.Is(kXorTag)) {
            ReadNumber(file, mask);
        } else if (tag.Is(kDataTag)) {
            return ReadSamples(manager, sound, file, length, SoundFormat(channels, rate, bits), mask);
        }
        PakFileSound_Seek(file, start + static_cast<int>(length), kFromStart);
    }
    return false;
}
REPLACE(0x628740, 8, DSoundManager_LoadWav, ecx, s0, s1)

namespace {
std::uint32_t ReadTurned(SoundFile* file) {  // the highest byte comes first
    std::uint32_t number;
    ReadNumber(file, number);
    return number >> 24 | (number >> 8 & 0xFF00) | (number << 8 & 0xFF0000) | number << 24;
}
// A sample of the telephone's kind: a sign, one of eight ranges, each twice as wide as the one before, and the place in it.
std::int16_t FromTelephone(std::uint8_t byte) {
    const int sign = byte >= 0x80 ? 1 : -1, value = byte | 0x80;
    int loudness = 0xFF;                       // the loudest of all: a slip of the original
    if (value > 0x80) {
        const int range = 0xF - (value >> 4), top = value | 0xF;
        loudness = ((top - value) << (range + 1)) + (0x20 << range) - 0x20;
    }
    return static_cast<std::int16_t>(sign * loudness * 4);
}
}  // namespace

bool DSoundManager_LoadAu(SoundManager* manager, int sound, const Text* name) {
    enum Kind : std::uint32_t { kTelephone = 1, kOf8Bits = 2 };
    constexpr std::uint32_t kStoredBits = 8;
    SoundFile* const file = PakFileSound_Open(Letters(name), kToRead);
    if (!file) return false;
    Tag tag;
    tag.Read(file);
    if (!tag.Is(Name(0x7020D0))) return false;
    const std::uint32_t start = ReadTurned(file), length = ReadTurned(file), kind = ReadTurned(file), rate = ReadTurned(file), channels = ReadTurned(file);
    PakFileSound_Seek(file, static_cast<int>(start), kFromStart);
    if (kind != kTelephone && kind != kOf8Bits) return false;
    const std::uint32_t bits = kind == kTelephone ? 16 : 8, bytes = length * bits / kStoredBits;
    manager->fileTimes[sound] = static_cast<int>(bytes);
    SoundFormat format(static_cast<int>(channels), rate, static_cast<int>(bits));
    format.bytesASample = static_cast<std::uint16_t>(channels * bits / 8);  // of all the channels it names, not of the 16 bits kept
    format.bytesASecond = format.bytesASample * rate;
    if (!NewSoundBuffer(manager, sound, bytes, format)) return GiveUp(file);
    SoundRoom room(manager->sounds[sound]);
    if (!room.Lock(bytes)) return GiveUp(file);

    auto* const stored = static_cast<std::uint8_t*>(Library_NewArray(static_cast<int>(length)));
    const std::uint32_t read = PakFileSound_Read(stored, 1, static_cast<int>(length), file);
    PakFileSound_Close(file);
    if (kind == kTelephone) {
        auto* const samples = reinterpret_cast<std::int16_t*>(room.bytes);
        for (std::uint32_t i = 0; i < length; ++i) samples[i] = FromTelephone(stored[i]);
    } else {
        std::memcpy(room.bytes, stored, length);
    }
    Library_DeleteArray(stored);
    return room.Unlock() && read == length;
}
REPLACE(0x629280, 8, DSoundManager_LoadAu, ecx, s0, s1)

// The library that decodes ogg, with files out of the archive.
namespace {
struct OggFile { char all[0x12C]; };
struct OggInfo { int version, channels; std::uint32_t rate; };
constexpr int kWholeFile = -1;
}  // namespace
ORIGINAL(0x647840, int, Ogg_OpenWith, (SoundFile* file, OggFile* ogg, const char* start, int startLength, std::uintptr_t read, std::uintptr_t seek, std::uintptr_t close, std::uintptr_t tell), STACK(7) STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x647E10, const OggInfo*, Ogg_Info, (OggFile* ogg, int part), STACK(1) STACK(0))
ORIGINAL(0x6478A0, std::int64_t, Ogg_Length, (OggFile* ogg, int part), STACK(1) STACK(0))
ORIGINAL(0x647E80, int, Ogg_Read, (OggFile* ogg, void* room, int length, int* part), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6476E0, int, Ogg_Close, (OggFile* ogg), STACK(0))

int DSoundManager_OpenVorbis(SoundFile* file, OggFile* ogg, const char* start, int startLength) {
    return Ogg_OpenWith(file, ogg, start, startLength, 0x6280A0, 0x628F20, 0x627FB0, 0x628060);  // PakFileSound_Read, _SeekCallback, _Close and _Tell
}
REPLACE(0x628F50, 0, DSoundManager_OpenVorbis, s0, s1, s2, s3)

bool DSoundManager_LoadOgg(SoundManager* manager, int sound, const Text* name) {
    SoundFile* const file = PakFileSound_Open(Letters(name), kToRead);
    if (!file) return false;
    OggFile ogg;
    if (DSoundManager_OpenVorbis(file, &ogg, nullptr, 0) < 0) return GiveUp(file);
    const OggInfo& info = *Ogg_Info(&ogg, kWholeFile);
    const SoundFormat format(info.channels, info.rate, 16);
    const auto bytes = static_cast<std::uint32_t>(Ogg_Length(&ogg, kWholeFile) * format.bytesASample);
    manager->fileTimes[sound] = static_cast<int>(bytes);
    if (!NewSoundBuffer(manager, sound, bytes, format)) {
        Ogg_Close(&ogg);
        return false;
    }
    SoundRoom room(manager->sounds[sound]);
    if (!room.Lock(bytes)) {
        Ogg_Close(&ogg);
        return false;
    }
    std::uint8_t* to = room.bytes;
    int left = static_cast<int>(room.length);
    while (left > 0) {
        int part;
        const int read = Ogg_Read(&ogg, to, left, &part);
        if (read <= 0) break;
        to += read;
        left -= read;
    }
    room.Unlock();
    Ogg_Close(&ogg);
    return left == kNoSamples;
}
REPLACE(0x628FB0, 8, DSoundManager_LoadOgg, ecx, s0, s1)

bool DSoundManager_LoadWithFMod(SoundManager* manager, int sound, const Text* name) {
    if (!manager->hasFmod) return false;
    const int sample = LoadFmodSample(Letters(name));
    if (!sample) return false;
    const int mode = CallFmod(kFmodSampleMode, sample);
    const SoundFormat format(ChannelsOf(mode), FmodSampleRate(sample), BitsOf(mode));
    const int bytes = CallFmod(kFmodSampleLength, sample) * format.bytesASample;
    manager->fileTimes[sound] = bytes;
    if (!NewSoundBuffer(manager, sound, bytes, format)) {
        CallFmod(kFmodFreeSample, sample);
        return false;
    }
    SoundRoom room(manager->sounds[sound]);
    FmodRoom samples(sample);
    if (room.Lock(bytes) && samples.Lock(bytes)) {
        std::memcpy(room.bytes, samples.first, samples.firstLength);
        room.Unlock();
        samples.Unlock();
    }
    room.Unlock();  // once more, or although it is not locked
    CallFmod(kFmodFreeSample, sample);
    return true;
}
REPLACE(0x628CB0, 8, DSoundManager_LoadWithFMod, ecx, s0, s1)
}  // namespace pvzre
