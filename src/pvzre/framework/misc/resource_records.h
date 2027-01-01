#pragma once
// The list of pictures, sounds and fonts and its groups: how they lie in memory (re/resources.md).
#include "layout.h"
#include "framework/graphics/picture_record.h"
#include "framework/misc/map_records.h"

namespace pvzre {
struct XmlParser;
enum class ResourceKind : int { Picture, Sound, Font };
struct PictureRef { void* shared; void* own; bool ownsIt; };  // of several users, or of this one alone
struct Resource {
    const void* table;
    ResourceKind kind;
    Text id, group, path;
    misc::Map<Text> attributes;
    bool madeByProgram;  // nothing to load
};
struct PictureResource : Resource {
    alignas(4) PictureRef picture;
    alignas(4) Text alphaPath, alphaGridPath, variant;
    bool findsAlpha, palette, bits4444, bits8888, onCard, dropsBits, divides;
    int rows, columns;
    std::uint32_t alphaColor;
    graphics::AnimInfo animation;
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
    alignas(4) misc::AnyMap loadedGroups;  // names
    ResourceMap pictures, sounds, fonts;
    XmlParser* xml;
    Text error;
    bool failed;
    std::uint8_t* program;
    Text group, folder, prefix;  // for what is read now
    bool allowsMissing, replaces, wasThere;
    alignas(4) misc::AnyMap groups;        // from names to ResourceList
    ResourceList* list;          // the group that is read or loaded
    ResourcePlace next;
};
static_assert(In32Bits(offsetof(ResourceManager, xml) == 0x84 && offsetof(ResourceManager, program) == 0xA8 && offsetof(ResourceManager, folder) == 0xC8));
static_assert(In32Bits(offsetof(ResourceManager, allowsMissing) == 0x100 && offsetof(ResourceManager, list) == 0x124 && offsetof(ResourceManager, next) == 0x128));
}  // namespace pvzre
