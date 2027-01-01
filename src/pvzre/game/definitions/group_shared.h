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
struct ResourceRecord {
    const void* table;                        // 0x0
    ResourceKind kind;                        // 0x4
    Text id;                                  // 0x8
    Text group;                               // 0x24
    Text path;                                // 0x40
    void* attributes;                         // 0x5c: a map of the original's
    char unknown60[0x1c];
    bool fromProgram;                         // 0x7c
};
struct NumberList { int* items; int* end; int* roomEnd; };
struct CellMovement { int kind, cells, delay; NumberList lists[4]; };  // of a picture whose cells are shown one after another
struct PictureRecord : ResourceRecord {
    SharedPicture picture;                    // 0x80
    Text alphaPicture;                        // 0x8c
    Text alphaGrid;                           // 0xa8
    Text variant;                             // 0xc4
    char unknownE0[0x1];
    bool purgesBits;                          // 0xe1
    char unknownE2[0x12];
    CellMovement cells;                       // 0xf4
    char unknown130[0x4];
};
struct SoundRecord : ResourceRecord { int sound; };
struct FontRecord : ResourceRecord { void* font; };
static_assert(In32Bits(sizeof(ResourceRecord) == 0x80 && sizeof(PictureRecord) == 0x134));

struct RecordNode { RecordNode* next; RecordNode* before; ResourceRecord* record; };
struct GroupList { void* self; char unknown[0x10]; RecordNode* end; };
struct ResourceManager {
    void* table;                              // 0x0
    int loadedGroups;                         // 0x4: a set of names
    char unknown8[0x1c];
    int pictures;                             // 0x24: a map from name to record
    char unknown28[0xfc];
    GroupList* group;                         // 0x124: the one that is being loaded
    char unknown128[0x4];
    RecordNode* next;                         // 0x12c
    char unknown130[0x4];
};
static_assert(In32Bits(sizeof(ResourceManager) == 0x134));
inline ResourceManager* Resources() { return static_cast<ResourceManager*>(TheApp().resources); }

void Resources_EnterPicture(ResourceManager* manager, const Text* name, const SharedPicture* picture);
PictureRecord* PictureRecord_Construct(PictureRecord* record);
bool Resources_LoadGroupByName(ResourceManager* manager, const char* group);
}  // namespace definitions
}  // namespace pvzre
