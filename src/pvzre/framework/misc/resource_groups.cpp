// The manager of pictures, sounds and fonts: making, emptying, counting, looking up (re/resources.md).
#include "framework/tables/file_tables.h"
#include "framework/tables/sound_tables.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/containers/game_errors.h"
#include "framework/misc/resource_shared.h"
#include "framework/tables/our_file_tables.h"

namespace pvzre {  // written elsewhere
struct Resource; namespace definitions { Resource* ResourceRecord_Construct(Resource* record); }
struct Resource; namespace definitions { void ResourceRecord_Destruct(Resource* record); }
}  // namespace pvzre

namespace pvzre {
using namespace misc;
void ResourceManager_Destruct(ResourceManager* manager);
void ResourceManager_DeleteMapAll(ResourceManager* manager, ResourceMap* map);
bool ResourceManager_ReplaceImage(ResourceManager* manager, const Text* id, void* picture);
namespace {
struct LoadedPlace { void* owner; void* node; };
inline void LoadedGroups_Construct(void* set) { return Same<void>(containers::StringSet_ConstructAlone, set); }
inline void LoadedGroups_Destruct(void* set) { return Same<void>(containers::StringSet_FreeAll, set); }
inline LoadedPlace* LoadedGroups_Find(void* set, LoadedPlace* result, const Text* name) { return Same<LoadedPlace*>(containers::StringSet_Find, set, result, name); }
inline void LoadedGroups_Erase(void* set, const Text* name) { return Same<void>(containers::StringSet_EraseKey, set, name); }
inline void Resources_Construct(ResourceMap* map) { return Same<void>(containers::ResourceMap_ConstructAlone, map); }
inline void Resources_Destruct(ResourceMap* map) { return Same<void>(containers::ResourceMap_FreeAll, map); }
inline void Resources_Clear(ResourceMap* map) { return Same<void>(containers::ResourceMap_Clear, map); }
inline void Groups_Construct(void* map, const void* order, const void* room) { return Same<void>(containers::StringListMap_Construct, map, order, room); }
inline void Groups_Destruct(void* map) { return Same<void>(containers::StringListMap_FreeAll, map); }
inline void Resource_Destruct(Resource* resource) { return Same<void>(definitions::ResourceRecord_Destruct, resource); }
inline void Resource_Construct(Resource* resource) { return Same<void>(definitions::ResourceRecord_Construct, resource); }

template <class T> T* FindIn(const ResourceMap& map, const Text& id) {
    const auto* const node = map.Find(id);
    return node ? static_cast<T*>(node->value) : nullptr;
}
}  // namespace

FontResource* ResourceManager_ConstructFontRes(FontResource* font) {
    Resource_Construct(font);
    font->table = kFontResourceTable;
    String_ConstructEmpty(&font->picturePath);
    String_ConstructEmpty(&font->tags);
    font->kind = ResourceKind::Font;
    return font;
}
REPLACE(0x60A110, 0, ResourceManager_ConstructFontRes, ecx)
SoundResource* ResourceManager_DeleteSoundRes(SoundResource* sound, int flags) {
    Resource_Destruct(sound);
    if (flags & 1) Library_Delete(sound);
    return sound;
}
REPLACE(0x60A160, 4, ResourceManager_DeleteSoundRes, ecx, s0)
FontResource* ResourceManager_DeleteFontRes(FontResource* font, int flags) {
    String_Free(&font->tags);
    String_Free(&font->picturePath);
    Resource_Destruct(font);
    if (flags & 1) Library_Delete(font);
    return font;
}
REPLACE(0x60A190, 4, ResourceManager_DeleteFontRes, ecx, s0)

// Letting go of what was loaded; the record stays.
void ResourceManager_FreeImageRes(PictureResource* picture) { PictureRef_Release(&picture->picture); }
REPLACE_VOID(0x60A1E0, 0, ResourceManager_FreeImageRes, ecx)
void ResourceManager_FreeSoundRes(SoundResource* sound) {
    constexpr int kSounds = 0x514;
    if (sound->sound >= 0) CallVirtual(*reinterpret_cast<void**>(GameVariable<std::uint8_t*>(0x731CDC) + kSounds), &SoundManagerTable::ReleaseSound, sound->sound);
    sound->sound = kNoSound;
}
REPLACE_VOID(0x60A200, 0, ResourceManager_FreeSoundRes, ecx)
void ResourceManager_FreeFontRes(FontResource* font) {
    Delete(font->font);
    font->font = nullptr;
    Delete(font->picture);
    font->picture = nullptr;
}
REPLACE_VOID(0x60A250, 0, ResourceManager_FreeFontRes, ecx)

ResourceManager* ResourceManager_Construct(ResourceManager* manager, void* program) {
    manager->table = kResourceManagerTable;
    LoadedGroups_Construct(&manager->loadedGroups);
    Resources_Construct(&manager->pictures);
    Resources_Construct(&manager->sounds);
    Resources_Construct(&manager->fonts);
    for (Text* text : {&manager->error, &manager->group, &manager->folder, &manager->prefix}) String_ConstructEmpty(text);
    char order[4], room[4];
    Groups_Construct(&manager->groups, order, room);
    manager->next = {};
    manager->program = static_cast<std::uint8_t*>(program);
    manager->failed = false;
    manager->xml = nullptr;
    manager->allowsMissing = manager->replaces = false;
    manager->list = nullptr;
    return manager;
}
REPLACE(0x60A2E0, 4, ResourceManager_Construct, ecx, s0)
ResourceManager* ResourceManager_Delete(ResourceManager* manager, int flags) {
    ResourceManager_Destruct(manager);
    if (flags & 1) Library_Delete(manager);
    return manager;
}
REPLACE(0x60A470, 4, ResourceManager_Delete, ecx, s0)
void ResourceManager_FreeSet60a4a0(ResourceMap* map) {
    Resources_Destruct(map);
    Library_Delete(map->owner);
}
REPLACE_VOID(0x60A4A0, 0, ResourceManager_FreeSet60a4a0, ecx)
void ResourceManager_FreeMap60a500(misc::AnyMap* groups) {
    Groups_Destruct(groups);
    Library_Delete(groups->owner);
}
REPLACE_VOID(0x60A500, 0, ResourceManager_FreeMap60a500, ecx)
void ResourceManager_Destruct(ResourceManager* manager) {
    manager->table = kResourceManagerTable;
    for (ResourceMap* map : {&manager->pictures, &manager->sounds, &manager->fonts}) ResourceManager_DeleteMapAll(manager, map);
    ResourceManager_FreeMap60a500(&manager->groups);
    for (Text* text : {&manager->prefix, &manager->folder, &manager->group, &manager->error}) String_Free(text);
    for (ResourceMap* map : {&manager->fonts, &manager->sounds, &manager->pictures}) ResourceManager_FreeSet60a4a0(map);
    LoadedGroups_Destruct(&manager->loadedGroups);
    Library_Delete(manager->loadedGroups.owner);
}
REPLACE_VOID(0x60A570, 0, ResourceManager_Destruct, ecx)

bool ResourceManager_IsGroupLoaded(ResourceManager* manager, const Text* group) {
    LoadedPlace place;
    return LoadedGroups_Find(&manager->loadedGroups, &place, group)->node != manager->loadedGroups.end;
}
REPLACE(0x60A750, 4, ResourceManager_IsGroupLoaded, ecx, s0)
void ResourceManager_DeleteMapAll(ResourceManager*, ResourceMap* map) {
    for (auto* at = map->First(); at != map->end; at = at->Next()) {
        CallVirtual(at->value, &ResourceTable::FreeContents);
        Delete(at->value);
    }
    Resources_Clear(map);
}
REPLACE_VOID(0x60A7B0, 4, ResourceManager_DeleteMapAll, ecx, s0)
void ResourceManager_DeleteResourcesOfMap(ResourceManager*, ResourceMap* map, const Text* group) {
    for (auto* at = map->First(); at != map->end; at = at->Next())
        if (Length(*group) == 0 || Equal(at->value->group, Letters(*group))) CallVirtual(at->value, &ResourceTable::FreeContents);
}
REPLACE_VOID(0x60A850, 8, ResourceManager_DeleteResourcesOfMap, ecx, s0, s1)
void ResourceManager_DeleteResources(ResourceManager* manager, const Text* group) {
    for (ResourceMap* map : {&manager->pictures, &manager->sounds, &manager->fonts}) CallVirtual(manager, &ResourceManagerTable::DeleteResourcesOfMap, map, group);
    LoadedGroups_Erase(&manager->loadedGroups, group);
}
REPLACE_VOID(0x60A8E0, 4, ResourceManager_DeleteResources, ecx, s0)

Text* ResourceManager_GetErrorText(ResourceManager* manager, Text* result) { return String_Copy(result, &manager->error); }
REPLACE(0x60A970, 4, ResourceManager_GetErrorText, ecx, s0)
bool ResourceManager_HadError(ResourceManager* manager) { return manager->failed; }
REPLACE(0x60A9B0, 0, ResourceManager_HadError, ecx)

int ResourceManager_CountResources(ResourceManager*, const Text* group, ResourceMap* map) {
    if (Length(*group) == 0) return static_cast<int>(map->count);
    int count = 0;
    for (auto* at = map->First(); at != map->end; at = at->Next())
        if (Equal(at->value->group, Letters(*group)) && !at->value->madeByProgram) ++count;
    return count;
}
REPLACE(0x60F270, 8, ResourceManager_CountResources, ecx, s0, s1)
int ResourceManager_CountImages(ResourceManager* manager, const Text* group) { return ResourceManager_CountResources(manager, group, &manager->pictures); }
REPLACE(0x60F320, 4, ResourceManager_CountImages, ecx, s0)
int ResourceManager_CountSounds(ResourceManager* manager, const Text* group) { return ResourceManager_CountResources(manager, group, &manager->sounds); }
REPLACE(0x60F340, 4, ResourceManager_CountSounds, ecx, s0)
int ResourceManager_CountFonts(ResourceManager* manager, const Text* group) { return ResourceManager_CountResources(manager, group, &manager->fonts); }
REPLACE(0x60F360, 4, ResourceManager_CountFonts, ecx, s0)
int ResourceManager_CountAll(ResourceManager* manager, const Text* group) {
    return ResourceManager_CountImages(manager, group) + ResourceManager_CountSounds(manager, group) + ResourceManager_CountFonts(manager, group);
}
REPLACE(0x60F380, 4, ResourceManager_CountAll, ecx, s0)

// By name; what is not there yet is loaded, unless the program makes it.
PictureRef* ResourceManager_GetImage(ResourceManager* manager, PictureRef* result, const Text* id) {
    auto* const picture = FindIn<PictureResource>(manager->pictures, *id);
    if (!picture) return PictureRef_Construct(result, nullptr);
    if (!PictureOf(picture->picture) && (picture->madeByProgram || !CallVirtual(manager, &ResourceManagerTable::LoadImage, picture))) return PictureRef_Construct(result, nullptr);
    return PictureRef_ConstructCopy(result, &picture->picture);
}
REPLACE(0x60E570, 8, ResourceManager_GetImage, ecx, s0, s1)
void* ResourceManager_GetOrLoadFont(ResourceManager* manager, const Text* id) {
    auto* const font = FindIn<FontResource>(manager->fonts, *id);
    if (!font) return nullptr;
    if (!font->font && (font->madeByProgram || !CallVirtual(manager, &ResourceManagerTable::LoadFont, font))) return nullptr;
    return font->font;
}
REPLACE(0x60EF40, 4, ResourceManager_GetOrLoadFont, ecx, s0)
void* ResourceManager_GetFont(ResourceManager* manager, const Text* id) {
    auto* const font = FindIn<FontResource>(manager->fonts, *id);
    return font ? font->font : nullptr;
}
REPLACE(0x60F3C0, 4, ResourceManager_GetFont, ecx, s0)

// For the program's own variables: what is not there is an error, except for what the program makes itself (and only if the manager allows that).
namespace {
constexpr std::uint32_t kNoPicture = 0x701D90, kNoSoundThere = 0x701DB0, kNoFont = 0x701DD0;  // "... resource not found: %s"
constexpr std::uint32_t kResourceErrorTable = 0x702028, kResourceErrorKind = 0x70C62C;
void ThrowMissing(ResourceManager* manager, std::uint32_t pattern, const Text* id) {
    FailWith(manager, pattern, Letters(*id));
    containers::ThrowError(Letters(manager->error), kResourceErrorTable, kResourceErrorKind);
}
bool MayBeMissing(const ResourceManager* manager, const Resource* resource) { return resource && manager->allowsMissing && resource->madeByProgram; }
}  // namespace
PictureRef* ResourceManager_GetImageThrow(ResourceManager* manager, PictureRef* result, const Text* id) {
    const auto* const picture = FindIn<PictureResource>(manager->pictures, *id);
    if (picture && (picture->picture.own || PictureOf(picture->picture))) return PictureRef_ConstructCopy(result, &picture->picture);
    if (!MayBeMissing(manager, picture)) ThrowMissing(manager, kNoPicture, id);
    return PictureRef_Construct(result, nullptr);
}
REPLACE(0x60F420, 8, ResourceManager_GetImageThrow, ecx, s0, s1)
int ResourceManager_GetSoundThrow(ResourceManager* manager, const Text* id) {
    const auto* const sound = FindIn<SoundResource>(manager->sounds, *id);
    if (sound && sound->sound != kNoSound) return sound->sound;
    if (!MayBeMissing(manager, sound)) ThrowMissing(manager, kNoSoundThere, id);
    return kNoSound;
}
REPLACE(0x60F670, 4, ResourceManager_GetSoundThrow, ecx, s0)
void* ResourceManager_GetFontThrow(ResourceManager* manager, const Text* id) {
    const auto* const font = FindIn<FontResource>(manager->fonts, *id);
    if (font && font->font) return font->font;
    if (!MayBeMissing(manager, font)) ThrowMissing(manager, kNoFont, id);
    return nullptr;
}
REPLACE(0x60F800, 4, ResourceManager_GetFontThrow, ecx, s0)

bool ResourceManager_DeleteImage(ResourceManager* manager, const Text* id) { return ResourceManager_ReplaceImage(manager, id, nullptr); }
REPLACE(0x60E550, 4, ResourceManager_DeleteImage, ecx, s0)
bool ResourceManager_ReplaceImage(ResourceManager* manager, const Text* id, void* picture) {
    auto* const resource = FindIn<PictureResource>(manager->pictures, *id);
    if (!resource) return false;
    CallVirtual(resource, &ResourceTable::FreeContents);
    PictureRef_AssignOwn(&resource->picture, picture);
    resource->picture.ownsIt = true;
    return true;
}
REPLACE(0x60F990, 8, ResourceManager_ReplaceImage, ecx, s0, s1)
}  // namespace pvzre
