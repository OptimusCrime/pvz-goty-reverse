#pragma once
// Pictures on a surface of the card, and reaching their pixels (re/framework_drawing.md; re/framework_pixels.md, "On a surface").
#include "framework/tables/picture_tables.h"
#include "layout.h"
#include "game_data.h"
#include "framework/graphics/blit_memory.h"
#include "framework/library.h"
#include "framework/graphics/kind_of.h"

namespace pvzre {
// What DirectDraw tells of a surface; only the parts that are asked for.
struct SurfaceDescription {
    std::uint32_t size;                       // 0x0
    std::uint32_t asked;                      // 0x4
    int height;                               // 0x8
    int width;                                // 0xc
    int rowBytes;                             // 0x10
    char unknown14[0x10];
    char* bits;                               // 0x24
    char unknown28[0x2c];
    std::uint32_t pixelBits;                  // 0x54
    std::uint32_t red;                        // 0x58
    std::uint32_t green;                      // 0x5c
    std::uint32_t blue;                       // 0x60
    char unknown64[0x8];
};
struct SurfacePicture : MemoryPicture {
    ScreenInterface* screen;
    void* surface;
    bool isSurfaceGiven, isLockForbidden, isInCardMemory, hasKeyColour, wantsSurface, staysInMemory;
    int locks;
    SurfaceDescription description;
};
static_assert(In32Bits(sizeof(SurfaceDescription) == 0x6C && sizeof(SurfacePicture) == 0xEC));

// Places in the table of a DirectDraw surface.
enum CardSlot : int { kCardAddRef = 0x4, kCardRelease = 0x8, kCardBlt = 0x14, kCardDescribe = 0x58, kCardLock = 0x64, kCardSetColorKey = 0x74, kCardUnlock = 0x80 };

// A surface's functions take it as their first argument on the stack, not in ecx as Steam's do (CallForeign).
template <class... Arguments> int CallCard(void* surface, CardSlot place, Arguments... arguments) { return CallLibrary<int>(*static_cast<void**>(surface), place, surface, arguments...); }

inline bool& g_isRedOnTop = GameVariable<bool>(0x731CCA);

bool DDImage_GenerateSurface(SurfacePicture* picture);
void* DDImage_GetSurface(SurfacePicture* picture);
void DDImage_DeleteAllNonSurfaceData(SurfacePicture* picture);
bool DDImage_CheckImage3D(SurfacePicture* picture);

inline SurfacePicture* AsSurfacePicture(void* picture) { return static_cast<SurfacePicture*>(PictureOnSurface(picture)); }
// Held as long as the pixels are used.
class SurfaceLock {
public:
    explicit SurfaceLock(SurfacePicture* picture) : picture_(picture), isHeld_(CallVirtual(picture, &SurfacePictureTable::LockSurface)) {}
    ~SurfaceLock() { if (isHeld_) CallVirtual(picture_, &SurfacePictureTable::UnlockSurface); }
    SurfaceLock(const SurfaceLock&) = delete;
    SurfaceLock& operator=(const SurfaceLock&) = delete;
    explicit operator bool() const { return isHeld_; }
private:
    SurfacePicture* picture_;
    bool isHeld_;
};
// The pixels of a locked surface, of 16 or 32 bits.
template <class Word> struct SurfaceGround {
    Word* first;
    int rowWords;
    explicit SurfaceGround(const SurfacePicture* p) : first(reinterpret_cast<Word*>(p->description.bits)), rowWords(p->description.rowBytes / static_cast<int>(sizeof(Word))) {}
    SurfaceGround(Word* pixels, int words) : first(pixels), rowWords(words) {}
    Word* At(int x, int y) const { return first + y * rowWords + x; }
};
// Calls with the ground of the right size; other layouts than 16 and 32 bits are left alone.
template <class Draw> void OnGround(const SurfacePicture* p, const Draw& draw) {
    if (p->description.pixelBits == 16) draw(SurfaceGround<std::uint16_t>(p));
    else if (p->description.pixelBits == 32) draw(SurfaceGround<std::uint32_t>(p));
}
}  // namespace pvzre
