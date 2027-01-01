#pragma once
// The list of pictures, sounds and fonts, and its groups (re/resources.md).
#include "layout.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/misc/resource_records.h"
#include "game/definitions/definition_shared.h"

namespace pvzre {
namespace definitions {
inline void SharedImageRef_ConstructEmpty(PictureRef* shared) { return Same<void>(static_cast<graphics::SharedImageRef* (*)(graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_ConstructEmpty), shared); }
inline void SharedImageRef_Destruct(PictureRef* shared) { return Same<void>(static_cast<void (*)(graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_Destruct), shared); }
inline void SharedImageRef_Assign(PictureRef* shared, const PictureRef* from) { return Same<void>(static_cast<graphics::SharedImageRef* (*)(graphics::SharedImageRef*, const graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_Assign), shared, from); }
inline PictureUse* SharedImageRef_GetAsMemoryImage(const PictureRef* shared) { return Same<PictureUse*>(static_cast<graphics::Image* (*)(const graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_GetAsMemoryImage), shared); }
inline void* SharedImageRef_GetImage(const PictureRef* shared) { return Same<void*>(static_cast<graphics::Image* (*)(const graphics::SharedImageRef*)>(pvzre::graphics::SharedImageRef_GetImage), shared); }
// A place for one: whoever fills it makes it, it lets go at the end.
struct PictureHold {
    PictureHold() {}
    ~PictureHold() { SharedImageRef_Destruct(&shared); }
    PictureHold(const PictureHold&) = delete;
    PictureUse* Get() const { return SharedImageRef_GetAsMemoryImage(&shared); }
    PictureRef shared{};  // empty, so that nothing is let go if nobody fills it
};

inline ResourceManager* Resources() { return TheApp().resources; }

void Resources_EnterPicture(ResourceManager* manager, const Text* name, const PictureRef* picture);
PictureResource* PictureRecord_Construct(PictureResource* record);
bool Resources_LoadGroupByName(ResourceManager* manager, const char* group);
}  // namespace definitions
}  // namespace pvzre
