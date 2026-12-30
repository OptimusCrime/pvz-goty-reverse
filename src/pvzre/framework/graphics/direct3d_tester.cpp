// Whether the graphics card draws as it should: small pictures are drawn by it and compared (re/framework_textures.md).
// Here is what lies around the tests: the pictures, their way to the card and back, comparing.
#include <algorithm>
#include <cstring>

#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
namespace {
constexpr std::uint32_t kBlack = 0xFF000000, kWhite = 0xFFFFFFFF, kColourBits = 0xFFFFFF;
constexpr int kTile = 64;            // the side of the texture
constexpr int kStillAlike = 0x300;  // the sum of the squares of the differences of red, green and blue

bool& g_takes8888 = *reinterpret_cast<bool*>(0x731CC9);  // else 4444
void* const kTestImageTable = reinterpret_cast<void*>(0x6FDEC0);
void* const kTesterTable = reinterpret_cast<void*>(0x6FDE74);

ORIGINAL(0x6A00DB, void, Array_Free, (void* block), STACK(0))
ORIGINAL(0x68EAD7, void*, Array_New, (std::uint32_t bytes), STACK(0))
ORIGINAL(0x570660, void, D3DTester_CheckResult, (int answer, const char* what), STACK(1) STACK(0))  // a failure is thrown
THIS_AND(0x405880, void, String_AssignString, (Text* text, const Text* from), STACK(1))
void MustWork(int answer, std::uintptr_t what) { D3DTester_CheckResult(answer, reinterpret_cast<const char*>(what)); }
}  // namespace

void D3DTestImage_Free(TestImage* image) {
    Array_Free(image->pixels);
    image->width = image->height = 0;
}
REPLACE_VOID(0x56E4B0, 0, D3DTestImage_Free, ecx)

void D3DTestImage_Create(TestImage* image, int width, int height) {
    D3DTestImage_Free(image);
    if (width <= 0 || height <= 0) return;
    image->pixels = static_cast<std::uint32_t*>(Array_New(width * height * sizeof(std::uint32_t)));
    image->width = width;
    image->height = height;
}
REPLACE_VOID(0x56E440, 8, D3DTestImage_Create, ecx, s0, s1)

TestImage* D3DTestImage_Construct(TestImage* image) {
    *image = {kTestImageTable, nullptr, 0, 0};
    return image;
}
REPLACE(0x56E360, 0, D3DTestImage_Construct, ecx)

TestImage* D3DTestImage_ConstructSized(TestImage* image, int width, int height) {
    D3DTestImage_Construct(image);
    D3DTestImage_Create(image, width, height);
    return image;
}
REPLACE(0x56E3D0, 8, D3DTestImage_ConstructSized, ecx, s0, s1)

void D3DTestImage_Destruct(TestImage* image) {
    image->table = kTestImageTable;
    D3DTestImage_Free(image);
}
REPLACE_VOID(0x56E420, 0, D3DTestImage_Destruct, ecx)

TestImage* D3DTestImage_Delete(TestImage* image, int how) { return DeleteWith(image, how, D3DTestImage_Destruct); }
REPLACE(0x56E3A0, 4, D3DTestImage_Delete, ecx, s0)

void D3DTester_FillBlock(TestImage* image, int x, int y, int width, int height, std::uint32_t colour) {
    for (int row = 0; row < height; ++row) std::fill_n(image->At(x, y + row), std::max(width, 0), colour);
}
REPLACE_VOID(0x56E4F0, 20, D3DTester_FillBlock, ecx, s0, s1, s2, s3, s4)

// Black and white columns by turns.
void D3DTester_FillStripes(TestImage* image) {
    for (int x = 0; x < image->width; ++x) D3DTester_FillBlock(image, x, 0, 1, image->height, x & 1 ? kWhite : kBlack);
}
REPLACE_VOID(0x56E580, 0, D3DTester_FillStripes, ecx)

namespace {
// What the picture does not fill of the texture is cleared; then the whole texture is.
template <class Pixel, class Convert> void Load(const TestImage& image, void* texture, int x, int y, int width, int height, Convert convert) {
    constexpr int kLockToWrite = 0x21;
    SurfaceDescription surface;
    surface.size = sizeof surface;
    MustWork(CallDirectX(texture, kSurfaceLock, 0, &surface, kLockToWrite, 0), 0x6FD340);
    const int columns = std::min(width, image.width - x), rows = std::min(height, image.height - y);
    if (columns < width || rows < height) std::memset(surface.bits, 0, surface.pitch * surface.height);
    if (columns > 0)
        for (int row = 0; row < rows; ++row) {
            const std::uint32_t* from = image.At(x, y + row);
            std::transform(from, from + columns, reinterpret_cast<Pixel*>(surface.bits + surface.pitch * row), convert);
        }
    MustWork(CallDirectX(texture, kSurfaceUnlock, 0), 0x6FD350);
}
}  // namespace

