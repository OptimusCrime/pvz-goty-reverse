// Finding a sound: the places and endings that are tried (re/framework_sound.md).
#include "framework/tables/sound_tables.h"
#include "framework/sound/sound_files.h"

namespace pvzre {
bool DSoundManager_LoadWav(SoundManager* manager, int sound, const Text* name);
bool DSoundManager_LoadAu(SoundManager* manager, int sound, const Text* name);
bool DSoundManager_LoadOgg(SoundManager* manager, int sound, const Text* name);
bool DSoundManager_LoadWithFMod(SoundManager* manager, int sound, const Text* name);
bool DSoundManager_CacheAsFile(SoundManager* manager, int sound, const Text* path, const Text* from);
bool DSoundManager_WriteToCache(SoundManager* manager, int sound, const Text* name);
bool DSoundManager_ReadFromCache(SoundManager* manager, int sound, const Text* name);

namespace {
bool IsWholePath(const Text& name) {  // from the root of a disk, or too short to say
    const char* const letters = Letters(&name);
    return LengthOf(name) <= 2 || letters[0] == '\\' || letters[0] == '/' || letters[1] == ':';
}
}  // namespace

// Tried in this order: shared memory, the player's own copy, then the endings.
bool DSoundManager_LoadSound(SoundManager* manager, int sound, const Text* name) {
    if (static_cast<std::uint32_t>(sound) >= kSounds) return false;
    CallVirtual(manager, &SoundManagerTable::ReleaseSound, sound);
    if (!manager->device) return true;
    String_Assign(&manager->names[sound], name);
    TextCopy file(name);
    OwnText own("");
    if (DSoundManager_ReadFromCache(manager, sound, &file)) return true;
    if (!IsWholePath(file)) {
        {
            MadeText folder;
            AppData_GetFolder(&folder);
            NameWith cached(&folder, GameText(0x7020E0));
            MadeText path;
            String_ConcatText(&path, &cached, &file);
            NameWith wav(&path, kWavEnding);
            String_Assign(&own, &wav);
        }
        if (DSoundManager_LoadWav(manager, sound, &own)) {
            DSoundManager_WriteToCache(manager, sound, &file);
            return true;
        }
        MadeText folder;
        File_GetFolder(&folder, &own, false);
        File_MakeFolders(&folder);
    }
    const auto load = [&](auto loader, const char* ending) {
        NameWith whole(&file, ending);
        return loader(manager, sound, &whole);
    };
    if (load(DSoundManager_LoadWav, kWavEnding)) return true;
    const auto loadAndKeep = [&](auto loader, const char* ending) {
        if (!load(loader, ending)) return false;
        DSoundManager_WriteToCache(manager, sound, &file);
        NameWith whole(&file, ending);
        DSoundManager_CacheAsFile(manager, sound, &own, &whole);
        return true;
    };
    if (manager->hasFmod && loadAndKeep(DSoundManager_LoadWithFMod, kMp3Ending)) return true;
    return loadAndKeep(DSoundManager_LoadOgg, kOggEnding) || loadAndKeep(DSoundManager_LoadAu, kAuEnding);
}
REPLACE(0x629840, 8, DSoundManager_LoadSound, ecx, s0, s1)
}  // namespace pvzre
