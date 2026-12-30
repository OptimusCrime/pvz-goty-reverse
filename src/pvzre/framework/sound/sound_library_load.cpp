// Finding the functions of the two libraries for music in their files (re/framework_sound.md). The names are those the libraries give out.
#include <cstdio>
#include <initializer_list>

#include "framework/sound/sound_library_calls.h"

namespace pvzre {
ORIGINAL(0x6A1EC4, void, Program_Quit, (int result), STACK(0))

namespace {
void* const kBassTable = reinterpret_cast<void*>(0x702C98);
void* const kFmodTable = reinterpret_cast<void*>(0x702C90);
void* const g_loadLibrary = reinterpret_cast<void*>(0x6D50CC);
void* const g_findFunction = reinterpret_cast<void*>(0x6D50C8);
const char* const kErrorHeading = reinterpret_cast<const char*>(0x6EE648);
constexpr int kStopSign = 0x10;

void EndWith(const char* words) {
    ShowError(words, kErrorHeading, kStopSign);
    Program_Quit(0);
}
void EndIfMissing(void* function, const char* name, const char* pattern) {
    if (function) return;
    char words[0x400];
    std::snprintf(words, sizeof words, pattern, name);
    EndWith(words);
}
struct LibraryFunction { int place; const char* name; bool needed = true; };
void*& PlaceOf(MusicLibrary* library, int place) { return *reinterpret_cast<void**>(reinterpret_cast<char*>(library) + place); }
void* Find(MusicLibrary* library, const char* name) { return CallLibrary<void*>(g_findFunction, 0, library->library, name); }
bool Open(MusicLibrary* library, void* table, const char* file) {
    library->table = table;
    library->library = CallLibrary<void*>(g_loadLibrary, 0, file);
    return library->library != nullptr;
}

constexpr int kBassPlugin = 0xB4, kBassLength = 0x74, kBassPrepare = 0x7C;
constexpr int kBassOldVolume = 0x24, kBassNewVolume = 0x28, kBassOldOpen = 0x10, kBassOldModule = 0x88;  // the new ones lie right behind
constexpr LibraryFunction kBassStartFunctions[] = {{kBassOldOpen, "BASS_Init"}, {0x18, "BASS_Free"}, {0x1C, "BASS_Stop"}, {0x20, "BASS_Start"}, {kBassOldVolume, "BASS_SetGlobalVolumes", false}, {kBassNewVolume, "BASS_SetVolume", false}};
constexpr LibraryFunction kBassFunctions[] = {
    {0x34, "BASS_SetConfig", false}, {0x38, "BASS_GetConfig", false}, {0x2C, "BASS_GetVolume"}, {0x30, "BASS_GetInfo"}, {0xC, "BASS_GetVersion"},
    {0x3C, "BASS_ChannelStop"}, {0x40, "BASS_ChannelPlay"}, {0x44, "BASS_ChannelPause"}, {0x48, "BASS_ChannelSetAttributes"}, {0x4C, "BASS_ChannelGetAttributes"},
    {0x50, "BASS_ChannelSetPosition"}, {0x54, "BASS_ChannelGetPosition"}, {0x5C, "BASS_ChannelIsActive"}, {0x58, "BASS_ChannelSetFlags"}, {0x60, "BASS_ChannelSlideAttributes"},
    {0x64, "BASS_ChannelIsSliding"}, {0x68, "BASS_ChannelGetLevel"}, {0x80, "BASS_ChannelSetSync"}, {0x84, "BASS_ChannelRemoveSync"}, {0x78, "BASS_ChannelGetData"},
    {0x9C, "BASS_FXSetParameters"}, {0xA0, "BASS_FXGetParameters"}, {0x6C, "BASS_ChannelSetFX"}, {0x70, "BASS_ChannelRemoveFX"},
    {kBassOldModule, "BASS_MusicLoad"}, {0x90, "BASS_MusicFree"}, {0xA4, "BASS_MusicGetAttribute"}, {0xA8, "BASS_MusicSetAttribute"},
    {0x94, "BASS_StreamCreateFile"}, {0x98, "BASS_StreamFree"}, {0xAC, "BASS_MusicGetOrders"}, {0xB0, "BASS_MusicGetOrderPosition"},
    {0xB8, "BASS_SampleLoad"}, {0xBC, "BASS_SampleFree"}, {0xC0, "BASS_SampleSetInfo"}, {0xC4, "BASS_SampleGetInfo"}, {0xC8, "BASS_SampleGetChannel"}, {0xCC, "BASS_SampleStop"}, {0xD0, "BASS_ErrorGetCode"},
};
constexpr LibraryFunction kBassNewFunctions[] = {{kBassPlugin, "BASS_PluginLoad", false}, {kBassLength, "BASS_ChannelGetLength", false}, {kBassPrepare, "BASS_ChannelPreBuf", false}};
constexpr int kBassSettings = 0x34;  // only 2.2 and later have them
// With FMOD the names in complaints have quotation marks around them.
struct FmodFunction { int place; const char* name; const char* quoted; };
#define FMOD(place, name) {place, name, "\"" name "\""}
constexpr FmodFunction kFmodFunctions[] = {
    FMOD(0x08, "_FSOUND_SetBufferSize@4"), FMOD(0x0C, "_FSOUND_SetHWND@4"), FMOD(0x10, "_FSOUND_Init@12"), FMOD(0x14, "_FSOUND_Close@0"), FMOD(0x18, "_FSOUND_Sample_Load@16"),
    FMOD(0x1C, "_FSOUND_Sample_Alloc@28"), FMOD(0x20, "_FSOUND_Sample_Free@4"), FMOD(0x24, "_FSOUND_Sample_Lock@28"), FMOD(0x28, "_FSOUND_Sample_Unlock@20"), FMOD(0x2C, "_FSOUND_Sample_SetLoopPoints@12"),
    FMOD(0x30, "_FSOUND_Sample_GetLength@4"), FMOD(0x34, "_FSOUND_Sample_GetDefaults@20"), FMOD(0x38, "_FSOUND_Sample_GetMode@4"), FMOD(0x3C, "_FSOUND_PlaySound@8"), FMOD(0x40, "_FSOUND_StopSound@4"),
    FMOD(0x44, "_FSOUND_SetVolume@8"), FMOD(0x48, "_FSOUND_SetPaused@8"), FMOD(0x4C, "_FSOUND_SetLoopMode@8"), FMOD(0x50, "_FSOUND_IsPlaying@4"), FMOD(0x54, "_FSOUND_Stream_OpenFile@12"),
    FMOD(0x58, "_FSOUND_Stream_Close@4"), FMOD(0x5C, "_FSOUND_Stream_Play@8"), FMOD(0x60, "_FMUSIC_LoadSong@4"), FMOD(0x64, "_FMUSIC_PlaySong@4"), FMOD(0x68, "_FMUSIC_StopSong@4"),
    FMOD(0x6C, "_FMUSIC_SetLooping@8"), FMOD(0x70, "_FMUSIC_SetOrder@8"), FMOD(0x74, "_FMUSIC_SetPaused@8"), FMOD(0x78, "_FMUSIC_SetMasterVolume@8"), FMOD(0x7C, "_FMUSIC_IsPlaying@4"),
};
#undef FMOD
}  // namespace

void Bass_CheckFunction(void* function, const char* name) { EndIfMissing(function, name, "%s function not found in bass.dll"); }
REPLACE_VOID(0x62BA50, 0, Bass_CheckFunction, s0, s1)
void FMod_CheckFunction(void* function, const char* name) { EndIfMissing(function, name, "%s function not found in fmod.dll"); }
REPLACE_VOID(0x62DC30, 0, FMod_CheckFunction, s0, s1)

MusicLibrary* Bass_LoadLibrary(MusicLibrary* bass, const char* file) {
    if (!Open(bass, kBassTable, file)) return bass;
    const auto find = [bass](const LibraryFunction& one) {
        void* const found = PlaceOf(bass, one.place) = Find(bass, one.name);
        if (one.needed) Bass_CheckFunction(found, one.name);
    };
    for (const LibraryFunction& one : kBassStartFunctions) find(one);
    if (!PlaceOf(bass, kBassNewVolume) && !PlaceOf(bass, kBassOldVolume)) EndWith(reinterpret_cast<const char*>(0x7021A8));
    for (const LibraryFunction& one : kBassFunctions) find(one);
    bass->isNew = PlaceOf(bass, kBassSettings) != nullptr;
    if (!bass->isNew) {
        PlaceOf(bass, kBassPlugin) = PlaceOf(bass, kBassPrepare) = nullptr;
        return bass;
    }
    for (const int old : {kBassOldOpen, kBassOldModule}) {  // they take other arguments now
        PlaceOf(bass, old + sizeof(void*)) = PlaceOf(bass, old);
        PlaceOf(bass, old) = nullptr;
    }
    for (const LibraryFunction& one : kBassNewFunctions) find(one);
    return bass;
}
REPLACE(0x62BAB0, 4, Bass_LoadLibrary, ecx, s0)

MusicLibrary* FMod_LoadLibrary(MusicLibrary* fmod, const char* file) {
    if (!Open(fmod, kFmodTable, file)) return fmod;
    for (const FmodFunction& one : kFmodFunctions) {
        void* const found = PlaceOf(fmod, one.place) = Find(fmod, one.name);
        FMod_CheckFunction(found, one.quoted);
    }
    return fmod;
}
REPLACE(0x62DC90, 4, FMod_LoadLibrary, ecx, s0)
}  // namespace pvzre
