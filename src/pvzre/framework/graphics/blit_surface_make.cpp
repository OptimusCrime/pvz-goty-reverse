// A surface for a picture: asked of the card, then filled with the picture's pixels in its layout (re/framework_pixels.md, "On a surface"). DirectDraw knows no half clear pixels, only one colour that is not drawn.
#include <cstring>

#include "framework/tables/picture_tables.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "framework/graphics/blit_surface_sums.h"
#include "framework/library.h"
#include "game/tables.h"

namespace pvzre {
inline int DDInterface_CreateSurface(ScreenInterface* screen, void* description, void** surface, void* outer) { return Same<int>(static_cast<int (*)(graphics::DDInterface*, const graphics::SurfaceDescription*, void**, void*)>(pvzre::graphics::DDInterface_CreateSurface), screen, description, surface, outer); }

namespace {
// What DirectDraw is asked for, in its larger form.
struct WantedSurface {
    std::uint32_t size;                       // 0x0
    std::uint32_t given;                      // 0x4
    int height;                               // 0x8
    int width;                                // 0xc
    char unknown10[0x14];
    void* bits;                               // 0x24
    char unknown28[0x40];
    std::uint32_t kind;                       // 0x68
    char unknown6C[0x10];
};
static_assert(In32Bits(sizeof(WantedSurface) == 0x7C));
constexpr std::uint32_t kKindHeightWidth = 7, kInSystemMemory = 0x800, kInCardMemory = 0x4000, kKeyOfSource = 8;

constexpr WindowsPlace g_enterSection{0x6D50E4};
constexpr WindowsPlace g_leaveSection{0x6D50D4};
// The interface's lock, shared with its other users.
class InterfaceLock {
public:
    explicit InterfaceLock(ScreenInterface* screen) : section(&AllOf(screen).busy) { Call(g_enterSection); }
    ~InterfaceLock() { Call(g_leaveSection); }
    InterfaceLock(const InterfaceLock&) = delete;
    InterfaceLock& operator=(const InterfaceLock&) = delete;

private:
    void Call(void* function) const { CallLibrary<void>(function, 0, section); }
    void* section;
};

struct Layout {
    ColourMasks masks;
    ScreenColours colours;
    std::uint32_t operator()(std::uint32_t p) const {
        const auto part = [&](int i, int above, std::uint32_t mask) { return p >> (8 - colours.widths[i] + above) << colours.shifts[i] & mask; };
        return part(0, 16, masks.red) | part(1, 8, masks.green) | part(2, 0, masks.blue);
    }
};
constexpr int kSolidAlpha = 255, kWordBits = 32;

// A mark for every colour that solid or half clear pixels have.
class UsedColours {
public:
    explicit UsedColours(int words) : words(words), used(NewWords(words)) {}
    ~UsedColours() { Library_Delete(used); }
    UsedColours(const UsedColours&) = delete;
    UsedColours& operator=(const UsedColours&) = delete;
    void Add(std::uint32_t colour) { used[colour / kWordBits] |= 1u << colour % kWordBits; }
    // Slip: a word with exactly its lower half used counts as full. With 16 bits the search was never told to stop, so the last word with room wins.
    std::uint32_t Free(std::uint32_t otherwise, bool stops) const {
        for (int i = 0; i < words; ++i) {
            if (used[i] == 0xFFFF) continue;
            for (int bit = 0; bit < kWordBits; ++bit) {
                if (used[i] & 1u << bit) continue;
                otherwise = i * kWordBits + bit;
                if (stops) return otherwise;
                break;
            }
        }
        return otherwise;
    }

private:
    static std::uint32_t* NewWords(int words) {
        auto* const block = NewBlock<std::uint32_t>(words);
        std::memset(block, 0, words * sizeof(std::uint32_t));
        return block;
    }
    int words;
    std::uint32_t* used;
};

template <class Word, class Pixel> void Fill(const SurfacePicture* picture, const Pixel& pixel) {
    const SurfaceGround<Word> ground(picture);
    int from = 0;
    for (int y = 0; y < picture->height; ++y) {
        Word* const row = ground.At(0, y);
        for (int x = 0; x < picture->width; ++x) row[x] = static_cast<Word>(pixel(from++));
    }
}
void SetKey(const SurfacePicture* picture, std::uint32_t key) {
    const std::uint32_t range[] = {key, key};
    CallForeign<int>(picture->surface, kCardSetColorKey, picture->surface, kKeyOfSource, range);
}

void Fill16(SurfacePicture* picture, const Layout& layout) {
    const std::uint32_t* const bits = picture->bits;
    const int count = picture->width * picture->height;
    std::uint16_t *native = nullptr, key = 0;
    if (bits) {
        native = NewBlock<std::uint16_t>(count);
        bool isKeyOpen = true;
        for (int i = 0; i < count; ++i) {
            native[i] = static_cast<std::uint16_t>(layout(bits[i]));
            if (!isKeyOpen || bits[i] >> 24 >= kSolidAlpha) continue;
            isKeyOpen = false;
            key = native[i];
        }
    }
    if (native && picture->hasClearPixels && !picture->hasKeyColour) {
        bool isKeyUsed = false;
        for (int i = 0; i < count && !isKeyUsed; ++i) isKeyUsed = bits[i] >> 24 == kSolidAlpha && native[i] == key;
        if (isKeyUsed) {
            constexpr int kColours = 0x10000;
            UsedColours used(kColours / kWordBits);
            for (int i = 0; i < count; ++i) if (bits[i] >> 24 > 0) used.Add(native[i]);
            key = static_cast<std::uint16_t>(used.Free(key, false));
        }
        Fill<std::uint16_t>(picture, [&](int i) { return bits[i] >> 24 < kSolidAlpha ? key : native[i]; });
    } else if (native) {
        if (picture->hasClearPixels) key = native[0];
        Fill<std::uint16_t>(picture, [&](int i) { return native[i]; });
    }
    Library_Delete(native);
    if (picture->hasClearPixels) SetKey(picture, key);
}

// The key is looked for among the picture's own colours, not those of the surface, which are the same in the usual layout.
void Fill32(SurfacePicture* picture, const Layout& layout) {
    const std::uint32_t* const bits = picture->bits;
    if (!bits) return;
    if (!picture->hasClearPixels || picture->hasKeyColour) {
        const std::uint32_t key = picture->hasClearPixels ? layout(bits[0]) : 0;
        Fill<std::uint32_t>(picture, [&](int i) { return layout(bits[i]); });
        if (picture->hasClearPixels) SetKey(picture, key);
        return;
    }
    constexpr std::uint32_t kColour = 0xFFFFFF;
    const int count = picture->width * picture->height;
    std::uint32_t key = 0;
    for (int i = 0; i < count; ++i) {
        if (bits[i] >> 24 >= kSolidAlpha) continue;
        key = bits[i];
        break;
    }
    bool isKeyUsed = false;
    for (int i = 0; i < count && !isKeyUsed; ++i) isKeyUsed = bits[i] >> 24 == kSolidAlpha && (bits[i] & kColour) == key;
    if (isKeyUsed) {
        UsedColours used((kColour + 1) / kWordBits);
        for (int i = 0; i < count; ++i) if (bits[i] >> 24 > 0) used.Add(bits[i] & kColour);
        key = used.Free(key, true);
    }
    Fill<std::uint32_t>(picture, [&](int i) { return bits[i] >> 24 < kSolidAlpha ? key : layout(bits[i]); });
    SetKey(picture, key);
}
}  // namespace

// False without a surface. A layout that is neither 16 nor 32 bits leaves it locked.
bool DDImage_GenerateSurface(SurfacePicture* picture) {
    if (picture->surface) return true;
    CallVirtual(picture, &MemoryPictureTable::CommitBits);
    if (picture->isPartlyClear) return false;
    picture->wantsSurface = true;
    if (picture->colours) CallVirtual(picture, &MemoryPictureTable::GetBits);

    WantedSurface wanted;
    std::memset(&wanted, 0, sizeof(wanted));
    wanted.size = sizeof(wanted);
    wanted.given = kKindHeightWidth;
    wanted.kind = picture->isInCardMemory ? kInCardMemory : kInSystemMemory;
    wanted.width = picture->width;
    wanted.height = picture->height;
    const InterfaceLock lock(picture->screen);
    if (DDInterface_CreateSurface(picture->screen, &wanted, &picture->surface, nullptr) != 0) return false;
    if (!CallVirtual(picture, &SurfacePictureTable::LockSurface)) return false;
    const Layout layout{MasksOf(picture), picture->screen->colours};
    if (picture->description.pixelBits == 16) {
        if (picture->description.bits) Fill16(picture, layout);
    } else if (picture->description.pixelBits == 32) {
        if (picture->description.bits) Fill32(picture, layout);
    } else return false;
    CallVirtual(picture, &SurfacePictureTable::UnlockSurface);
    return true;
}
REPLACE(0x571FF0, 0, DDImage_GenerateSurface, ecx)
}  // namespace pvzre
