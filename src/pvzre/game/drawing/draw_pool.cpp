// The light on the water of the pool: patches of light made from noise that drifts two ways (re/drawing.md).
#include "layout.h"
#include <cstring>

#include "game_data.h"
#include "framework/library.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
struct PixelImage {
    char unknown0[0x24];
    int width;                                // 0x24
    int height;                               // 0x28
    char unknown2C[0xc];
    std::uint32_t* pixels;                    // 0x38
    int changes;                              // 0x3c: the graphics card's copy is renewed when this changes
    char unknown40[0x11];
    bool hasAlpha;                            // 0x51
    bool hasTransparency;                     // 0x52
    char unknown53[0x19];
};
static_assert(In32Bits(sizeof(PixelImage) == 0x6c));
struct PoolEffect { std::uint8_t* noise; PixelImage* light; App* app; int counter; };
struct MemoryPicture; MemoryPicture* MemoryImage_ConstructForThisApp(MemoryPicture* picture);
inline PixelImage* MemoryImage_Construct(PixelImage* image) { return Same<PixelImage*>(MemoryImage_ConstructForThisApp, image); }
inline PixelImage*& g_pictureNoise = GameVariable<PixelImage*>(0x72EEC8);

namespace {
constexpr int kNoiseSize = 256, kWidth = 128, kHeight = 64, kFixedOne = 0x10000;
}

void PoolEffect_Load(PoolEffect* effect) {
    constexpr std::uint32_t kEndMark = 0x4BEEFADE;  // behind the pixels, as the framework does it
    constexpr int kPixels = kWidth * kHeight;
    effect->app = g_newRecordsApp;
    effect->counter = 0;
    void* const room = Library_New(sizeof(PixelImage));
    PixelImage* const light = room ? MemoryImage_Construct(static_cast<PixelImage*>(room)) : nullptr;
    effect->light = light;
    light->width = kWidth;
    light->height = kHeight;
    light->pixels = static_cast<std::uint32_t*>(Library_NewArray((kPixels + 1) * 4));
    light->hasAlpha = light->hasTransparency = true;
    std::memset(light->pixels, 0xFF, kPixels * 4);
    light->pixels[kPixels] = kEndMark;
    effect->noise = static_cast<std::uint8_t*>(Library_NewArray(kNoiseSize * kNoiseSize));
    for (int i = 0; i < kNoiseSize * kNoiseSize; ++i) effect->noise[i] = static_cast<std::uint8_t>(g_pictureNoise->pixels[i]);
}
REPLACE_VOID(0x470F40, 0, PoolEffect_Load, esi)

// The noise at a place between its pixels, in 1/65536; it repeats after 256.
int PoolEffect_Sample(PoolEffect* effect, std::uint32_t x, std::uint32_t y) {
    const auto partOf = [](std::uint32_t v) { return (v & 0xFFFE) + 1; };
    const std::uint32_t right = partOf(x), down = partOf(y), left = kFixedOne - right, up = kFixedOne - down;
    const auto at = [&](std::uint32_t column, std::uint32_t row, std::uint32_t weight) {
        const std::uint32_t pixel = effect->noise[((row >> 16) & 255) * kNoiseSize + ((column >> 16) & 255)];
        return pixel * (weight >> 16) >> 16;
    };
    return static_cast<int>(at(x, y + kFixedOne, down * left) + at(x + kFixedOne, y + kFixedOne, down * right) + at(x, y, up * left) + at(x + kFixedOne, y, up * right));
}
REPLACE(0x471090, 4, PoolEffect_Sample, s0, eax, edx)

void PoolEffect_MakeCaustics(PoolEffect* effect) {
    constexpr int kBright = 160, kDim = 128, kStep = 2 * kFixedOne;
    std::uint32_t* pixel = effect->light->pixels;
    const int time = static_cast<int>(static_cast<std::uint32_t>(effect->counter) << 16), sideways = static_cast<int>(((static_cast<std::uint32_t>(effect->counter) & 0xFFFF) + 1) << 16);
    for (int row = 0; row < kHeight; ++row)
        for (int column = 0; column < kWidth; ++column, ++pixel) {
            const int x = column * kStep;
            const int one = PoolEffect_Sample(effect, static_cast<std::uint32_t>(x) - static_cast<std::uint32_t>(sideways / 6), static_cast<std::uint32_t>(time / 8) + static_cast<std::uint32_t>((kNoiseSize - row) * kStep));
            const int other = PoolEffect_Sample(effect, static_cast<std::uint32_t>(time / 10) + static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(row * kStep));
            const int noise = ((one & 255) + (other & 255)) / 2;
            const std::uint32_t light = static_cast<std::uint8_t>(noise >= kBright ? 63 - 2 * noise : noise >= kDim ? 5 * (noise - kDim) : 0);
            *pixel = (*pixel & 0xFFFFFF) | (light / 3) << 24;
        }
    ++effect->light->changes;
}
REPLACE_VOID(0x471170, 0, PoolEffect_MakeCaustics, eax)
}  // namespace pvzre
