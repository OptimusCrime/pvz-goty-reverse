// Drawing pictures on a surface without 3D: over and added, each also mirrored (re/framework_blits.md).
#include "framework/tables/picture_tables.h"
#include "framework/graphics/blit_stretch.h"
#include "framework/graphics/blit_surface_sums.h"

namespace pvzre {
namespace {
struct CardRect { int left, top, right, bottom; };
struct CardEffects { std::uint32_t size, others[24]; };
constexpr std::uint32_t kCardWait = 0x1000000, kCardKeyColour = 0x8000;

// Goes through the rows; a mirrored picture is drawn from the right end of each row on.
template <bool isMirrored, class Word, class Pixels, class Sum> void EachPixel(const SurfaceGround<Word>& ground, int x, int y, Pixels from, int fromWidth, const Rect& part, const Sum& sum) {
    Word* row = ground.At(isMirrored ? x + part.width - 1 : x, y);
    for (int j = 0; j < part.height; ++j, row += ground.rowWords, from = from.From(fromWidth))
        for (int i = 0; i < part.width; ++i) {
            Word& pixel = isMirrored ? row[-i] : row[i];
            pixel = sum(pixel, static_cast<std::uint32_t>(from[i]));
        }
}
// The picture in the layout of the surface: pixels, or numbers of colours in it.
template <class Draw> void WithNative(MemoryPicture* picture, const std::uint32_t* native, const Rect& part, const Draw& draw) {
    const int first = part.y * picture->width + part.x;
    if (picture->colours) draw(NumberedPixels{picture->numbers + first, native});
    else draw(PlainPixels{native + first});
}
const std::uint32_t* NativeOf(MemoryPicture* picture, const SurfacePicture* ground) { return CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetNativeAlphaData, ground->screen); }

template <bool isMirrored> void DrawOver(SurfacePicture* ground, MemoryPicture* picture, int x, int y, const Rect& part, const Colour& colour) {
    if (ground->isLockForbidden) return;
    DDImage_GetSurface(ground);
    const SurfaceLock lock(ground);
    if (!lock) return;
    const std::uint32_t* const native = NativeOf(picture, ground);
    CallVirtual<const std::uint8_t*>(picture, &MemoryPictureTable::GetRLAlphaData);  // the original goes by them: clear ones are left out, solid ones copied
    WithNative(picture, native, part, [&](auto from) {
        OnGround(ground, [&]<class Word>(const SurfaceGround<Word>& pixels) {
            WithOver<Word>(ground, colour, [&](const auto& sum) { EachPixel<isMirrored>(pixels, x, y, from, picture->width, part, sum); });
        });
    });
}
void DrawChangingOften(SurfacePicture* ground, MemoryPicture* picture, int x, int y, const Rect& part) {
    const int first = part.y * picture->width + part.x;
    const auto draw = [&](auto from) {
        if (ground->isLockForbidden) return;
        DDImage_GetSurface(ground);
        const SurfaceLock lock(ground);
        if (!lock) return;
        const ColourMasks masks = MasksOf(ground);
        OnGround(ground, [&]<class Word>(const SurfaceGround<Word>& pixels) {
            const auto each = [&](const auto& sum) { EachPixel<false>(pixels, x, y, from, picture->width, part, sum); };
            if constexpr (sizeof(Word) == 4) g_isRedOnTop ? each(Raw32{}) : each(RawByMasks<Word>{masks});
            else if (g_isRedOnTop && masks.green == 0x7E0) each(RawSpread<kSpread565>{});
            else if (g_isRedOnTop && masks.green == 0x3E0) each(RawSpread<kSpread555>{});
            else each(RawByMasks<Word>{masks});
        });
    };
    if (picture->colours) draw(NumberedPixels{picture->numbers + first, picture->colours});
    else draw(PlainPixels{CallVirtual<const std::uint32_t*>(picture, &MemoryPictureTable::GetBits) + first});
}
template <class Word> struct CopySeen { Word operator()(Word ground, std::uint32_t pixel) const { return pixel >> 24 == 0 ? ground : static_cast<Word>(pixel); } };
template <class Word> struct CopyAll { Word operator()(Word, std::uint32_t pixel) const { return static_cast<Word>(pixel); } };
// White and nothing half clear: no mixing.
void DrawPlain(SurfacePicture* ground, MemoryPicture* picture, int x, int y, const Rect& part) {
    if (ground->isLockForbidden) return;
    DDImage_GetSurface(ground);
    const SurfaceLock lock(ground);
    if (!lock) return;
    WithNative(picture, NativeOf(picture, ground), part, [&](auto from) {
        OnGround(ground, [&]<class Word>(const SurfaceGround<Word>& pixels) {
            const auto each = [&](const auto& sum) { EachPixel<false>(pixels, x, y, from, picture->width, part, sum); };
            if (picture->hasClearPixels) each(CopySeen<Word>{});
            else each(CopyAll<Word>{});
        });
    });
}
}  // namespace

