// One playing copy of a sound: loudness, position, pitch, playing, giving up (re/framework_sound.md).
#include <cmath>

#include "framework/library.h"
#include "framework/sound/sound_shared.h"

namespace pvzre {
namespace {
constexpr int kSilent = -10000;                         // hundredths of a decibel
constexpr double kQuietest = 0.015f;                    // of the program's volume; below: silence
constexpr double kHalfTone = 1.0594630943592953;        // the twelfth root of 2
constexpr double kLowestRate = 100, kHighestRate = 100000;
constexpr std::uint32_t kUsualRate = 44100;
void* const kVoiceTable = reinterpret_cast<void*>(0x702C10);
void* const kVoiceBaseTable = reinterpret_cast<void*>(0x702B8C);
double (*const g_power)(double, double) = reinterpret_cast<double (*)(double, double)>(0x6A69E0);

// What DirectSound answers when it can not copy, and the original's words for it.
struct Refusal { std::uint32_t answer; const char* words; };
const Refusal kRefusals[] = {
    {0x8878000A, reinterpret_cast<const char*>(0x6FFFF8)}, {0x88780032, reinterpret_cast<const char*>(0x700070)}, {0x80070057, reinterpret_cast<const char*>(0x702100)},
    {0x8007000E, reinterpret_cast<const char*>(0x702114)}, {0x887800AA, reinterpret_cast<const char*>(0x7000EC)}};
const char* const kRefusedHeading = reinterpret_cast<const char*>(0x7020FC);
}  // namespace

void DSoundInstance_RehupPan(Voice* voice);

Voice* DSoundInstance_Construct(Voice* voice, SoundManager* manager, void* source) {
    voice->table = kVoiceTable;
    voice->manager = manager;
    voice->givenUp = voice->endsItself = voice->played = false;
    voice->source = source;
    voice->buffer = nullptr;
    voice->baseVolume = voice->volume = 1;
    voice->basePan = voice->pan = 0;
    voice->rate = kUsualRate;
    if (voice->source) {
        const std::uint32_t answer = CallSound<std::uint32_t>(voice->manager->device, kDeviceCopy, voice->source, &voice->buffer);
        if (answer) {
            for (const Refusal& refusal : kRefusals)
                if (refusal.answer == answer) ShowError(refusal.words, kRefusedHeading, 0);
            return voice;
        }
        CallSound<int>(voice->buffer, kBufferRate, &voice->rate);
    }
    DSoundInstance_RehupVolume(voice);
    return voice;
}
REPLACE(0x62B3A0, 8, DSoundInstance_Construct, ecx, s0, s1)

void DSoundInstance_Destruct(Voice* voice) {
    voice->table = kVoiceTable;
    if (voice->buffer) CallSound<int>(voice->buffer, kBufferRelease);
    voice->table = kVoiceBaseTable;
}
REPLACE_VOID(0x62B5B0, 0, DSoundInstance_Destruct, ecx)

Voice* DSoundInstance_Delete(Voice* voice, int how) {
    DSoundInstance_Destruct(voice);
    if (how & 1) Library_Delete(voice);
    return voice;
}
REPLACE(0x62B580, 4, DSoundInstance_Delete, ecx, s0)

// The volumes of the program, of the list and its own, as decibels, are added.
void DSoundInstance_RehupVolume(Voice* voice) {
    if (!voice->buffer) return;
    int loudness = kSilent;
    if (voice->manager->volume > kQuietest) {
        loudness = DSoundManager_VolumeToDecibel(voice->manager, voice->manager->volume);
        loudness += DSoundManager_VolumeToDecibel(voice->manager, voice->baseVolume);
        loudness += DSoundManager_VolumeToDecibel(voice->manager, voice->volume);
    }
    if (loudness < kSilent) loudness = kSilent;
    CallSound<int>(voice->buffer, kBufferVolume, loudness);
}
REPLACE_VOID(0x62B630, 0, DSoundInstance_RehupVolume, ecx)

void DSoundInstance_RehupPan(Voice* voice) {
    if (voice->buffer) CallSound<int>(voice->buffer, kBufferPan, voice->basePan + voice->pan);
}
REPLACE_VOID(0x62B6F0, 0, DSoundInstance_RehupPan, ecx)

void DSoundInstance_Release(Voice* voice) {
    CallVirtual<void>(voice, kVoiceStop);
    voice->givenUp = true;
}
REPLACE_VOID(0x62B730, 0, DSoundInstance_Release, ecx)

void DSoundInstance_SetVolume(Voice* voice, double volume) {
    voice->volume = volume;
    DSoundInstance_RehupVolume(voice);
}
REPLACE_VOID(0x62B750, 8, DSoundInstance_SetVolume, ecx, s0, s1)

void DSoundInstance_SetPan(Voice* voice, int pan) {
    voice->pan = pan;
    DSoundInstance_RehupPan(voice);
}
REPLACE_VOID(0x62B770, 4, DSoundInstance_SetPan, ecx, s0)

void DSoundInstance_SetBaseVolume(Voice* voice, double volume) {
    voice->baseVolume = volume;
    DSoundInstance_RehupVolume(voice);
}
REPLACE_VOID(0x62B790, 8, DSoundInstance_SetBaseVolume, ecx, s0, s1)

void DSoundInstance_SetBasePan(Voice* voice, int pan) {
    voice->basePan = pan;
    DSoundInstance_RehupPan(voice);
}
REPLACE_VOID(0x62B7B0, 4, DSoundInstance_SetBasePan, ecx, s0)

// From the beginning, once or again and again.
bool DSoundInstance_Play(Voice* voice, bool repeats, bool endsItself) {
    CallVirtual<void>(voice, kVoiceStop);
    voice->played = true;
    voice->endsItself = endsItself;
    if (!voice->buffer) return false;
    return CallSound<int>(voice->buffer, kBufferPlay, 0, 0, repeats ? 1 : 0) == 0;
}
REPLACE(0x62B7D0, 8, DSoundInstance_Play, ecx, s0, s1)

void DSoundInstance_Stop(Voice* voice) {
    if (!voice->buffer) return;
    CallSound<int>(voice->buffer, kBufferStop);
    CallSound<int>(voice->buffer, kBufferPlace, 0);
    voice->endsItself = false;
}
REPLACE_VOID(0x62B860, 0, DSoundInstance_Stop, ecx)

// Higher or lower by so many half tones than the file.
void DSoundInstance_AdjustPitch(Voice* voice, double halfTones) {
    if (!voice->buffer) return;
    double rate = voice->rate * g_power(kHalfTone, halfTones);
    if (kLowestRate > rate) rate = kLowestRate;
    if (kHighestRate < rate) rate = kHighestRate;
    CallSound<int>(voice->buffer, kBufferSetRate, static_cast<std::uint32_t>(static_cast<std::int64_t>(rate)));
}
REPLACE_VOID(0x62B8B0, 8, DSoundInstance_AdjustPitch, ecx, s0, s1)

bool DSoundInstance_IsPlaying(Voice* voice) {
    if (!voice->played || !voice->buffer) return false;
    std::uint32_t state;
    return CallSound<int>(voice->buffer, kBufferState, &state) == 0 && (state & 1);
}
REPLACE(0x62B970, 0, DSoundInstance_IsPlaying, ecx)

// Also gives it up if it was to end itself and has played out.
bool DSoundInstance_IsReleased(Voice* voice) {
    if (!voice->givenUp && voice->endsItself && voice->played && !CallVirtual<bool>(voice, kVoicePlaying)) CallVirtual<void>(voice, kVoiceGiveUp);
    return voice->givenUp;
}
REPLACE(0x62B9D0, 0, DSoundInstance_IsReleased, ecx)

double DSoundInstance_GetVolume(Voice* voice) { return voice->volume; }
REPLACE_VOID(0x62BA30, 0, DSoundInstance_GetVolume, ecx)
}  // namespace pvzre
