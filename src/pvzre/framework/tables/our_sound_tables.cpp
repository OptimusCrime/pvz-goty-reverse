#include "framework/tables/our_sound_tables.h"

namespace pvzre {
// Defined beside the kinds they belong to. A declaration here that does not fit its function does not link.
struct BassPlayer;
struct FmodPlayer;
struct MusicLibrary;
struct MusicPlayer;
struct SoundManager;
struct Text;
struct Voice;
Voice* SoundInstance_Delete(Voice* voice, int how);
Voice* DSoundInstance_Delete(Voice* voice, int how);
void DSoundInstance_Release(Voice* voice);
void DSoundInstance_SetBaseVolume(Voice* voice, double volume);
void DSoundInstance_SetBasePan(Voice* voice, int pan);
void DSoundInstance_AdjustPitch(Voice* voice, double halfTones);
void DSoundInstance_SetVolume(Voice* voice, double volume);
void DSoundInstance_SetPan(Voice* voice, int pan);
bool DSoundInstance_Play(Voice* voice, bool repeats, bool endsItself);
void DSoundInstance_Stop(Voice* voice);
bool DSoundInstance_IsPlaying(Voice* voice);
bool DSoundInstance_IsReleased(Voice* voice);
double DSoundInstance_GetVolume(Voice* voice);
SoundManager* SoundManager_Delete(SoundManager* manager, int how);
SoundManager* DSoundManager_Delete(SoundManager* manager, int how);
bool DSoundManager_IsInitialized(SoundManager* manager);
int DSoundManager_LoadSoundByName(SoundManager* manager, Text* name);
bool DSoundManager_LoadSound(SoundManager* manager, int sound, const Text* name);
void DSoundManager_ReleaseSound(SoundManager* manager, int sound);
void DSoundManager_SetVolume(SoundManager* manager, double volume);
bool DSoundManager_SetBaseVolume(SoundManager* manager, unsigned sound, double volume);
bool DSoundManager_SetBasePan(SoundManager* manager, unsigned sound, int pan);
Voice* DSoundManager_GetSoundInstance(SoundManager* manager, unsigned sound);
void DSoundManager_ReleaseSounds(SoundManager* manager);
void DSoundManager_ReleaseChannels(SoundManager* manager);
double DSoundManager_GetMasterVolume(SoundManager*);
void DSoundManager_SetMasterVolume(SoundManager*, double volume);
void DSoundManager_SetCooperativeWindow(SoundManager* manager, void* window, bool);
void DSoundManager_StopAllSounds(SoundManager* manager);
int DSoundManager_GetFreeSoundId(SoundManager* manager);
int DSoundManager_GetSoundCount(SoundManager* manager);
MusicLibrary* FMod_Delete(MusicLibrary* fmod, int how);
MusicLibrary* Bass_Delete(MusicLibrary* bass, int how);
MusicPlayer* MusicInterface_Delete(MusicPlayer* player, int how);
BassPlayer* BassMusicInterface_Delete(BassPlayer* player, int how);
bool BassMusicInterface_LoadMusic(BassPlayer* player, int number, const Text* name);
void BassMusicInterface_PlayMusic(BassPlayer* player, int number, int place, bool once);
void BassMusicInterface_StopMusic(BassPlayer* player, int number);
void BassMusicInterface_PauseMusic(BassPlayer* player, int number);
void BassMusicInterface_ResumeMusic(BassPlayer* player, int number);
void BassMusicInterface_StopAllMusic(BassPlayer* player);
void BassMusicInterface_UnloadMusic(BassPlayer* player, int number);
void BassMusicInterface_UnloadAllMusic(BassPlayer* player);
void BassMusicInterface_PauseAllMusic(BassPlayer* player);
void BassMusicInterface_ResumeAllMusic(BassPlayer* player);
void BassMusicInterface_FadeIn(BassPlayer* player, int number, int place, double step, bool once);
void BassMusicInterface_FadeOut(BassPlayer* player, int number, bool stops, double step);
void BassMusicInterface_FadeOutAll(BassPlayer* player, bool stops, double step);
void BassMusicInterface_SetSongVolume(BassPlayer* player, int number, double volume);
void BassMusicInterface_SetSongMaxVolume(BassPlayer* player, int number, double highest);
bool BassMusicInterface_IsPlaying(BassPlayer* player, int number);
void BassMusicInterface_SetVolume(BassPlayer* player, double volume);
void BassMusicInterface_SetMusicAmplify(BassPlayer* player, int number, double amplify);
void BassMusicInterface_Update(BassPlayer* player);
FmodPlayer* FModMusicInterface_Delete(FmodPlayer* player, int how);
bool FModMusicInterface_LoadMusic(FmodPlayer* player, int number, const Text* name);
void FModMusicInterface_PlayMusic(FmodPlayer* player, int number, int place, bool once);
void FModMusicInterface_StopMusic(FmodPlayer* player, int number);
void FModMusicInterface_PauseMusic(FmodPlayer* player, int number);
void FModMusicInterface_ResumeMusic(FmodPlayer* player, int number);
void FModMusicInterface_StopAllMusic(FmodPlayer* player);
void FModMusicInterface_FadeIn(FmodPlayer* player, int number, int place, double step, bool once);
void FModMusicInterface_FadeOut(FmodPlayer* player, int number, bool stops, double step);
void FModMusicInterface_FadeOutAll(FmodPlayer* player, bool stops, double step);
void FModMusicInterface_SetSongVolume(FmodPlayer* player, int number, double volume);
bool FModMusicInterface_IsPlaying(FmodPlayer* player, int number);
void FModMusicInterface_SetVolume(FmodPlayer* player, double volume);
void FModMusicInterface_Update(FmodPlayer* player);
bool FModMusicInterface_LoadStreamsWithExtra(FmodPlayer* player, int number, const Text* start, const Text* rest, bool repeats);
bool FModMusicInterface_LoadStreamOnly(FmodPlayer* player, int number, const Text* name, bool repeats);

VoiceTable MakeBareVoiceTable() {
    VoiceTable table{};
    table.Delete = Ours<SoundInstance_Delete>;
    table.Release = NotThere;
    table.SetBaseVolume = NotThere;
    table.SetBasePan = NotThere;
    table.AdjustPitch = NotThere;
    table.SetVolume = NotThere;
    table.SetPan = NotThere;
    table.Play = NotThere;
    table.Stop = NotThere;
    table.IsPlaying = NotThere;
    table.IsReleased = NotThere;
    table.GetVolume = NotThere;
    return table;
}

VoiceTable MakeVoiceTable() {
    VoiceTable table = kBareVoiceTable.Ours();
    table.Delete = Ours<DSoundInstance_Delete>;
    table.Release = Ours<DSoundInstance_Release>;
    table.SetBaseVolume = Ours<DSoundInstance_SetBaseVolume>;
    table.SetBasePan = Ours<DSoundInstance_SetBasePan>;
    table.AdjustPitch = Ours<DSoundInstance_AdjustPitch>;
    table.SetVolume = Ours<DSoundInstance_SetVolume>;
    table.SetPan = Ours<DSoundInstance_SetPan>;
    table.Play = Ours<DSoundInstance_Play>;
    table.Stop = Ours<DSoundInstance_Stop>;
    table.IsPlaying = Hooked<0x62B970, DSoundInstance_IsPlaying>;
    table.IsReleased = Hooked<0x62B9D0, DSoundInstance_IsReleased>;
    table.GetVolume = Ours<DSoundInstance_GetVolume>;
    return table;
}

SoundManagerTable MakeBareSoundManagerTable() {
    SoundManagerTable table{};
    table.Delete = Ours<SoundManager_Delete>;
    table.IsInitialized = NotThere;
    table.LoadSoundByName = NotThere;
    table.LoadSound = NotThere;
    table.ReleaseSound = NotThere;
    table.SetVolume = NotThere;
    table.SetBaseVolume = NotThere;
    table.SetBasePan = NotThere;
    table.GetSoundInstance = NotThere;
    table.ReleaseSounds = NotThere;
    table.ReleaseChannels = NotThere;
    table.GetMasterVolume = NotThere;
    table.SetMasterVolume = NotThere;
    table.WritesWav = NotThere;
    table.SetCooperativeWindow = NotThere;
    table.StopAllSounds = NotThere;
    table.GetFreeSoundId = NotThere;
    table.GetSoundCount = NotThere;
    return table;
}

SoundManagerTable MakeSoundManagerTable() {
    SoundManagerTable table = kBareSoundManagerTable.Ours();
    table.Delete = Ours<DSoundManager_Delete>;
    table.IsInitialized = Ours<DSoundManager_IsInitialized>;
    table.LoadSoundByName = Ours<DSoundManager_LoadSoundByName>;
    table.LoadSound = Ours<DSoundManager_LoadSound>;
    table.ReleaseSound = Ours<DSoundManager_ReleaseSound>;
    table.SetVolume = Ours<DSoundManager_SetVolume>;
    table.SetBaseVolume = Ours<DSoundManager_SetBaseVolume>;
    table.SetBasePan = Ours<DSoundManager_SetBasePan>;
    table.GetSoundInstance = Hooked<0x62ACE0, DSoundManager_GetSoundInstance>;
    table.ReleaseSounds = Ours<DSoundManager_ReleaseSounds>;
    table.ReleaseChannels = Ours<DSoundManager_ReleaseChannels>;
    table.GetMasterVolume = Ours<DSoundManager_GetMasterVolume>;
    table.SetMasterVolume = Ours<DSoundManager_SetMasterVolume>;
    table.WritesWav = DoesNothing;
    table.SetCooperativeWindow = Ours<DSoundManager_SetCooperativeWindow>;
    table.StopAllSounds = Ours<DSoundManager_StopAllSounds>;
    table.GetFreeSoundId = Ours<DSoundManager_GetFreeSoundId>;
    table.GetSoundCount = Ours<DSoundManager_GetSoundCount>;
    return table;
}

DeletableTable MakeFmodLibraryTable() {
    DeletableTable table{};
    table.Delete = Ours<FMod_Delete>;
    return table;
}

DeletableTable MakeBassLibraryTable() {
    DeletableTable table{};
    table.Delete = Ours<Bass_Delete>;
    return table;
}

MusicTable MakeBareMusicTable() {
    MusicTable table{};
    table.Delete = Ours<MusicInterface_Delete>;
    table.LoadMusic = DoesNothing;
    table.PlayMusic = DoesNothing;
    table.StopMusic = DoesNothing;
    table.PauseMusic = DoesNothing;
    table.ResumeMusic = DoesNothing;
    table.StopAllMusic = DoesNothing;
    table.UnloadMusic = DoesNothing;
    table.UnloadAllMusic = DoesNothing;
    table.PauseAllMusic = DoesNothing;
    table.ResumeAllMusic = DoesNothing;
    table.FadeIn = DoesNothing;
    table.FadeOut = DoesNothing;
    table.FadeOutAll = DoesNothing;
    table.SetSongVolume = DoesNothing;
    table.SetSongMaxVolume = DoesNothing;
    table.IsPlaying = DoesNothing;
    table.SetVolume = DoesNothing;
    table.SetMusicAmplify = DoesNothing;
    table.Update = DoesNothing;
    return table;
}

MusicTable MakeBassMusicTable() {
    MusicTable table = kBareMusicTable.Ours();
    table.Delete = Ours<BassMusicInterface_Delete>;
    table.LoadMusic = Ours<BassMusicInterface_LoadMusic>;
    table.PlayMusic = Ours<BassMusicInterface_PlayMusic>;
    table.StopMusic = Ours<BassMusicInterface_StopMusic>;
    table.PauseMusic = Ours<BassMusicInterface_PauseMusic>;
    table.ResumeMusic = Ours<BassMusicInterface_ResumeMusic>;
    table.StopAllMusic = Ours<BassMusicInterface_StopAllMusic>;
    table.UnloadMusic = Ours<BassMusicInterface_UnloadMusic>;
    table.UnloadAllMusic = Ours<BassMusicInterface_UnloadAllMusic>;
    table.PauseAllMusic = Ours<BassMusicInterface_PauseAllMusic>;
    table.ResumeAllMusic = Ours<BassMusicInterface_ResumeAllMusic>;
    table.FadeIn = Ours<BassMusicInterface_FadeIn>;
    table.FadeOut = Ours<BassMusicInterface_FadeOut>;
    table.FadeOutAll = Ours<BassMusicInterface_FadeOutAll>;
    table.SetSongVolume = Ours<BassMusicInterface_SetSongVolume>;
    table.SetSongMaxVolume = Ours<BassMusicInterface_SetSongMaxVolume>;
    table.IsPlaying = Ours<BassMusicInterface_IsPlaying>;
    table.SetVolume = Ours<BassMusicInterface_SetVolume>;
    table.SetMusicAmplify = Ours<BassMusicInterface_SetMusicAmplify>;
    table.Update = Ours<BassMusicInterface_Update>;
    return table;
}

FmodMusicTable MakeFmodMusicTable() {
    FmodMusicTable table{kBareMusicTable.Ours()};
    table.Delete = Ours<FModMusicInterface_Delete>;
    table.LoadMusic = Ours<FModMusicInterface_LoadMusic>;
    table.PlayMusic = Ours<FModMusicInterface_PlayMusic>;
    table.StopMusic = Ours<FModMusicInterface_StopMusic>;
    table.PauseMusic = Ours<FModMusicInterface_PauseMusic>;
    table.ResumeMusic = Ours<FModMusicInterface_ResumeMusic>;
    table.StopAllMusic = Ours<FModMusicInterface_StopAllMusic>;
    table.FadeIn = Ours<FModMusicInterface_FadeIn>;
    table.FadeOut = Ours<FModMusicInterface_FadeOut>;
    table.FadeOutAll = Ours<FModMusicInterface_FadeOutAll>;
    table.SetSongVolume = Ours<FModMusicInterface_SetSongVolume>;
    table.IsPlaying = Ours<FModMusicInterface_IsPlaying>;
    table.SetVolume = Ours<FModMusicInterface_SetVolume>;
    table.Update = Ours<FModMusicInterface_Update>;
    table.LoadStreamsWithExtra = Ours<FModMusicInterface_LoadStreamsWithExtra>;
    table.LoadStreamOnly = Ours<FModMusicInterface_LoadStreamOnly>;
    return table;
}

void FillSoundTables() {
    kBareVoiceTable.Fill();
    kVoiceTable.Fill();
    kBareSoundManagerTable.Fill();
    kSoundManagerTable.Fill();
    kFmodLibraryTable.Fill();
    kBassLibraryTable.Fill();
    kBareMusicTable.Fill();
    kBassMusicTable.Fill();
    kFmodMusicTable.Fill();
}
}  // namespace pvzre
