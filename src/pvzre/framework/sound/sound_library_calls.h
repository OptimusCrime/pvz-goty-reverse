#pragma once
// The functions of the two libraries for music, by their place in the record of their addresses, and our short ways to BASS.
#include "framework/sound/sound_shared.h"

namespace pvzre {
enum BassCall : int {
    kBassOpen = 0x10, kBassOpenNew = 0x14, kBassClose = 0x18, kBassHaltAll = 0x1C, kBassStart = 0x20, kBassAllVolumes = 0x24, kBassSetting = 0x34, kBassStop = 0x3C, kBassPlay = 0x40,
    kBassPause = 0x44, kBassSound = 0x48, kBassSetPlace = 0x50, kBassFlags = 0x58, kBassState = 0x5C, kBassFreeModule = 0x90, kBassFreeStream = 0x98, kBassAttribute = 0xA8, kBassOrder = 0xB0,
};
enum FmodCall : int {
    kFmodPlayModule = 0x3C, kFmodStopModule = 0x40, kFmodModuleVolume = 0x44, kFmodPauseModule = 0x48, kFmodRepeatModule = 0x4C, kFmodModulePlays = 0x50,
    kFmodPlayStream = 0x64, kFmodStopStream = 0x68, kFmodStreamMode = 0x6C, kFmodStreamPlace = 0x70, kFmodPauseStream = 0x74, kFmodStreamVolume = 0x78, kFmodStreamPlays = 0x7C,
};
constexpr double kPercent = 100;
inline MusicLibrary* TheBass() { return static_cast<MusicLibrary*>(g_scorePlayer); }

int Bass_SetAmplify(MusicLibrary* bass, std::uint32_t module, int amplify);
int Bass_PlayFromStart(MusicLibrary* bass, std::uint32_t handle);
int Bass_PlayAt(MusicLibrary* bass, std::uint32_t handle, int place, std::uint32_t flags, int unused);
int Bass_Resume(MusicLibrary* bass, std::uint32_t handle);
int Bass_PlayWithFlags(MusicLibrary* bass, std::uint32_t handle, int fromStart, std::uint32_t flags);
void Bass_ReleaseReference();
}  // namespace pvzre