namespace {
// Surface to surface, by the card itself; a lock is let go meanwhile. False if it can not be had again.
bool CopyByCard(SurfacePicture* ground, SurfacePicture* source, CardRect to, CardRect from) {
    if (ground->locks > 0) CallForeign<int>(ground->surface, kCardUnlock, ground->surface, 0);
    CardEffects effects{sizeof(CardEffects)};
    const std::uint32_t how = source->hasClearPixels ? kCardWait | kCardKeyColour : kCardWait;
    void* const target = DDImage_GetSurface(ground);
    CallForeign<int>(target, kCardBlt, target, &to, DDImage_GetSurface(source), &from, how, &effects);
    return ground->locks <= 0 || CallForeign<int>(ground->surface, kCardLock, ground->surface, 0, &ground->description, 1, 0) == 0;
}
}  // namespace

void Card_CopySurface(SurfacePicture* ground, SurfacePicture* source, int x, int y, const Rect& part) {
    CopyByCard(ground, source, {x, y, x + part.width, y + part.height}, {part.x, part.y, part.x + part.width, part.y + part.height});
}
bool Card_CopyStretched(SurfacePicture* ground, SurfacePicture* source, const Rect& where, const RectDouble& part) {
    const CardRect from{static_cast<int>(part.x), static_cast<int>(part.y), static_cast<int>(part.x + part.width), static_cast<int>(part.y + part.height)};
    return CopyByCard(ground, source, {where.x, where.y, where.x + where.width, where.y + where.height}, from);
}

void DDImage_NormalBlt(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour) {
    source->isDrawn = true;
    MemoryPicture* const picture = AsMemoryPicture(source);
    SurfacePicture* const onSurface = AsSurfacePicture(source);
    if (!picture) return;
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    const bool isWhite = IsSame(*colour, g_white), hasSurface = onSurface && onSurface->surface;
    if (picture->changesOften && !hasSurface && !ground->isLockForbidden && isWhite) DrawChangingOften(ground, picture, x, y, *part);
    else if (picture->isPartlyClear || !isWhite) DrawOver<false>(ground, picture, x, y, *part, *colour);
    else if (hasSurface && (ground->isInCardMemory || !onSurface->isInCardMemory)) Card_CopySurface(ground, onSurface, x, y, *part);
    else DrawPlain(ground, picture, x, y, *part);
}
REPLACE_VOID(0x57BF40, 20, DDImage_NormalBlt, ecx, s0, s1, s2, s3, s4)

void DDImage_NormalBltMirror(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour) {
    source->isDrawn = true;
    MemoryPicture* const picture = AsMemoryPicture(source);
    if (!picture) return;
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    DrawOver<true>(ground, picture, x, y, *part, *colour);
}
REPLACE_VOID(0x5824E0, 20, DDImage_NormalBltMirror, ecx, s0, s1, s2, s3, s4)

namespace {
template <bool isMirrored> void DrawAdded(SurfacePicture* ground, Picture* source, int x, int y, const Rect& part, const Colour& colour) {
    source->isDrawn = true;
    if (ground->isLockForbidden) return;
    MemoryPicture* const picture = AsMemoryPicture(source);
    if (!picture) return;
    const SurfaceLock lock(ground);
    if (!lock) return;
    const std::uint32_t* const native = NativeOf(picture, ground);
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    const SurfaceLock again(ground);  // locked twice in the original; the second only counts
    CallVirtual<const std::uint8_t*>(picture, &MemoryPictureTable::GetRLAdditiveData, ground->screen);
    WithNative(picture, native, part, [&](auto from) {
        OnGround(ground, [&]<class Word>(const SurfaceGround<Word>& pixels) {
            WithAdded<Word>(ground, colour, [&](const auto& sum) { EachPixel<isMirrored>(pixels, x, y, from, picture->width, part, sum); });
        });
    });
}
}  // namespace

void DDImage_AdditiveBlt(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour) { DrawAdded<false>(ground, source, x, y, *part, *colour); }
REPLACE_VOID(0x5865C0, 20, DDImage_AdditiveBlt, ecx, s0, s1, s2, s3, s4)
void DDImage_AdditiveBltMirror(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour) { DrawAdded<true>(ground, source, x, y, *part, *colour); }
REPLACE_VOID(0x588420, 20, DDImage_AdditiveBltMirror, ecx, s0, s1, s2, s3, s4)
}  // namespace pvzre