void D3DTester_LoadTexture(const TestImage* image, void* texture, int x, int y, int width, int height) {
    Load<std::uint32_t>(*image, texture, x, y, width, height, [](std::uint32_t pixel) { return pixel; });
}
REPLACE_VOID(0x56E5E0, 20, D3DTester_LoadTexture, ecx, s0, s1, s2, s3, s4)

void D3DTester_LoadTexture4444(const TestImage* image, void* texture, int x, int y, int width, int height) {
    Load<std::uint16_t>(*image, texture, x, y, width, height, [](std::uint32_t pixel) { return static_cast<std::uint16_t>((pixel >> 16 & 0xF000) | (pixel >> 12 & 0xF00) | (pixel >> 8 & 0xF0) | (pixel >> 4 & 0xF)); });
}
REPLACE_VOID(0x56E850, 20, D3DTester_LoadTexture4444, ecx, s0, s1, s2, s3, s4)

int D3DTester_ColorDistance(std::uint32_t a, std::uint32_t b) {
    int sum = 0;
    for (const int shift : {16, 8, 0}) {
        const int difference = static_cast<int>(a >> shift & 0xFF) - static_cast<int>(b >> shift & 0xFF);
        sum += difference * difference;
    }
    return sum;
}
REPLACE(0x56EDA0, 0, D3DTester_ColorDistance, s0, s1)

// How many pixels are not near the colour; the answer is whether all are the same as the first.
bool D3DTester_CompareWithExpected(const TestImage* image, std::uint32_t expected, int* wrong, int width, int height) {
    bool allSame = true;
    *wrong = 0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const std::uint32_t pixel = *image->At(x, y);
            allSame &= pixel == image->pixels[0];
            *wrong += D3DTester_ColorDistance(pixel, expected) > kStillAlike;
        }
    return allSame;
}
REPLACE(0x56EE30, 16, D3DTester_CompareWithExpected, ecx, s0, s1, s2, s3)

// How many pixels are not near the stripes they should show.
int D3DTester_CompareClipped(const TestImage* image, int width, int height, int left, int top) {
    int wrong = 0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) wrong += D3DTester_ColorDistance(*image->At(left + x, top + y), x & 1 ? kColourBits : 0) > kStillAlike;
    return wrong;
}
REPLACE(0x56EF00, 16, D3DTester_CompareClipped, ecx, s0, s1, s2, s3)

int D3DTester_HighestBit(std::uint32_t bits) {
    int highest = 31;
    while (highest > 0 && !(bits & 1u << highest)) --highest;
    return highest;
}
REPLACE(0x56F000, 0, D3DTester_HighestBit, s0)

namespace {
// Pixels in the card's own order of colours into the usual one.
class ToUsual {
    struct Part {
        int mask, shift;
        Part(int mask, int highest) : mask(mask), shift(highest - D3DTester_HighestBit(mask)) {}
        int Of(int pixel) const { return shift > 0 ? (pixel & mask) << shift : (pixel & mask) >> -shift; }
    } red, green, blue;
public:
    explicit ToUsual(const SurfacePixels& pixels) : red(pixels.red, 23), green(pixels.green, 15), blue(pixels.blue, 7) {}
    std::uint32_t operator()(int pixel) const { return kBlack | static_cast<std::uint32_t>(red.Of(pixel) | green.Of(pixel) | blue.Of(pixel)); }
};
template <class Pixel> void Convert(TestImage* image, const SurfaceDescription& surface) {
    const ToUsual toUsual(surface.pixels);
    for (int y = 0; y < image->height; ++y) {
        const Pixel* from = reinterpret_cast<const Pixel*>(surface.bits + surface.pitch * y);
        std::transform(from, from + std::max(image->width, 0), image->At(0, y), toUsual);
    }
}
}  // namespace

void D3DTester_ConvertPixels32(TestImage* image, const SurfaceDescription* surface) { Convert<std::uint32_t>(image, *surface); }
REPLACE_VOID(0x5C84F0, 0, D3DTester_ConvertPixels32, s0, s1)

void D3DTester_ConvertPixels16(TestImage* image, const SurfaceDescription* surface) { Convert<std::uint16_t>(image, *surface); }
REPLACE_VOID(0x5C86A0, 0, D3DTester_ConvertPixels16, s0, s1)

