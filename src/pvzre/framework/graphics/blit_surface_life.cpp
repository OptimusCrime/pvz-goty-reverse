// Pictures on a surface from beginning to end, and their pixels read back (re/framework_drawing.md).
#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "framework/graphics/blit_surface.h"
#include "framework/library.h"

namespace pvzre {
struct MemoryPicture; MemoryPicture* MemoryImage_ConstructForApp(MemoryPicture* picture, void* app);
inline void Blit_ConstructMemoryPicture(SurfacePicture* picture, void* app) { return Same<void>(MemoryImage_ConstructForApp, picture, app); }
struct MemoryPicture; void MemoryImage_Destruct(MemoryPicture* picture);
inline void Blit_DestructMemoryPicture(SurfacePicture* picture) { return Same<void>(MemoryImage_Destruct, picture); }
struct MemoryPicture; void MemoryImage_BitsChanged(MemoryPicture* picture);
inline void Blit_MemoryBitsChanged(SurfacePicture* picture) { return Same<void>(MemoryImage_BitsChanged, picture); }
struct MemoryPicture; void MemoryImage_CommitBits(MemoryPicture* picture);
inline void Blit_MemoryCommitBits(SurfacePicture* picture) { return Same<void>(MemoryImage_CommitBits, picture); }
struct MemoryPicture; void MemoryImage_PurgeBits(MemoryPicture* picture);
inline void Blit_MemoryPurgeBits(SurfacePicture* picture) { return Same<void>(MemoryImage_PurgeBits, picture); }
struct MemoryPicture; void MemoryImage_DeleteExtraBuffers(MemoryPicture* picture);
inline void Blit_MemoryDeleteExtraBuffers(SurfacePicture* picture) { return Same<void>(MemoryImage_DeleteExtraBuffers, picture); }
struct MemoryPicture; void MemoryImage_ReInit(MemoryPicture* picture);
inline void Blit_MemoryReInit(SurfacePicture* picture) { return Same<void>(MemoryImage_ReInit, picture); }
struct MemoryPicture; void MemoryImage_DeleteNativeData(MemoryPicture* picture);
inline void Blit_MemoryDeleteNativeData(SurfacePicture* picture) { return Same<void>(MemoryImage_DeleteNativeData, picture); }
struct MemoryPicture; std::uint32_t* MemoryImage_GetBits(MemoryPicture* picture);
inline std::uint32_t* Blit_MemoryGetBits(SurfacePicture* picture) { return Same<std::uint32_t*>(MemoryImage_GetBits, picture); }
struct MemoryPicture; bool MemoryImage_Palletize(MemoryPicture* picture);
inline bool Blit_MemoryPalletize(SurfacePicture* picture) { return Same<bool>(MemoryImage_Palletize, picture); }
inline void DDInterface_AddImage(ScreenInterface* screen, SurfacePicture* picture) { return Same<void>(static_cast<void (*)(graphics::DDInterface*, graphics::PixelImage*)>(pvzre::graphics::DDInterface_AddImage), screen, picture); }
inline void DDInterface_RemoveImage(ScreenInterface* screen, SurfacePicture* picture) { return Same<void>(static_cast<void (*)(graphics::DDInterface*, graphics::PixelImage*)>(pvzre::graphics::DDInterface_RemoveImage), screen, picture); }
struct Program; bool SexyAppBase_Is3D(Program* program);
inline bool Surface_IsProgram3D(void* app) { return Same<bool>(SexyAppBase_Is3D, app); }

namespace {
constexpr GamePlace<void> kSurfacePictureTable{0x6FDCC4};
void* AppOf(ScreenInterface* screen) { return *reinterpret_cast<void**>(reinterpret_cast<char*>(screen) + 0x2C); }
void* CardSurfaceOf(ScreenInterface* screen) { return *reinterpret_cast<void**>(reinterpret_cast<char*>(screen) + 0x68); }
bool Is3D(ScreenInterface* screen) { return reinterpret_cast<const bool*>(screen)[0x38]; }
void Release(void*& surface) {
    if (surface) CallForeign<int>(surface, kCardRelease, surface);
    surface = nullptr;
}
}  // namespace

void DDImage_Init(SurfacePicture* picture) {
    picture->surface = nullptr;
    DDInterface_AddImage(picture->screen, picture);
    picture->isLockForbidden = picture->isInCardMemory = picture->hasKeyColour = picture->wantsSurface = picture->staysInMemory = picture->isSurfaceGiven = false;
    picture->locks = 0;
}
REPLACE_VOID(0x571D80, 0, DDImage_Init, ecx)

SurfacePicture* DDImage_Construct(SurfacePicture* picture, ScreenInterface* screen) {
    Blit_ConstructMemoryPicture(picture, AppOf(screen));
    picture->table = kSurfacePictureTable;
    picture->screen = screen;
    DDImage_Init(picture);
    return picture;
}
REPLACE(0x571BD0, 4, DDImage_Construct, ecx, s0)

SurfacePicture* DDImage_ConstructForInterface(SurfacePicture* picture) {
    Blit_ConstructMemoryPicture(picture, g_newRecordsApp);
    picture->table = kSurfacePictureTable;
    picture->screen = InterfaceOf(g_newRecordsApp);
    DDImage_Init(picture);
    return picture;
}
REPLACE(0x571C80, 0, DDImage_ConstructForInterface, ecx)

void DDImage_Destruct(SurfacePicture* picture) {
    picture->table = kSurfacePictureTable;
    if (picture->surface) CallForeign<int>(picture->surface, kCardRelease, picture->surface);
    DDInterface_RemoveImage(picture->screen, picture);
    Blit_DestructMemoryPicture(picture);
}
REPLACE_VOID(0x571D00, 0, DDImage_Destruct, ecx)

SurfacePicture* DDImage_Delete(SurfacePicture* picture, unsigned how) {
    DDImage_Destruct(picture);
    if (how & 1) Library_Delete(picture);
    return picture;
}
REPLACE(0x571C50, 4, DDImage_Delete, ecx, s0)

// Is this the picture the card draws on with 3D?
bool DDImage_CheckImage3D(SurfacePicture* picture) { return Is3D(picture->screen) && picture->surface == CardSurfaceOf(picture->screen); }
REPLACE(0x571E20, 0, DDImage_CheckImage3D, s0)

bool Image_IsOnScreen3D(void* image) {
    SurfacePicture* const picture = AsSurfacePicture(image);
    return picture && DDImage_CheckImage3D(picture);
}
REPLACE(0x571DE0, 0, Image_IsOnScreen3D, s0)

void* DDImage_GetSurface(SurfacePicture* picture) {
    if (!picture->surface) DDImage_GenerateSurface(picture);
    return picture->surface;
}
REPLACE(0x573890, 0, DDImage_GetSurface, ecx)

bool DDImage_LockSurface(SurfacePicture* picture) {
    if (DDImage_CheckImage3D(picture)) return false;
    if (picture->locks == 0) {
        picture->description = {};
        picture->description.size = sizeof(SurfaceDescription);
        void* const surface = DDImage_GetSurface(picture);
        constexpr std::uint32_t kWait = 1;
        if (CallForeign<int>(surface, kCardLock, surface, 0, &picture->description, kWait, 0) != 0) return false;
    }
    ++picture->locks;
    return true;
}
REPLACE(0x571E60, 0, DDImage_LockSurface, ecx)

bool DDImage_UnlockSurface(SurfacePicture* picture) {
    if (DDImage_CheckImage3D(picture)) return false;
    if (--picture->locks == 0) CallForeign<int>(picture->surface, kCardUnlock, picture->surface, 0);
    return true;
}
REPLACE(0x571F00, 0, DDImage_UnlockSurface, ecx)

void DDImage_SetSurface(SurfacePicture* picture, void* surface) {
    picture->isSurfaceGiven = true;
    picture->surface = surface;
    CallForeign<int>(surface, kCardAddRef, surface);
    constexpr std::uint32_t kWidthAndHeight = 6;
    SurfaceDescription description{};
    description.size = sizeof(SurfaceDescription);
    description.asked = kWidthAndHeight;
    CallForeign<int>(surface, kCardDescribe, surface, &description);
    picture->width = description.width;
    picture->height = description.height;
    picture->isLockForbidden = false;
}
REPLACE_VOID(0x571F60, 4, DDImage_SetSurface, ecx, s0)

void DDImage_DeleteSurface(SurfacePicture* picture) {
    if (!picture->surface) return;
    if (!picture->colours && !picture->bits && !picture->texture) CallVirtual<void*>(picture, &MemoryPictureTable::GetBits);
    CallForeign<int>(picture->surface, kCardRelease, picture->surface);
    picture->surface = nullptr;
}
REPLACE_VOID(0x5733B0, 0, DDImage_DeleteSurface, ecx)

void DDImage_ReInit(SurfacePicture* picture) {
    Blit_MemoryReInit(picture);
    if (picture->wantsSurface) DDImage_GenerateSurface(picture);
}
REPLACE_VOID(0x573410, 0, DDImage_ReInit, ecx)

void DDImage_PurgeBits(SurfacePicture* picture) {
    if (picture->isSurfaceGiven) return;
    picture->dropsBits = true;
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    if (!Surface_IsProgram3D(picture->app)) {
        if (picture->wantsSurface && DDImage_GenerateSurface(picture)) {
            FreeBlock(picture->bits);
            FreeBlock(picture->numbers);
            FreeBlock(picture->colours);
            return;
        }
    } else if (picture->surface) {
        CallVirtual<void*>(picture, &MemoryPictureTable::GetBits);
        DDImage_DeleteSurface(picture);
    }
    Blit_MemoryPurgeBits(picture);
}
REPLACE_VOID(0x573440, 0, DDImage_PurgeBits, ecx)

// After drawing on the surface everything else is out of date.
void DDImage_DeleteAllNonSurfaceData(SurfacePicture* picture) {
    FreeBlock(picture->bits);
    FreeBlock(picture->native);
    FreeBlock(picture->addedRuns);
    FreeBlock(picture->runs);
    FreeBlock(picture->colours);
    FreeBlock(picture->numbers);
}
REPLACE_VOID(0x573530, 0, DDImage_DeleteAllNonSurfaceData, ecx)

void DDImage_DeleteNativeData(SurfacePicture* picture) {
    if (picture->isSurfaceGiven) return;
    Blit_MemoryDeleteNativeData(picture);
    DDImage_DeleteSurface(picture);
}
REPLACE_VOID(0x573600, 0, DDImage_DeleteNativeData, ecx)

void DDImage_DeleteExtraBuffers(SurfacePicture* picture) {
    if (picture->isSurfaceGiven) return;
    Blit_MemoryDeleteExtraBuffers(picture);
    DDImage_DeleteSurface(picture);
}
REPLACE_VOID(0x573630, 0, DDImage_DeleteExtraBuffers, ecx)

void DDImage_SetVideoMemory(SurfacePicture* picture, bool isInCardMemory) {
    if (isInCardMemory == picture->isInCardMemory) return;
    picture->isInCardMemory = isInCardMemory;
    CallVirtual<void*>(picture, &MemoryPictureTable::GetBits);
    DDImage_DeleteSurface(picture);
}
REPLACE_VOID(0x573660, 4, DDImage_SetVideoMemory, ecx, s0)

void DDImage_CommitBits(SurfacePicture* picture) {
    if (!picture->surface) Blit_MemoryCommitBits(picture);
}
REPLACE_VOID(0x57B0E0, 0, DDImage_CommitBits, ecx)

void DDImage_Create(SurfacePicture* picture, int width, int height) {
    Library_DeleteArray(picture->bits);
    picture->width = width;
    picture->height = height;
    picture->bits = nullptr;
    CallVirtual(picture, &MemoryPictureTable::BitsChanged);
}
REPLACE_VOID(0x57B100, 8, DDImage_Create, ecx, s0, s1)

void DDImage_BitsChanged(SurfacePicture* picture) {
    Blit_MemoryBitsChanged(picture);
    Release(picture->surface);
}
REPLACE_VOID(0x57B150, 0, DDImage_BitsChanged, ecx)

// The surface read back as pixels, all of them solid.
std::uint32_t* DDImage_GetBits(SurfacePicture* picture) {
    if (picture->bits) return picture->bits;
    if (!picture->surface) return Blit_MemoryGetBits(picture);
    if (picture->isLockForbidden) return nullptr;
    const SurfaceLock lock(picture);
    if (!lock) return nullptr;
    const int count = picture->width * picture->height;
    std::uint32_t* to = picture->bits = NewBlock<std::uint32_t>(count + 1);
    to[count] = kPictureEnd;
    const ScreenColours& screen = picture->screen->colours;
    OnGround(picture, [&](const auto& ground) {
        for (int y = 0; y < picture->height; ++y)
            for (int x = 0; x < picture->width; ++x) {
                std::uint32_t pixel = 0xFF;
                for (int i = 0; i < 3; ++i) pixel = pixel << 8 | (static_cast<std::uint32_t>(*ground.At(x, y)) >> screen.shifts[i] << (8 - screen.widths[i]) & 0xFF);
                *to++ = pixel;
            }
    });
    return picture->bits;
}
REPLACE(0x57B190, 0, DDImage_GetBits, ecx)

bool DDImage_Palletize(SurfacePicture* picture) {
    if (!Blit_MemoryPalletize(picture)) return false;
    DDImage_DeleteSurface(picture);
    return true;
}
REPLACE(0x59D110, 0, DDImage_Palletize, ecx)
}  // namespace pvzre
