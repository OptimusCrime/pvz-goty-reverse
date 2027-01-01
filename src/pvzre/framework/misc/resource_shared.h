#pragma once
// The list of pictures, sounds and fonts and its groups (re/resources.md).
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/misc/parse_elements.h"
#include "framework/misc/parse_shared.h"

namespace pvzre {
enum class ResourceKind : int { Picture, Sound, Font };
struct PictureRef { void* shared; void* own; bool ownsIt; };  // of several users, or of this one alone
struct Resource {
    void* table;
    ResourceKind kind;
    Text id, group, path;
    misc::TextMap attributes;
    bool madeByProgram;  // nothing to load
};
struct PictureResource : Resource {
    alignas(4) PictureRef picture;
    alignas(4) Text alphaPath, alphaGridPath, variant;
    bool findsAlpha, palette, bits4444, bits8888, onCard, dropsBits, divides;
    int rows, columns;
    std::uint32_t alphaColor;
    int animation[0x40 / 4];     // kind, delay, cells ...
};
struct SoundResource : Resource { alignas(4) int sound; double volume; int pan; };
struct FontResource : Resource {
    alignas(4) void* font; void* picture;
    Text picturePath, tags;
    bool ofWindows, bold, italic, underlined, shadow;
    int size;
};
static_assert(In32Bits(sizeof(PictureResource) == 0x134 && sizeof(SoundResource) == 0x98 && sizeof(FontResource) == 0xCC));
static_assert(In32Bits(offsetof(PictureResource, alphaPath) == 0x8C && offsetof(PictureResource, rows) == 0xE8 && offsetof(SoundResource, volume) == 0x88 && offsetof(FontResource, size) == 0xC8));

struct ResourceNode { ResourceNode *next, *before; Resource* resource; };
struct ResourceList { void* owner; int unused[4]; ResourceNode* end; int count; };
struct ResourcePlace { void* owner; ResourceNode* node; };
using ResourceMap = misc::Map<Resource*>;
struct ResourceManager {
    void* table;
    alignas(4) char loadedGroups[0x20];
    ResourceMap pictures, sounds, fonts;
    XmlParser* xml;
    Text error;
    bool failed;
    std::uint8_t* program;
    Text group, folder, prefix;  // for what is read now
    bool allowsMissing, replaces, wasThere;
    alignas(4) char groups[0x20];
    ResourceList* list;          // the group that is read or loaded
    ResourcePlace next;
};
static_assert(In32Bits(offsetof(ResourceManager, xml) == 0x84 && offsetof(ResourceManager, program) == 0xA8 && offsetof(ResourceManager, folder) == 0xC8));
static_assert(In32Bits(offsetof(ResourceManager, allowsMissing) == 0x100 && offsetof(ResourceManager, list) == 0x124 && offsetof(ResourceManager, next) == 0x128));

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
