#pragma once
// The list of pictures, sounds and fonts, and its groups (re/resources.md).
#include "layout.h"
#include "framework/graphics/graphics_functions.h"
#include "game/definitions/definition_shared.h"

namespace pvzre {
namespace definitions {
// A picture counted by those who use it, or one of its own.
struct SharedPicture {
    struct Counted { void* picture; int users; }* counted;
    void* own;
    bool owned;
};
inline void SharedImageRef_ConstructEmpty(SharedPicture* shared) { return Same<void>(static_cast<graphics::SharedImageRef* (*)(graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_ConstructEmpty), shared); }
inline void SharedImageRef_Destruct(SharedPicture* shared) { return Same<void>(static_cast<void (*)(graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_Destruct), shared); }
inline void SharedImageRef_Assign(SharedPicture* shared, const SharedPicture* from) { return Same<void>(static_cast<graphics::SharedImageRef* (*)(graphics::SharedImageRef*, const graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_Assign), shared, from); }
inline PictureUse* SharedImageRef_GetAsMemoryImage(const SharedPicture* shared) { return Same<PictureUse*>(static_cast<graphics::Image* (*)(const graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_GetAsMemoryImage), shared); }
inline void* SharedImageRef_GetImage(const SharedPicture* shared) { return Same<void*>(static_cast<graphics::Image* (*)(const graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_GetImage), shared); }
// A place for one: whoever fills it makes it, it lets go at the end.
struct PictureHold {
    PictureHold() {}
    ~PictureHold() { SharedImageRef_Destruct(&shared); }
    PictureHold(const PictureHold&) = delete;
    PictureUse* Get() const { return SharedImageRef_GetAsMemoryImage(&shared); }
    SharedPicture shared;
};

enum class ResourceKind : int { Picture = 0, Sound = 1, Font = 2 };
struct ResourceRecord { union { char all[0x80];
    const void* table;
    AT(0x04, ResourceKind, kind);
    AT(0x08, Text, id);
    AT(0x24, Text, group);
    AT(0x40, Text, path);
    AT(0x5C, void*, attributes);  // a map of the original's
    AT(0x7C, bool, fromProgram);
}; };
struct NumberList { int* items; int* end; int* roomEnd; };
struct CellMovement { int kind, cells, delay; NumberList lists[4]; };  // of a picture whose cells are shown one after another
struct PictureRecord : ResourceRecord { union { char more[0xB4];
    SharedPicture picture;
    AT(0x8C - 0x80, Text, alphaPicture);
    AT(0xA8 - 0x80, Text, alphaGrid);
    AT(0xC4 - 0x80, Text, variant);
    AT(0xE1 - 0x80, bool, purgesBits);
    AT(0xF4 - 0x80, CellMovement, cells);
}; };
struct SoundRecord : ResourceRecord { int sound; };
struct FontRecord : ResourceRecord { void* font; };
static_assert(In32Bits(sizeof(ResourceRecord) == 0x80 && sizeof(PictureRecord) == 0x134));

struct RecordNode { RecordNode* next; RecordNode* before; ResourceRecord* record; };
struct GroupList { void* self; char unknown[0x10]; RecordNode* end; };
struct ResourceManager { union { char all[0x134];
    void* table;
    AT(0x04, int, loadedGroups);  // a set of names
    AT(0x24, int, pictures);      // a map from name to record
    AT(0x124, GroupList*, group);  // the one that is being loaded
    AT(0x12C, RecordNode*, next);
}; };
inline ResourceManager* Resources() { return static_cast<ResourceManager*>(TheApp().resources); }

void Resources_EnterPicture(ResourceManager* manager, const Text* name, const SharedPicture* picture);
PictureRecord* PictureRecord_Construct(PictureRecord* record);
bool Resources_LoadGroupByName(ResourceManager* manager, const char* group);
}  // namespace definitions
}  // namespace pvzre
