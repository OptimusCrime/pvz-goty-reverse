// A picture several can hold (re/framework_textures.md, "A shared picture").
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
struct SharedImage { Image* image; int users; };
struct SharedImageRef { SharedImage* shared; Image* own; bool deletesOwn; };  // its own one comes first

namespace {
constexpr int kHasUnusedImages = 0x4AC;  // of the program: it lets go of them later

void Take(SharedImageRef* ref, SharedImage* shared) {
    ref->shared = shared;
    if (shared) ++shared->users;
}
}  // namespace

SharedImageRef* SharedImageRef_InitData(SharedImageRef* ref) {
    ref->shared = nullptr;
    ref->own = nullptr;
    return ref;
}
REPLACE(0x5BBF80, 0, SharedImageRef_InitData, ecx)

SharedImageRef* SharedImageRef_ConstructCopy(SharedImageRef* ref, const SharedImageRef* from) {
    Take(ref, from->shared);
    ref->own = from->own;
    ref->deletesOwn = false;
    return ref;
}
REPLACE(0x5BBFB0, 4, SharedImageRef_ConstructCopy, ecx, s0)

SharedImageRef* SharedImageRef_ConstructEmpty(SharedImageRef* ref) {
    ref->shared = nullptr;
    ref->own = nullptr;
    ref->deletesOwn = false;
    return ref;
}
REPLACE(0x5BC000, 0, SharedImageRef_ConstructEmpty, ecx)

SharedImageRef* SharedImageRef_ConstructFromImage(SharedImageRef* ref, SharedImage* shared) {
    Take(ref, shared);
    ref->own = nullptr;
    ref->deletesOwn = false;
    return ref;
}
REPLACE(0x5BC030, 4, SharedImageRef_ConstructFromImage, ecx, s0)

void SharedImageRef_Release(SharedImageRef* ref) {
    if (ref->deletesOwn && ref->own) CallVirtual<void*>(ref->own, kImageDelete, 1);
    ref->own = nullptr;
    if (ref->shared && --ref->shared->users == 0) reinterpret_cast<bool*>(g_program)[kHasUnusedImages] = true;
    ref->shared = nullptr;
}
REPLACE_VOID(0x5BC0A0, 0, SharedImageRef_Release, ecx)

void SharedImageRef_Destruct(SharedImageRef* ref) { SharedImageRef_Release(ref); }
REPLACE_VOID(0x5BC080, 0, SharedImageRef_Destruct, ecx)

SharedImageRef* SharedImageRef_Assign(SharedImageRef* ref, const SharedImageRef* from) {
    SharedImageRef_Release(ref);
    Take(ref, from->shared);
    return ref;
}
REPLACE(0x5BC130, 4, SharedImageRef_Assign, ecx, s0)

SharedImageRef* SharedImageRef_AssignShared(SharedImageRef* ref, SharedImage* shared) {
    SharedImageRef_Release(ref);
    ref->shared = shared;
    ++shared->users;
    return ref;
}
REPLACE(0x5BC170, 4, SharedImageRef_AssignShared, ecx, s0)

SharedImageRef* SharedImageRef_AssignImage(SharedImageRef* ref, Image* own) {
    SharedImageRef_Release(ref);
    ref->own = own;
    return ref;
}
REPLACE(0x5BC1B0, 4, SharedImageRef_AssignImage, ecx, s0)

Image* SharedImageRef_GetImage(const SharedImageRef* ref) { return ref->shared ? ref->shared->image : nullptr; }
REPLACE(0x5BC230, 0, SharedImageRef_GetImage, ecx)

Image* SharedImageRef_GetMemoryImage(const SharedImageRef* ref) { return ref->own ? ref->own : SharedImageRef_GetImage(ref); }
REPLACE(0x5BC200, 0, SharedImageRef_GetMemoryImage, ecx)

Image* SharedImageRef_GetAsMemoryImage(const SharedImageRef* ref) { return SharedImageRef_GetMemoryImage(ref); }
REPLACE(0x5BC1E0, 0, SharedImageRef_GetAsMemoryImage, ecx)
}  // namespace pvzre::graphics
