// Pictures in memory from beginning to end: making, copying, dropping what is not needed (re/framework_drawing.md, "A picture in memory").
#include <algorithm>
#include <cstring>

#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "framework/graphics/blit_memory.h"
#include "framework/library.h"

namespace pvzre {
inline void Image_Construct(MemoryPicture* picture) { return Same<void>(static_cast<graphics::Image* (*)(graphics::Image*)>(pvzre::graphics::Image_Construct), picture); }
inline void Image_ConstructCopy(MemoryPicture* picture, const MemoryPicture* other) { return Same<void>(static_cast<graphics::Image* (*)(graphics::Image*, const graphics::Image*)>(pvzre::graphics::Image_ConstructCopy), picture, other); }
inline void Image_Destruct(MemoryPicture* picture) { return Same<void>(static_cast<void (*)(graphics::Image*)>(pvzre::graphics::Image_Destruct), picture); }
struct Program; void SexyAppBase_AddMemoryImage(Program* program, void* picture);
inline void SexyAppBase_AddMemoryImage(void* app, MemoryPicture* picture) { return Same<void>(static_cast<void (*)(Program*, void*)>(pvzre::SexyAppBase_AddMemoryImage), app, picture); }
struct Program; void SexyAppBase_RemoveMemoryImage(Program* program, void* picture);
inline void SexyAppBase_RemoveMemoryImage(void* app, MemoryPicture* picture) { return Same<void>(static_cast<void (*)(Program*, void*)>(pvzre::SexyAppBase_RemoveMemoryImage), app, picture); }
struct Program; void SexyAppBase_Remove3DData(Program* program, void* picture);
inline void SexyAppBase_Remove3DData(void* app, MemoryPicture* picture) { return Same<void>(static_cast<void (*)(Program*, void*)>(pvzre::SexyAppBase_Remove3DData), app, picture); }
struct Program; bool SexyAppBase_Is3D(Program* program);
inline bool Blit_IsProgram3D(void* app) { return Same<bool>(SexyAppBase_Is3D, app); }

namespace {
constexpr GamePlace<void> kMemoryPictureTable{0x6FDDDC};

template <class T> T* CopyOf(const T* block, std::uint32_t count) {
    if (!block) return nullptr;
    T* const copy = NewBlock<T>(count);
    std::memcpy(copy, block, count * sizeof(T));
    return copy;
}
}  // namespace

void MemoryImage_Init(MemoryPicture* picture) {
    picture->bits = nullptr;
    picture->colours = nullptr;
    picture->numbers = nullptr;
    picture->native = nullptr;
    picture->runs = picture->addedRuns = nullptr;
    picture->hasClearPixels = picture->isPartlyClear = picture->isChanged = picture->isModeForced = picture->changesOften = false;
    picture->texture = nullptr;
    picture->flags = 0;
    picture->changes = 0;
    picture->dropsBits = picture->wantsColours = false;
    SexyAppBase_AddMemoryImage(picture->app, picture);
}
REPLACE_VOID(0x5AC3A0, 0, MemoryImage_Init, ecx)

MemoryPicture* MemoryImage_ConstructForApp(MemoryPicture* picture, void* app) {
    Image_Construct(picture);
    picture->table = kMemoryPictureTable;
    picture->app = app;
    MemoryImage_Init(picture);
    return picture;
}
REPLACE(0x5ABE60, 4, MemoryImage_ConstructForApp, ecx, s0)

MemoryPicture* MemoryImage_ConstructForThisApp(MemoryPicture* picture) { return MemoryImage_ConstructForApp(picture, g_newRecordsApp); }
REPLACE(0x5ABDC0, 0, MemoryImage_ConstructForThisApp, ecx)

// All that was worked out is copied too, except the texture.
MemoryPicture* MemoryImage_ConstructCopy(MemoryPicture* picture, MemoryPicture* other) {
    Image_ConstructCopy(picture, other);
    picture->table = kMemoryPictureTable;
    picture->changes = other->changes;
    picture->texture = nullptr;
    picture->flags = other->flags;
    picture->hasClearPixels = other->hasClearPixels;
    picture->isPartlyClear = other->isPartlyClear;
    picture->changesOften = other->changesOften;
    picture->dropsBits = other->dropsBits;
    picture->wantsColours = other->wantsColours;
    picture->isChanged = other->isChanged;
    picture->app = other->app;

    const bool madeBits = !other->bits && !other->colours;
    if (madeBits) CallVirtual(other, &MemoryPictureTable::GetBits);
    const std::uint32_t count = picture->width * picture->height;
    picture->bits = CopyOf(other->bits, count + 1);
    if (picture->bits) picture->bits[count] = kPictureEnd;
    if (madeBits) FreeBlock(other->bits);
    picture->colours = CopyOf(other->colours, kPaletteSize);
    picture->numbers = CopyOf(other->numbers, count);
    picture->native = CopyOf(static_cast<const std::uint32_t*>(other->native), other->colours ? kPaletteSize : count);
    picture->runs = CopyOf(other->runs, count);
    picture->addedRuns = CopyOf(other->addedRuns, count);
    SexyAppBase_AddMemoryImage(picture->app, picture);
    return picture;
}
REPLACE(0x5ABED0, 4, MemoryImage_ConstructCopy, ecx, s0)

void MemoryImage_Destruct(MemoryPicture* picture) {
    picture->table = kMemoryPictureTable;
    SexyAppBase_RemoveMemoryImage(picture->app, picture);
    for (void* const block : {static_cast<void*>(picture->bits), picture->native, static_cast<void*>(picture->runs), static_cast<void*>(picture->addedRuns), static_cast<void*>(picture->numbers), static_cast<void*>(picture->colours)}) Library_DeleteArray(block);
    Image_Destruct(picture);
}
REPLACE_VOID(0x5AC2B0, 0, MemoryImage_Destruct, ecx)

MemoryPicture* MemoryImage_Delete(MemoryPicture* picture, unsigned how) {
    MemoryImage_Destruct(picture);
    if (how & 1) Library_Delete(picture);
    return picture;
}
REPLACE(0x5ABE30, 4, MemoryImage_Delete, ecx, s0)

void MemoryImage_BitsChanged(MemoryPicture* picture) {
    picture->isChanged = true;
    ++picture->changes;
    FreeBlock(picture->native);
    FreeBlock(picture->runs);
    FreeBlock(picture->addedRuns);
}
REPLACE_VOID(0x5AC450, 0, MemoryImage_BitsChanged, ecx)

void MemoryImage_SetImageMode(MemoryPicture* picture, bool hasClearPixels, bool isPartlyClear) {
    picture->isModeForced = true;
    picture->hasClearPixels = hasClearPixels;
    picture->isPartlyClear = isPartlyClear;
}
REPLACE_VOID(0x5AF640, 8, MemoryImage_SetImageMode, ecx, s0, s1)

void MemoryImage_SetVolatile(MemoryPicture* picture, bool changesOften) { picture->changesOften = changesOften; }
REPLACE_VOID(0x5AF670, 4, MemoryImage_SetVolatile, ecx, s0)

void MemoryImage_SetBits(MemoryPicture* picture, const std::uint32_t* bits, int width, int height, bool commits) {
    if (bits == picture->bits) return;
    FreeBlock(picture->numbers);
    FreeBlock(picture->colours);
    const int count = width * height;
    if (width != picture->width || height != picture->height) {
        FreeBlock(picture->bits);
        picture->bits = NewBlock<std::uint32_t>(count + 1);
        picture->width = width;
        picture->height = height;
    }
    std::memcpy(picture->bits, bits, count * sizeof(std::uint32_t));
    picture->bits[count] = kPictureEnd;
    CallVirtual(picture, &MemoryPictureTable::BitsChanged);
    if (commits) CallVirtual(picture, &MemoryPictureTable::CommitBits);
}
REPLACE_VOID(0x5B0360, 16, MemoryImage_SetBits, ecx, s0, s1, s2, s3)

void MemoryImage_Create(MemoryPicture* picture, int width, int height) {
    FreeBlock(picture->bits);
    picture->width = width;
    picture->height = height;
    picture->hasClearPixels = picture->isPartlyClear = true;
    CallVirtual(picture, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x5B0490, 8, MemoryImage_Create, ecx, s0, s1)

// Before the last copy goes the pixels are made from it.
void MemoryImage_DeleteSWBuffers(MemoryPicture* picture) {
    if (!picture->bits && !picture->numbers) CallVirtual(picture, &MemoryPictureTable::GetBits);
    FreeBlock(picture->native);
    FreeBlock(picture->addedRuns);
    FreeBlock(picture->runs);
}
REPLACE_VOID(0x5B01D0, 0, MemoryImage_DeleteSWBuffers, ecx)

void MemoryImage_DeleteNativeData(MemoryPicture* picture) {
    if (!picture->bits && !picture->numbers) CallVirtual(picture, &MemoryPictureTable::GetBits);
    FreeBlock(picture->native);
    FreeBlock(picture->addedRuns);
}
REPLACE_VOID(0x5B02F0, 0, MemoryImage_DeleteNativeData, ecx)

void MemoryImage_Delete3DBuffers(MemoryPicture* picture) { SexyAppBase_Remove3DData(picture->app, picture); }
REPLACE_VOID(0x5B0260, 0, MemoryImage_Delete3DBuffers, ecx)

void MemoryImage_DeleteExtraBuffers(MemoryPicture* picture) {
    CallVirtual(picture, &MemoryPictureTable::DeleteSWBuffers);
    CallVirtual(picture, &MemoryPictureTable::Delete3DBuffers);
}
REPLACE_VOID(0x5B0280, 0, MemoryImage_DeleteExtraBuffers, ecx)

void MemoryImage_ReInit(MemoryPicture* picture) {
    if (picture->wantsColours) CallVirtual(picture, &MemoryPictureTable::Palletize);
    if (picture->dropsBits) CallVirtual(picture, &MemoryPictureTable::PurgeBits);
}
REPLACE_VOID(0x5B02B0, 0, MemoryImage_ReInit, ecx)

// Lets go of the pixels once there is a texture, or without 3D a copy in the screen's layout.
void MemoryImage_PurgeBits(MemoryPicture* picture) {
    picture->dropsBits = true;
    if (Blit_IsProgram3D(picture->app)) {
        if (!picture->texture) return;
    } else {
        if (!picture->bits && !picture->numbers) return;
        CallVirtual(picture, &MemoryPictureTable::GetNativeAlphaData, InterfaceOf(g_newRecordsApp));
    }
    FreeBlock(picture->bits);
    if (!picture->texture) return;
    FreeBlock(picture->numbers);
    FreeBlock(picture->colours);
}
REPLACE_VOID(0x5B0100, 0, MemoryImage_PurgeBits, ecx)
}  // namespace pvzre
