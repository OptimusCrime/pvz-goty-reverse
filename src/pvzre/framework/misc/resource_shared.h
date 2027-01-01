#pragma once
// The list of pictures, sounds and fonts and its groups (re/resources.md).
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/misc/parse_elements.h"
#include "framework/misc/parse_shared.h"
#include "framework/misc/resource_records.h"

namespace pvzre {

bool ResourceManager_Fail(ResourceManager* manager, const Text* error);
bool ResourceManager_HadError(ResourceManager* manager);
Text* ResourceManager_GetErrorText(ResourceManager* manager, Text* result);
void* ResourceManager_GetFont(ResourceManager* manager, const Text* id);
Text* Text_FormatFrom(Text* result, const char* pattern, const void* values);

namespace misc {
// Places in the manager's table of functions.
namespace manage { constexpr int Common = 0, Sound = 4, Picture = 8, Font = 0xC, Defaults = 0x10, Group = 0x14, FreeMap = 0x1C, LoadPicture = 0x20, LoadFont = 0x24, LoadSound = 0x28, LoadNext = 0x30, Loaded = 0x34, Start = 0x38; }
constexpr int kDeleteIt = 0, kFreeIt = 4;  // in the tables of the records; deleting is first for most things
constexpr int kNoSound = -1;
inline Text* Attributes_Named(TextMap* map, const Text* key) { return Same<Text*>(containers::StringMap_FindOrAdd, map, key); }
inline ResourceList* Groups_Named(void* groups, const Text* name) { return Same<ResourceList*>(containers::StringListMap_FindOrAdd, groups, name); }
inline PictureRef* PictureRef_Construct(PictureRef* ref, void* picture) { return Same<PictureRef*>(graphics::SharedImageRef_ConstructFromImage, ref, picture); }
inline PictureRef* PictureRef_ConstructCopy(PictureRef* ref, const PictureRef* from) { return Same<PictureRef*>(graphics::SharedImageRef_ConstructCopy, ref, from); }
inline void PictureRef_Assign(PictureRef* ref, const PictureRef* from) { return Same<void>(graphics::SharedImageRef_Assign, ref, from); }
inline void PictureRef_AssignOwn(PictureRef* ref, void* picture) { return Same<void>(graphics::SharedImageRef_AssignImage, ref, picture); }
inline void PictureRef_Release(PictureRef* ref) { return Same<void>(graphics::SharedImageRef_Release, ref); }
inline void* PictureOf(const PictureRef& ref) { return ref.shared ? *static_cast<void**>(ref.shared) : nullptr; }

template <class T> void Delete(T* object) { if (object) CallVirtual<void*>(object, kDeleteIt, 1); }
// A complaint with texts put into it.
template <class... Values> bool FailWith(ResourceManager* manager, std::uint32_t pattern, Values... values) {
    const char* const row[] = {values...};
    LocalText error([&](Text* t) { Text_FormatFrom(t, GameText(pattern), row); });
    return ResourceManager_Fail(manager, &error);
}
inline bool Fail(ResourceManager* manager, std::uint32_t message) {
    LocalText error(GameText(message));
    return ResourceManager_Fail(manager, &error);
}
// A complaint about a word in quotes.
inline bool Refuse(ResourceManager* manager, std::uint32_t message, const Text& word) {
    LocalText start([&](Text* t) { String_ConcatLetters(t, GameText(message), &word); });
    LocalText error([&](Text* t) { String_Concat(t, &start, "'"); });
    return ResourceManager_Fail(manager, &error);
}
}  // namespace misc
}  // namespace pvzre
