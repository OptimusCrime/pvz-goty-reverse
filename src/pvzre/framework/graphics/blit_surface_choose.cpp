// Which way a drawing order goes: by the card with 3D, straight onto the surface, or as a picture in memory (re/framework_pixels.md, "Who draws").
#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/graphics/blit_surface.h"

namespace pvzre {
inline void D3DInterface_Blt(void* card, Picture* source, float x, float y, const Rect* part, const Colour* colour, BlitMode mode, bool isSmooth) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, graphics::PixelImage*, float, float, const Rect*, const Colour*, graphics::DrawMode, bool)>(pvzre::graphics::D3DInterface_Blt), card, source, x, y, part, colour, mode, isSmooth); }
inline void D3DInterface_BltMirror(void* card, Picture* source, float x, float y, const Rect* part, const Colour* colour, BlitMode mode, bool isSmooth) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, graphics::PixelImage*, float, float, const Rect*, const Colour*, graphics::DrawMode, bool)>(pvzre::graphics::D3DInterface_BltMirror), card, source, x, y, part, colour, mode, isSmooth); }
inline void D3DInterface_FillRect(void* card, const Rect* where, const Colour* colour, BlitMode mode) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, const Rect*, const Colour*, graphics::DrawMode)>(pvzre::graphics::D3DInterface_FillRect), card, where, colour, mode); }
inline void D3DInterface_FillPoly(void* card, const Shift* corners, int count, const Rect* clip, const Colour* colour, BlitMode mode, int x, int y) { return Same<void>(static_cast<void (*)(graphics::D3DInterface*, const graphics::Point*, int, const Rect*, const Colour*, graphics::DrawMode, int, int)>(pvzre::graphics::D3DInterface_FillPoly), card, corners, count, clip, colour, mode, x, y); }
struct Colour; struct MemoryPicture; struct Rect; void MemoryImage_FillRect(MemoryPicture* ground, const Rect* where, const Colour* colour, BlitMode);
inline void Choose_FillInMemory(SurfacePicture* ground, const Rect* where, const Colour* colour, BlitMode mode) { return Same<void>(MemoryImage_FillRect, ground, where, colour, mode); }
struct Colour; struct MemoryPicture; struct Picture; struct Rect; void MemoryImage_Blt(MemoryPicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode);
inline void Choose_BltInMemory(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode) { return Same<void>(MemoryImage_Blt, ground, source, x, y, part, colour, mode); }
void Card_CopySurface(SurfacePicture* ground, SurfacePicture* source, int x, int y, const Rect& part);

namespace {
template <class T> T FieldOf(const void* record, int at) { return *reinterpret_cast<const T*>(static_cast<const char*>(record) + at); }
bool Is3D(const ScreenInterface* screen) { return FieldOf<bool>(screen, 0x38); }
// Such a ground has see-through pixels that a surface can not keep, or the card is busy with 3D.
bool BelongsInMemory(const SurfacePicture* ground) {
    return ground->staysInMemory || ground->isPartlyClear || (ground->hasClearPixels && !ground->hasKeyColour) || Is3D(ground->screen);
}
bool IsFrontOrBack(const SurfacePicture* ground) { return ground == FieldOf<SurfacePicture*>(ground->screen, 0xD44) || ground == FieldOf<SurfacePicture*>(ground->screen, 0xD40); }
}  // namespace

bool DDImage_PolyFill3D(SurfacePicture* ground, const Shift* corners, int count, const Rect* clip, const Colour* colour, BlitMode mode, int x, int y, bool) {
    if (!DDImage_CheckImage3D(ground)) return false;
    D3DInterface_FillPoly(CardOf(ground->screen), corners, count, clip, colour, mode, x, y);
    return true;
}
REPLACE(0x5738C0, 32, DDImage_PolyFill3D, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

void DDImage_FillRect(SurfacePicture* ground, const Rect* where, const Colour* colour, BlitMode mode) {
    if (DDImage_CheckImage3D(ground)) return D3DInterface_FillRect(CardOf(ground->screen), where, colour, mode);
    CallVirtual(ground, &MemoryPictureTable::CommitBits);
    if (BelongsInMemory(ground)) return Choose_FillInMemory(ground, where, colour, mode);
    if (mode == BlitMode::over) CallVirtual(ground, &SurfacePictureTable::NormalFillRect, where, colour);
    else if (mode == BlitMode::added) CallVirtual(ground, &SurfacePictureTable::AdditiveFillRect, where, colour);
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x573920, 12, DDImage_FillRect, ecx, s0, s1, s2)

void DDImage_Blt(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode) {
    source->isDrawn = true;
    CallVirtual(ground, &MemoryPictureTable::CommitBits);
    if (DDImage_CheckImage3D(ground)) {
        void* const card = CardOf(ground->screen);
        SurfacePicture* const onSurface = AsSurfacePicture(source);
        const bool hasBegunScene = FieldOf<int>(card, 0x78) != 0;  // from then on the card can not copy surfaces
        if (onSurface && onSurface->surface && !hasBegunScene && mode == BlitMode::over && IsSame(*colour, g_white) && !onSurface->isPartlyClear) Card_CopySurface(ground, onSurface, x, y, *part);
        else D3DInterface_Blt(card, source, static_cast<float>(x), static_cast<float>(y), part, colour, mode, false);
        return;
    }
    if (BelongsInMemory(ground) && !(Is3D(ground->screen) && !ground->staysInMemory && !ground->isPartlyClear && !(ground->hasClearPixels && !ground->hasKeyColour) && IsFrontOrBack(ground)))
        return Choose_BltInMemory(ground, source, x, y, part, colour, mode);
    if (mode == BlitMode::over) CallVirtual(ground, &SurfacePictureTable::NormalBlt, source, x, y, part, colour);
    else if (mode == BlitMode::added) CallVirtual(ground, &SurfacePictureTable::AdditiveBlt, source, x, y, part, colour);
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x58A260, 24, DDImage_Blt, ecx, s0, s1, s2, s3, s4, s5)

void DDImage_BltMirror(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode) {
    CallVirtual(ground, &MemoryPictureTable::CommitBits);
    if (DDImage_CheckImage3D(ground)) return D3DInterface_BltMirror(CardOf(ground->screen), source, static_cast<float>(x), static_cast<float>(y), part, colour, mode, false);
    if (mode == BlitMode::over) CallVirtual(ground, &SurfacePictureTable::NormalBltMirror, source, x, y, part, colour);
    else if (mode == BlitMode::added) CallVirtual(ground, &SurfacePictureTable::AdditiveBltMirror, source, x, y, part, colour);
    DDImage_DeleteAllNonSurfaceData(ground);
}
REPLACE_VOID(0x58A5E0, 24, DDImage_BltMirror, ecx, s0, s1, s2, s3, s4, s5)
}  // namespace pvzre