Tester* D3DTester_Construct(Tester* tester) {
    tester->table = kTesterTable;
    MakeEmpty(tester->driver);
    MakeEmpty(tester->version);
    D3DTestImage_Construct(&tester->image);
    MakeEmpty(tester->error);
    MakeEmpty(tester->notice);
    for (void** object : {&tester->directDraw, &tester->target, &tester->direct3D, &tester->device, &tester->texture, &tester->otherTexture, &tester->settings}) *object = nullptr;
    std::memset(tester->card, 0, sizeof tester->card);
    tester->leastMemory = tester->wantedMemory = tester->formats = 0;
    tester->mayKeepResults = true;
    tester->works = false;
    return tester;
}
REPLACE(0x56F040, 0, D3DTester_Construct, ecx)

void D3DTester_CleanUp(Tester* tester) {
    void* const kCloseKey = reinterpret_cast<void*>(0x6D5008);  // of Windows
    for (void** object : {&tester->directDraw, &tester->texture, &tester->otherTexture, &tester->target, &tester->direct3D, &tester->device}) Release(*object);
    if (tester->settings) CallLibrary<int>(kCloseKey, 0, tester->settings);
    tester->settings = nullptr;
}
REPLACE_VOID(0x5704F0, 0, D3DTester_CleanUp, ecx)

void D3DTester_Destruct(Tester* tester) {
    tester->table = kTesterTable;
    D3DTester_CleanUp(tester);
    String_Free(&tester->notice);
    String_Free(&tester->error);
    D3DTestImage_Destruct(&tester->image);
    String_Free(&tester->version);
    String_Free(&tester->driver);
}
REPLACE_VOID(0x56F160, 0, D3DTester_Destruct, ecx)

Tester* D3DTester_Delete(Tester* tester, int how) { return DeleteWith(tester, how, D3DTester_Destruct); }
REPLACE(0x56F130, 4, D3DTester_Delete, ecx, s0)

int D3DTester_CollectTextureFormat(const SurfacePixels* pixels, int* formats) {
    *formats |= D3DInterface_ClassifyPixelFormat(pixels);
    return 1;  // the next one, please
}
REPLACE(0x5704C0, 8, D3DTester_CollectTextureFormat, s0, s1)

bool D3DTester_SetError(Tester* tester, const Text* error) {
    String_AssignString(&tester->error, error);
    return false;
}
REPLACE(0x570610, 4, D3DTester_SetError, ecx, s0)

bool D3DTester_SetNotice(Tester* tester, const Text* notice) {
    String_AssignString(&tester->notice, notice);
    return true;
}
REPLACE(0x570630, 4, D3DTester_SetNotice, ecx, s0)

void D3DTester_SetMemoryLimits(Tester* tester, int least, int wanted) {
    tester->leastMemory = least;
    tester->wantedMemory = wanted;
}
REPLACE_VOID(0x571AA0, 8, D3DTester_SetMemoryLimits, ecx, s0, s1)
// One tile of the image through the texture, as a strip of four corners.
void D3DTester_DrawTile(const TestImage* image, void* device, void* texture, float x, float y, int left, int top, int width, int height, std::uint32_t colour) {
    const float right = width / static_cast<float>(kTile), bottom = height / static_cast<float>(kTile);
    (g_takes8888 ? D3DTester_LoadTexture : D3DTester_LoadTexture4444)(image, texture, left, top, width, height);
    constexpr float kHalfPixel = .5f;
    x -= kHalfPixel;
    y -= kHalfPixel;
    const Vertex corners[] = {
        {x, y, 0, 1, colour, 0, 0, 0}, {x, height + y, 0, 1, colour, 0, 0, bottom}, {width + x, y, 0, 1, colour, 0, right, 0}, {width + x, height + y, 0, 1, colour, 0, right, bottom}
    };
    constexpr int kWait = 1;
    MustWork(CallDirectX(device, kDeviceSetTexture, 0, texture), 0x6FD490);
    MustWork(CallDirectX(device, kDeviceDraw, Shape::Strip, kVertexFormat, corners, 4, kWait), 0x6FD4A8);
    MustWork(CallDirectX(device, kDeviceSetTexture, 0, nullptr), call_name::NoTexture);
}
REPLACE_VOID(0x56EB10, 36, D3DTester_DrawTile, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)

void D3DTester_DrawTiles(const TestImage* image, void* device, void* texture, int x, int y, std::uint32_t colour) {
    for (int top = 0; top < image->height; top += kTile)
        for (int left = 0; left < image->width; left += kTile)
            D3DTester_DrawTile(image, device, texture, static_cast<float>(x) + static_cast<float>(left), static_cast<float>(y) + static_cast<float>(top), left, top, kTile, kTile, colour);
}
REPLACE_VOID(0x56ECF0, 20, D3DTester_DrawTiles, ecx, s0, s1, s2, s3, s4)

bool D3DTester_HasNoErrorText(const Tester* tester) { return tester->error.size == 0 && tester->notice.size == 0; }
REPLACE(0x561DC0, 0, D3DTester_HasNoErrorText, ecx)
}  // namespace pvzre::graphics
