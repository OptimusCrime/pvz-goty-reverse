// Loading a group of the list, one entry after another (re/resources.md, "Groups").
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "game/definitions/group_shared.h"

namespace pvzre {  // written elsewhere
struct Program; void SexyAppBase_ResourceError(Program* program, bool ends);
struct ResourceManager; bool ResourceManager_HadError(ResourceManager* manager);
struct ResourceManager; bool ResourceManager_IsGroupLoaded(ResourceManager* manager, const Text* group);
}  // namespace pvzre

namespace pvzre {
namespace definitions {
inline bool ResourceManager_IsGroupLoaded(ResourceManager* manager, const Text* group) { return pvzre::ResourceManager_IsGroupLoaded(reinterpret_cast<pvzre::ResourceManager*>(manager), group); }
inline bool ResourceManager_HadError(ResourceManager* manager) { return pvzre::ResourceManager_HadError(reinterpret_cast<pvzre::ResourceManager*>(manager)); }
inline void SexyAppBase_ResourceError(App* app, bool ends) { return Same<void>(static_cast<void (*)(Program*, bool)>(pvzre::SexyAppBase_ResourceError), app, ends); }
inline void* GroupSet_FindOrInsert(void* result, void* set, const Text* name) { return Same<void*>(containers::GameStringSet_Add, set, result, name); }

namespace {
enum ManagerCall { kManagerLoadNext = 0x30, kManagerBegin = 0x38 };
constexpr int kNoSound = -1;

// Is it there already? The program's own pictures have no file at all.
bool IsThere(ResourceRecord* record) {
    if (record->fromProgram) return true;
    switch (record->kind) {
        case ResourceKind::Picture: {
            PictureRecord* const picture = static_cast<PictureRecord*>(record);
            picture->purgesBits = false;
            return SharedImageRef_GetImage(&picture->picture) != nullptr;
        }
        case ResourceKind::Sound: return static_cast<SoundRecord*>(record)->sound != kNoSound;
        case ResourceKind::Font: return static_cast<FontRecord*>(record)->font != nullptr;
    }
    return false;
}
}  // namespace

// Fetches the next entry of the group that is not there yet. False at its end or after a fault.
bool Pictures_LoadNext(ResourceManager* manager) {
    while (manager->next != manager->group->end && IsThere(manager->next->record)) manager->next = manager->next->next;
    if (manager->next == manager->group->end) return false;
    ResourceRecord* const record = manager->next->record;
    if (!CallVirtual<bool>(manager, kManagerLoadNext)) return false;
    if (record->kind == ResourceKind::Picture) {
        if (PictureUse* picture = SharedImageRef_GetAsMemoryImage(&static_cast<PictureRecord*>(record)->picture)) picture->flags |= kNamedByDefinition;
    }
    return true;
}
REPLACE(0x521790, 0, Pictures_LoadNext, esi)

// The whole group, once: then the variables of the program get its pictures, sounds and fonts, and its name is kept. A fault ends the game.
bool Pictures_LoadGroup(ResourceManager* manager, const Text* group) {
    using Assign = bool (*)(ResourceManager*, const char*);
    if (ResourceManager_IsGroupLoaded(manager, group)) return true;
    CallVirtual<void>(manager, kManagerBegin, group);
    while (!TheApp().ended && Pictures_LoadNext(manager)) {}
    if (TheApp().ended) return false;
    const Assign assign = GameVariable<const Assign>(0x731C88);
    if (ResourceManager_HadError(manager) || (assign && !assign(manager, CharactersOf(*group)))) {
        SexyAppBase_ResourceError(&TheApp(), true);
        return false;
    }
    char added[12];
    GroupSet_FindOrInsert(added, &manager->loadedGroups, group);
    return true;
}
REPLACE(0x5215C0, 0, Pictures_LoadGroup, eax, edi)
}  // namespace definitions
}  // namespace pvzre
