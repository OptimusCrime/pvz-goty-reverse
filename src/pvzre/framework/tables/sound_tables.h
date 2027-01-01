#pragma once
// Sounds and music. See virtual_call.h.
#include <cstdint>
#include "framework/tables/virtual_call.h"

namespace pvzre {
struct Text;
struct Voice;

struct VoiceTable {
    Entry<void*(int how)> Delete;                     // 0x0
    Entry<void()> Release;                            // 0x4
    Entry<void(double volume)> SetBaseVolume;         // 0x8
    Entry<void(int pan)> SetBasePan;                  // 0xc
    Entry<void(double halfTones)> AdjustPitch;        // 0x10
    Entry<void(double volume)> SetVolume;             // 0x14
    Entry<void(int pan)> SetPan;                      // 0x18
    Entry<bool(bool repeats, bool endsItself)> Play;  // 0x1c
    Entry<void()> Stop;                               // 0x20
    Entry<bool()> IsPlaying;                          // 0x24
    Entry<bool()> IsReleased;                         // 0x28
    Entry<double()> GetVolume;                        // 0x2c
};

struct SoundManagerTable {
    Entry<void*(int how)> Delete;                              // 0x0
    Entry<bool()> IsInitialized;                               // 0x4
    Entry<int(Text* name)> LoadSoundByName;                    // 0x8
    Entry<bool(int sound, const Text* name)> LoadSound;        // 0xc
    Entry<void(int sound)> ReleaseSound;                       // 0x10
    Entry<void(double volume)> SetVolume;                      // 0x14
    Entry<bool(unsigned sound, double volume)> SetBaseVolume;  // 0x18
    Entry<bool(unsigned sound, int pan)> SetBasePan;           // 0x1c
    Entry<Voice*(unsigned sound)> GetSoundInstance;            // 0x20
    Entry<void()> ReleaseSounds;                               // 0x24
    Entry<void()> ReleaseChannels;                             // 0x28
    Entry<double()> GetMasterVolume;                           // 0x2c
    Entry<void(double volume)> SetMasterVolume;                // 0x30
    Entry<bool(const Text* path, int sound)> WritesWav;        // 0x34
    Entry<void(void* window, bool)> SetCooperativeWindow;      // 0x38
    Entry<void()> StopAllSounds;                               // 0x3c
    Entry<int()> GetFreeSoundId;                               // 0x40
    Entry<int()> GetSoundCount;                                // 0x44
};

struct MusicTable {
    Entry<void*(int how)> Delete;                                       // 0x0
    Entry<bool(int number, const Text* name)> LoadMusic;                // 0x4
    Entry<void(int number, int place, bool once)> PlayMusic;            // 0x8
    Entry<void(int number)> StopMusic;                                  // 0xc
    Entry<void(int number)> PauseMusic;                                 // 0x10
    Entry<void(int number)> ResumeMusic;                                // 0x14
    Entry<void()> StopAllMusic;                                         // 0x18
    Entry<void(int number)> UnloadMusic;                                // 0x1c
    Entry<void()> UnloadAllMusic;                                       // 0x20
    Entry<void()> PauseAllMusic;                                        // 0x24
    Entry<void()> ResumeAllMusic;                                       // 0x28
    Entry<void(int number, int place, double step, bool once)> FadeIn;  // 0x2c
    Entry<void(int number, bool stops, double step)> FadeOut;           // 0x30
    Entry<void(bool stops, double step)> FadeOutAll;                    // 0x34
    Entry<void(int number, double volume)> SetSongVolume;               // 0x38
    Entry<void(int number, double highest)> SetSongMaxVolume;           // 0x3c
    Entry<bool(int number)> IsPlaying;                                  // 0x40
    Entry<void(double volume)> SetVolume;                               // 0x44
    Entry<void(int number, double amplify)> SetMusicAmplify;            // 0x48
    Entry<void()> Update;                                               // 0x4c
};

struct FmodMusicTable : MusicTable {
    Entry<bool(int number, const Text* start, const Text* rest, bool repeats)> LoadStreamsWithExtra;  // 0x50
    Entry<bool(int number, const Text* name, bool repeats)> LoadStreamOnly;                           // 0x54
};
}  // namespace pvzre
