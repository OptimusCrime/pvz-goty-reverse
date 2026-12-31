// The manager of the sounds: 256 places for files, 32 voices at once (re/framework_sound.md).
#include "framework/library.h"
#include "framework/sound/sound_shared.h"

namespace pvzre {
namespace {
constexpr std::uint32_t kClearEvery = 1000;  // milliseconds
constexpr int kInaudible = -2000, kSilent = -10000;  // hundredths of a decibel
const char* const kNoName = reinterpret_cast<const char*>(0x6EB2E8);
void* const g_clock = reinterpret_cast<void*>(0x6D508C);
void* const g_textFree = reinterpret_cast<void*>(0x401AE0);
void* const kManagerTable = reinterpret_cast<void*>(0x702C44);
void* const kManagerBaseTable = reinterpret_cast<void*>(0x702BC4);
constexpr int kFmodClose = 0x14, kSharedPriority = 1;
double (*const g_logarithm)(double) = reinterpret_cast<double (*)(double)>(0x6A6C70);  // to the base 10

void Remove(Voice*& place) {
    if (Voice* voice = place) CallVirtual<void>(voice, kVoiceDelete, 1);
    place = nullptr;
}
bool IsFree(Voice* voice) { return CallVirtual<bool>(voice, kVoiceGivenUp); }
}  // namespace

ORIGINAL(0x405ED0, void, Sound_SetName, (Text* name, const char* words), STACK(1) REG(ecx, 0))
ORIGINAL(0x45C4C0, bool, Sound_SameName, (Text* one, Text* other), REG(ecx, 0) REG(eax, 1))

// The first place without a voice or with one that was given up; -1: none.
int DSoundManager_FindFreeChannel(SoundManager* manager) {
    const std::uint32_t now = CallLibrary<std::uint32_t>(g_clock, 0);
    if (now - manager->lastCleared > kClearEvery) {
        DSoundManager_ReleaseFreeChannels(manager);
        manager->lastCleared = now;
    }
    for (int i = 0; i < kVoices; i++) {
        if (!manager->voices[i]) return i;
        if (IsFree(manager->voices[i])) {
            Remove(manager->voices[i]);
            return i;
        }
    }
    return -1;
}
REPLACE(0x628570, 0, DSoundManager_FindFreeChannel, ecx)

bool DSoundManager_IsInitialized(SoundManager* manager) { return manager->device != nullptr; }
REPLACE(0x628660, 0, DSoundManager_IsInitialized, ecx)

int DSoundManager_VolumeToDecibel(SoundManager*, double volume) {
    const int loudness = static_cast<int>((g_logarithm(volume * 9 + 1) - 1) * 2333);
    return loudness < kInaudible ? kSilent : loudness;
}
REPLACE(0x628680, 8, DSoundManager_VolumeToDecibel, ecx, s0, s1)

void DSoundManager_SetVolume(SoundManager* manager, double volume) {
    manager->volume = volume;
    for (int i = 0; i < kVoices; i++)
        if (manager->voices[i]) DSoundInstance_RehupVolume(manager->voices[i]);
}
REPLACE_VOID(0x6286E0, 8, DSoundManager_SetVolume, ecx, s0, s1)

void DSoundManager_ReleaseSound(SoundManager* manager, int sound) {
    if (!manager->sounds[sound]) return;
    CallSound<int>(manager->sounds[sound], kBufferRelease);
    manager->sounds[sound] = nullptr;
    Sound_SetName(&manager->names[sound], kNoName);
}
REPLACE_VOID(0x629FB0, 4, DSoundManager_ReleaseSound, ecx, s0)

int DSoundManager_GetFreeSoundId(SoundManager* manager) {
    for (int i = 0; i < kSounds; i++)
        if (!manager->sounds[i]) return i;
    return -1;
}
REPLACE(0x62A010, 0, DSoundManager_GetFreeSoundId, ecx)

int DSoundManager_GetSoundCount(SoundManager* manager) {
    int count = 0;
    for (void* sound : manager->sounds)
        if (sound) count++;
    return count;
}
REPLACE(0x62A050, 0, DSoundManager_GetSoundCount, ecx)

bool DSoundManager_SetBaseVolume(SoundManager* manager, unsigned sound, double volume) {
    if (sound >= kSounds) return false;
    manager->baseVolumes[sound] = volume;
    return true;
}
REPLACE(0x62A0A0, 12, DSoundManager_SetBaseVolume, ecx, s0, s1, s2)

bool DSoundManager_SetBasePan(SoundManager* manager, unsigned sound, int pan) {
    if (sound >= kSounds) return false;
    manager->basePans[sound] = pan;
    return true;
}
REPLACE(0x62A0E0, 8, DSoundManager_SetBasePan, ecx, s0, s1)

// A voice for a loaded sound, with the volume and position of the list; without DirectSound one that is silent.
Voice* DSoundManager_GetSoundInstance(SoundManager* manager, unsigned sound) {
    if (sound > kSounds) return nullptr;  // the original lets one too many through
    const int place = DSoundManager_FindFreeChannel(manager);
    if (place < 0) return nullptr;
    Voice*& voice = manager->voices[place];
    if (!manager->device) {
        void* block = Library_New(sizeof(Voice));
        voice = block ? DSoundInstance_Construct(static_cast<Voice*>(block), manager, nullptr) : nullptr;
    } else {
        if (!manager->sounds[sound]) return nullptr;
        void* block = Library_New(sizeof(Voice));
        voice = block ? DSoundInstance_Construct(static_cast<Voice*>(block), manager, manager->sounds[sound]) : nullptr;
        if (!voice->buffer) {
            Remove(voice);
            return nullptr;
        }
    }
    CallVirtual<void>(voice, kVoiceBasePan, manager->basePans[sound]);
    CallVirtual<void>(voice, kVoiceBaseVolume, manager->baseVolumes[sound]);
    return voice;
}
REPLACE(0x62ACE0, 4, DSoundManager_GetSoundInstance, ecx, s0)

// The place that has the file, else the highest free one, where it is loaded; -1: none is free, or it can not be loaded.
int DSoundManager_LoadSoundByName(SoundManager* manager, Text* name) {
    constexpr int kLoadInto = 0xC;
    for (int i = 0; i < kSounds; i++)
        if (Sound_SameName(&manager->names[i], name)) return i;
    for (int i = kSounds - 1; i >= 0; i--)
        if (!manager->sounds[i]) return CallVirtual<bool>(manager, kLoadInto, i, name) ? i : -1;
    return -1;
}
REPLACE(0x629F00, 4, DSoundManager_LoadSoundByName, ecx, s0)

// When a file was last written; false: it can not be opened.
bool DSoundManager_GetFileTime(SoundManager*, const Text* file, std::uint32_t* written) {
    void* const open = reinterpret_cast<void*>(0x6D50D0);
    void* const times = reinterpret_cast<void*>(0x6D50E8);
    void* const close = reinterpret_cast<void*>(0x6D50EC);
    constexpr int kToRead = 0x80000000, kIfThere = 3, kFailed = -1;
    written[0] = written[1] = 0;
    const char* name = file->capacity > 15 ? file->elsewhere : file->inside;
    const int opened = CallLibrary<int>(open, 0, name, kToRead, 0, 0, kIfThere, 0, 0);
    if (opened == kFailed) return false;
    CallLibrary<int>(times, 0, opened, 0, 0, written);
    CallLibrary<int>(close, 0, opened);
    return true;
}
REPLACE(0x62A120, 8, DSoundManager_GetFileTime, ecx, s0, s1)

void DSoundManager_ReleaseSounds(SoundManager* manager) {
    for (int i = 0; i < kSounds; i++) {
        if (!manager->sounds[i]) continue;
        CallSound<int>(manager->sounds[i], kBufferRelease);
        manager->sounds[i] = nullptr;
    }
}
REPLACE_VOID(0x62AEF0, 0, DSoundManager_ReleaseSounds, ecx)

void DSoundManager_ReleaseChannels(SoundManager* manager) {
    for (int i = 0; i < kVoices; i++)
        if (manager->voices[i]) Remove(manager->voices[i]);
}
REPLACE_VOID(0x62AF60, 0, DSoundManager_ReleaseChannels, ecx)

void DSoundManager_ReleaseFreeChannels(SoundManager* manager) {
    for (int i = 0; i < kVoices; i++)
        if (manager->voices[i] && IsFree(manager->voices[i])) Remove(manager->voices[i]);
}
REPLACE_VOID(0x62AFE0, 0, DSoundManager_ReleaseFreeChannels, ecx)

// Stopping would make a voice forget that it ends itself: that is kept.
void DSoundManager_StopAllSounds(SoundManager* manager) {
    for (int i = 0; i < kVoices; i++) {
        if (!manager->voices[i]) continue;
        const bool endsItself = manager->voices[i]->endsItself;
        CallVirtual<void>(manager->voices[i], kVoiceStop);
        manager->voices[i]->endsItself = endsItself;
    }
}
REPLACE_VOID(0x62B090, 0, DSoundManager_StopAllSounds, ecx)

void DSoundManager_SetCooperativeWindow(SoundManager* manager, void* window, bool) {
    if (manager->device) CallSound<int>(manager->device, kDeviceShare, window, kSharedPriority);
}
REPLACE_VOID(0x62B360, 8, DSoundManager_SetCooperativeWindow, ecx, s0, s1)

void DSoundManager_Destruct(SoundManager* manager) {
    manager->table = kManagerTable;
    DSoundManager_ReleaseChannels(manager);
    DSoundManager_ReleaseSounds(manager);
    if (manager->mainBuffer) CallSound<int>(manager->mainBuffer, kBufferRelease);
    if (manager->device) {
        if (manager->hasFmod) CallFmod(kFmodClose);
        CallSound<int>(manager->device, kBufferRelease);
        if (manager->hasFmod) FMod_ReleaseReference();
    }
    Library_DestroyEach(manager->names, sizeof(Text), kSounds, g_textFree);
    manager->table = kManagerBaseTable;
}
REPLACE_VOID(0x628470, 0, DSoundManager_Destruct, ecx)

SoundManager* DSoundManager_Delete(SoundManager* manager, int how) {
    DSoundManager_Destruct(manager);
    if (how & 1) Library_Delete(manager);
    return manager;
}
REPLACE(0x628440, 4, DSoundManager_Delete, ecx, s0)
}  // namespace pvzre
