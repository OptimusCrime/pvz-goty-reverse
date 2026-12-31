// Beginning with DirectSound, and what a manager and a voice of any kind have in common (re/framework_sound.md).
#include "framework/library.h"
#include "framework/sound/sound_files.h"

namespace pvzre {
void FMod_AddReference();

namespace {
void* const kBareManager = reinterpret_cast<void*>(0x702BC4);
void* const kDirectSoundManager = reinterpret_cast<void*>(0x702C44);
void* const kBareVoice = reinterpret_cast<void*>(0x702B8C);
void* const g_findFunction = reinterpret_cast<void*>(0x6D50C8);
void*& g_directSound = *reinterpret_cast<void**>(0x731CE4);  // its library
constexpr int kFmodSettingRoom = 8, kFmodSetWindow = 0xC, kFmodStart = 0x10;

template <class Bare> Bare* DeleteBare(Bare* bare, void* table, int how) {
    bare->table = table;
    if (how & 1) Library_Delete(bare);
    return bare;
}
void StartFmod(void* window) {
    constexpr int kRate = 44100, kVoicesOfPieces = 64, kSharesTheCard = 2, kMillisecondsAhead = 200;
    FMod_AddReference();
    CallFmod(kFmodSetWindow, window);
    CallFmod(kFmodSettingRoom, kMillisecondsAhead);
    CallFmod(kFmodStart, kRate, kVoicesOfPieces, kSharesTheCard);
}
// The buffer all others are mixed into gets the best format.
void MakeMainBuffer(SoundManager* manager) {
    struct { SoundFormat format; std::uint16_t more; } best{SoundFormat(2, 44100, 16), kFormatRoom};
    constexpr std::uint32_t kMain = 1;
    const BufferWish wish{sizeof(BufferWish), kMain, 0, 0, nullptr};
    if (CallSound<int>(manager->device, kDeviceNewBuffer, &wish, &manager->mainBuffer, static_cast<void*>(nullptr)) == 0) CallSound<int>(manager->mainBuffer, kBufferSetFormat, &best);
}
}  // namespace

SoundManager* SoundManager_Construct(SoundManager* manager) {
    manager->table = kBareManager;
    return manager;
}
REPLACE(0x627DC0, 0, SoundManager_Construct, ecx)
SoundManager* SoundManager_Delete(SoundManager* manager, int how) { return DeleteBare(manager, kBareManager, how); }
REPLACE(0x627DE0, 4, SoundManager_Delete, ecx, s0)
Voice* SoundInstance_Construct(Voice* voice) {
    voice->table = kBareVoice;
    return voice;
}
REPLACE(0x627E10, 0, SoundInstance_Construct, ecx)
Voice* SoundInstance_Delete(Voice* voice, int how) { return DeleteBare(voice, kBareVoice, how); }
REPLACE(0x627E30, 4, SoundInstance_Delete, ecx, s0)

// Without a window, or without DirectSound, there is no device and every sound stays silent.
SoundManager* DSoundManager_Construct(SoundManager* manager, void* window, bool withFmod) {
    enum Sharing : int { kNormal = 1, kPreferred = 2 };
    manager->table = kDirectSoundManager;
    for (Text& name : manager->names) {
        name.capacity = sizeof name.inside - 1;
        name.size = 0;
        name.inside[0] = 0;
    }
    manager->hasFmod = withFmod;
    manager->lastCleared = 0;
    manager->mainBuffer = nullptr;
    for (int i = 0; i < kSounds; ++i) {
        manager->sounds[i] = nullptr;
        manager->baseVolumes[i] = 1;
        manager->basePans[i] = 0;
    }
    for (Voice*& voice : manager->voices) voice = nullptr;
    manager->device = nullptr;
    manager->volume = 1;
    if (!window) return manager;
    void* const create = CallLibrary<void*>(g_findFunction, 0, g_directSound, "DirectSoundCreate");
    if (!create || reinterpret_cast<int(__stdcall*)(void*, void**, void*)>(create)(nullptr, &manager->device, nullptr) != 0) return manager;
    if (withFmod) StartFmod(window);
    if (CallSound<int>(manager->device, kDeviceShare, window, static_cast<int>(kPreferred)) >= 0) MakeMainBuffer(manager);
    else CallSound<int>(manager->device, kDeviceShare, window, static_cast<int>(kNormal));
    return manager;
}
REPLACE(0x628140, 8, DSoundManager_Construct, ecx, s0, s1)
}  // namespace pvzre
