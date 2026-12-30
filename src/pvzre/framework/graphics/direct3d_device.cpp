// The way to the graphics card: made with the window's surfaces, begin and end of a picture, which pictures have textures (re/framework_drawing.md).
#include <cstring>

#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
namespace {
void* const kCardTable = reinterpret_cast<void*>(0x6FDE6C);
constexpr int kUsualWidth = 640, kUsualHeight = 480, kUsualSide = 64, kLargestSide = 1024, kAnyRatio = 0x10000;
const char* const kErrorSetting = reinterpret_cast<const char*>(0x6FD2C4);
const char* const kBetweenErrors = reinterpret_cast<const char*>(0x6FD2C0);

THIS_AND(0x5BCEF0, void, Transforms_Construct, (Chain<Matrix3>* list), )
THIS_AND(0x55E470, void, Transforms_Destruct, (Chain<Matrix3>* list), )
ORIGINAL(0x421FE0, void, String_AppendLetters, (Text* text, const char* letters), STACK(0) REG(edx, 1))
THIS_AND(0x421880, void, String_AppendString, (Text* text, const Text* more), STACK(1))
THIS_AND(0x405880, void, String_AssignString, (Text* text, const Text* from), STACK(1))
THIS_AND(0x405F00, void, String_FromLetters, (Text* text, const char* letters), STACK(1))
THIS_AND(0x5D2300, bool, Program_WriteSetting, (void* program, const Text* name, const Text* value), STACK(2) STACK(1))

// States of the device and of its texture unit, by the numbers of Direct3D 7.
enum State : int { kDepthTest = 7, kDepthWrite = 0xE, kSourceShare = 0x13, kGroundShare = 0x14, kCulling = 0x16, kDithering = 0x1A, kBlending = 0x1B, kShine = 0x1D, kLighting = 0x89 };
enum StageState : int { kAlphaHow = 4, kAcrossOver = 0xD, kDownOver = 0xE, kEnlarge = 0x10, kReduce = 0x11, kSmallerCopies = 0x12 };
constexpr int kShareOne = 2, kShareAlpha = 5, kShareOppositeAlpha = 6, kNoCulling = 1, kHold = 3, kMultiply = 4, kPoint = 1, kSmooth = 2;
void SetState(D3DInterface* card, State state, int value) { CallDirectX(card->device, kDeviceSetState, state, value); }
void SetStage(D3DInterface* card, StageState state, int value) { CallDirectX(card->device, kDeviceSetStageState, 0, state, value); }

// The list of pictures is guarded: they are also made while the program loads.
struct HeldImages : Held {
    static constexpr int kDrawing = 0x3A0;  // of the program its DirectDraw side
    HeldImages() : Held(&(*reinterpret_cast<DDInterface**>(reinterpret_cast<char*>(g_newRecordsApp) + kDrawing))->busy) {}
};
void DeleteTextures(PixelImage* image) {
    if (image->texture) {
        TextureData_Destruct(image->texture);
        Widget_FreeBlock(image->texture);
    }
    image->texture = nullptr;
}
}  // namespace

// Whether the call failed. That is kept as text and written to the settings, for the next start.
bool D3DInterface_CheckResult(int answer, const char* what) {
    if (answer >= 0) return false;
    Text error, name, setting;
    MakeEmpty(error);
    DirectX_GetErrorName(&name, answer);
    String_AssignLetters(&error, what);
    String_AppendLetters(&error, kBetweenErrors);
    String_AppendString(&error, &name);
    String_AssignString(&g_lastError, &error);
    String_FromLetters(&setting, kErrorSetting);
    Program_WriteSetting(g_newRecordsApp, &setting, &error);
    String_Free(&setting);
    String_Free(&name);
    String_Free(&error);
    return true;
}
REPLACE(0x567F30, 0, D3DInterface_CheckResult, s0, s1)

D3DInterface* D3DInterface_Construct(D3DInterface* card) {
    card->table = kCardTable;
    Images_Construct(&card->images, &kEmpty, &kEmpty);
    Transforms_Construct(&card->transforms);
    card->window = nullptr;
    card->width = kUsualWidth;
    card->height = kUsualHeight;
    card->directDraw = card->target = card->depth = card->direct3D = card->device = nullptr;
    card->drawing = false;
    card->unknown3D = true;
    g_smallestTextureWidth = g_smallestTextureHeight = g_largestTextureWidth = g_largestTextureHeight = kUsualSide;
    g_largestTextureRatio = 1;
    return card;
}
REPLACE(0x568030, 0, D3DInterface_Construct, ecx)

void D3DInterface_CleanUp(D3DInterface* card) {
    D3DInterface_EndDraw(card);
    for (const auto& entry : card->images) DeleteTextures(entry.key);
    Images_Empty(&card->images);
    Release(card->device);
    Release(card->direct3D);
    Release(card->target);
    Release(card->depth);
}
REPLACE_VOID(0x56D110, 0, D3DInterface_CleanUp, ecx)

void D3DInterface_Destruct(D3DInterface* card) {
    card->table = kCardTable;
    D3DInterface_CleanUp(card);
    Transforms_Destruct(&card->transforms);
    FreeMap(&card->images, Images_Destruct);
}
REPLACE_VOID(0x568170, 0, D3DInterface_Destruct, ecx)

D3DInterface* D3DInterface_Delete(D3DInterface* card, int how) { return DeleteWith(card, how, D3DInterface_Destruct); }
REPLACE(0x568140, 4, D3DInterface_Delete, ecx, s0)

namespace {
enum PixelFlag : int { kHasAlpha = 1, kHasNumbers = 0x20, kHasColours = 0x40, kIsDepth = 0x400 };
struct KnownPixels { PixelFormat format; SurfacePixels pixels; };
constexpr int kPixelsSize = sizeof(SurfacePixels);
constexpr KnownPixels kKnownPixels[] = {
    {k8888, {kPixelsSize, kHasColours | kHasAlpha, 0, 32, 0xFF0000, 0xFF00, 0xFF, static_cast<int>(0xFF000000)}},
    {k4444, {kPixelsSize, kHasColours | kHasAlpha, 0, 16, 0xF00, 0xF0, 0xF, 0xF000}},
    {k565, {kPixelsSize, kHasColours, 0, 16, 0xF800, 0x7E0, 0x1F, 0}},
    {kNumbered, {kPixelsSize, kHasNumbers | kHasColours, 0, 8, 0, 0, 0, 0}},
};
}  // namespace

void D3DInterface_MakePixelFormat(int format, SurfacePixels* pixels) {
    *pixels = {kPixelsSize};
    for (const KnownPixels& known : kKnownPixels)
        if (known.format == format) *pixels = known.pixels;
}
REPLACE_VOID(0x568220, 0, D3DInterface_MakePixelFormat, s0, s1)

int D3DInterface_ClassifyPixelFormat(const SurfacePixels* pixels) {
    for (const auto& [format, known] : kKnownPixels) {
        if (pixels->flags != known.flags || pixels->bits != known.bits) continue;
        if (format == kNumbered || (pixels->alpha == known.alpha && pixels->red == known.red && pixels->green == known.green && pixels->blue == known.blue)) return format;
    }
    return kNoFormat;
}
REPLACE(0x568350, 0, D3DInterface_ClassifyPixelFormat, s0)

// The card calls these two with each of its formats; 1 asks for the next.
int D3DInterface_CollectPixelFormat(const SurfacePixels* pixels, void* /*unused*/) {
    g_textureFormats |= D3DInterface_ClassifyPixelFormat(pixels);
    return 1;
}
REPLACE(0x568450, 8, D3DInterface_CollectPixelFormat, s0, s1)

int D3DInterface_KeepDepthFormat(const SurfacePixels* pixels, SurfacePixels* kept) {
    if (pixels->flags != kIsDepth) return 1;
    *kept = *pixels;
    return 0;
}
REPLACE(0x568560, 8, D3DInterface_KeepDepthFormat, s0, s1)

int D3DInterface_UpdateViewport(D3DInterface* card) {
    void* const kInsideOfWindow = reinterpret_cast<void*>(0x6D52D8);  // functions of Windows
    void* const kToScreen = reinterpret_cast<void*>(0x6D52E4);
    struct { int left, top, right, bottom; } inside;
    CallLibrary<int>(kInsideOfWindow, 0, card->window, &inside);  // the answers are not used
    CallLibrary<int>(kToScreen, 0, card->window, &inside.left);
    CallLibrary<int>(kToScreen, 0, card->window, &inside.right);
    card->viewport = {0, 0, card->width, card->height, 0, 1};
    return CallDirectX(card->device, kDeviceSetViewport, &card->viewport);
}
REPLACE(0x568480, 0, D3DInterface_UpdateViewport, ecx)

bool D3DInterface_InitDirect3D(D3DInterface* card) {
    const void* const kDirect3D = reinterpret_cast<const void*>(0x6FCEEC);
    const void* const kHardware = reinterpret_cast<const void*>(0x6FCEFC);
    void* const kCollectFormat = reinterpret_cast<void*>(0x568450);
    void* const kKeepDepth = reinterpret_cast<void*>(0x568560);
    constexpr int kSquareOnly = 0x100, kPaletteAlpha = 0x80, kClearPicture = 1;
    struct { int before[23]; int textures; int unused[7]; int leastWidth, leastHeight, mostWidth, mostHeight, unused2, mostRatio, after[22]; } abilities;
    static_assert(offsetof(decltype(abilities), textures) == 0x5C && offsetof(decltype(abilities), leastWidth) == 0x7C && offsetof(decltype(abilities), mostRatio) == 0x90 && sizeof abilities == 0xEC);

    if (!Check(CallDirectX(card->directDraw, kAskFor, kDirect3D, &card->direct3D), call_name::MakeDirect3D)) return false;
    if (!Check(CallDirectX(card->direct3D, kD3DMakeDevice, kHardware, card->target, &card->device), call_name::MakeDevice)) return false;
    std::memset(&abilities, 0, sizeof abilities);
    if (!Check(CallDirectX(card->device, kDeviceAbilities, &abilities), call_name::Abilities)) return false;
    g_cardTakesAnySide = !(abilities.textures & kSquareOnly);
    g_smallestTextureWidth = abilities.leastWidth;
    g_smallestTextureHeight = abilities.leastHeight;
    g_largestTextureWidth = abilities.mostWidth;
    g_largestTextureHeight = abilities.mostHeight;
    g_largestTextureRatio = abilities.mostRatio;
    g_smoothed = false;
    if (g_largestTextureWidth == 0) {  // the card says nothing
        g_largestTextureWidth = g_largestTextureHeight = g_smallestTextureWidth = g_smallestTextureHeight = kUsualSide;
        g_largestTextureRatio = 1;
    }
    if (g_largestTextureWidth > kLargestSide) g_largestTextureWidth = kLargestSide;
    if (g_largestTextureHeight > kLargestSide) g_largestTextureHeight = kLargestSide;
    if (g_smallestTextureWidth < 1) g_smallestTextureWidth = 1;
    if (g_smallestTextureHeight < 1) g_smallestTextureWidth = 1;  // a slip of the original: the width again
    if (g_largestTextureRatio == 0) g_largestTextureRatio = kAnyRatio;

    g_textureFormats = 0;
    CallDirectX(card->device, kDeviceListFormats, kCollectFormat, 0);
    if (!(abilities.textures & kPaletteAlpha)) g_textureFormats &= ~kNumbered;
    D3DInterface_UpdateViewport(card);
    SurfacePixels depth;  // looked for, but no memory for depths is ever made
    CallDirectX(card->direct3D, kD3DListDepthFormats, kHardware, kKeepDepth, &depth);
    CallDirectX(card->device, kDeviceClear, 0, 0, kClearPicture, 0xFF000000, 1.0f, 0);
    return true;
}
REPLACE(0x568590, 0, D3DInterface_InitDirect3D, ecx)

bool D3DInterface_InitFromDirectDraw(D3DInterface* card, const DDInterface* drawing) {
    const void* const kNewSurface = reinterpret_cast<const void*>(0x6FCEDC);
    String_Erase(&g_lastError, 0, kToTheEnd);
    card->directDraw = drawing->directDraw;
    card->window = drawing->window;
    card->width = drawing->width;
    card->height = drawing->height;
    if (!Check(CallDirectX(drawing->drawSurface, kAskFor, kNewSurface, &card->target), call_name::FindDirectDraw)) return false;
    card->unknown3D = drawing->unknown3D;
    return D3DInterface_InitDirect3D(card);
}
REPLACE(0x5688A0, 4, D3DInterface_InitFromDirectDraw, ecx, s0)

bool D3DInterface_BeginDraw(D3DInterface* card) {
    constexpr int kStopped = 0x540;  // of the program: it draws no more
    if (reinterpret_cast<const bool*>(g_newRecordsApp)[kStopped]) return false;
    if (card->drawing) return true;
    g_targetLost = CallDirectX(card->device, kDeviceSetTarget, card->target, 0) < 0;
    if (g_targetLost) return false;
    CallDirectX(card->device, kDeviceBegin);
    SetState(card, kBlending, 1);
    SetState(card, kSourceShare, kShareAlpha);
    SetState(card, kGroundShare, kShareOppositeAlpha);
    SetState(card, kLighting, 0);
    SetStage(card, kReduce, kPoint);
    SetStage(card, kEnlarge, kPoint);
    SetStage(card, kSmallerCopies, kPoint);
    SetStage(card, kAlphaHow, kMultiply);
    SetStage(card, kAcrossOver, kHold);
    SetStage(card, kDownOver, kHold);
    SetState(card, kDithering, 0);
    SetState(card, kShine, 0);
    SetState(card, kDepthWrite, 0);
    SetState(card, kDepthTest, 0);
    SetState(card, kCulling, kNoCulling);
    card->drawing = true;
    g_smoothed = false;
    return true;
}
REPLACE(0x568950, 0, D3DInterface_BeginDraw, ecx)

void D3DInterface_EndDraw(D3DInterface* card) {
    if (!card->drawing) return;
    CallDirectX(card->device, kDeviceEnd);
    card->drawing = false;
    String_Erase(&g_lastError, 0, kToTheEnd);
}
REPLACE_VOID(0x56E310, 0, D3DInterface_EndDraw, ecx)

void D3DInterface_SetLinearFilter(void* device, bool smooth) {
    if (g_smoothed == smooth) return;
    for (const StageState state : {kReduce, kEnlarge, kSmallerCopies})
        Check(CallDirectX(device, kDeviceSetStageState, 0, state, smooth ? kSmooth : kPoint), smooth ? call_name::Smooth : call_name::Plain);
    g_smoothed = smooth;
}
REPLACE_VOID(0x56A870, 0, D3DInterface_SetLinearFilter, s0, s1)

// Mixed with the ground by alpha, or added to it. Colour and picture make no difference.
void D3DInterface_SetDrawMode(D3DInterface* card, DrawMode mode, const Colour* /*colour*/, const PixelImage* /*image*/) {
    SetState(card, kSourceShare, kShareAlpha);
    SetState(card, kGroundShare, mode == DrawMode::Over ? kShareOppositeAlpha : kShareOne);
}
REPLACE_VOID(0x56D2E0, 12, D3DInterface_SetDrawMode, ecx, s0, s1, s2)

void* D3DInterface_CreateTextureSurface(void* device, void* directDraw, int width, int height, int format) {
    constexpr int kUsedFields = 0x1007, kTexture = 0x1000, kKeptByCard = 0x20000;
    if (!Check(CallDirectX(device, kDeviceSetTexture, 0, 0), call_name::NoTexture)) return nullptr;
    SurfaceDescription wanted = {};
    wanted.size = sizeof wanted;
    wanted.flags = kUsedFields;
    wanted.abilities = kTexture;
    wanted.abilities2 = kKeptByCard;
    wanted.width = width;
    wanted.height = height;
    D3DInterface_MakePixelFormat(format, &wanted.pixels);
    void* surface;
    const int answer = CallDirectX(directDraw, kDrawMakeSurface, &wanted, &surface, 0);
    if (answer >= 0) return surface;
    Text error;
    DirectX_GetErrorName(&error, answer);
    String_Free(&error);
    return nullptr;
}
REPLACE(0x568B80, 0, D3DInterface_CreateTextureSurface, s0, s1, s2, s3, s4)

// Whether the picture has textures now.
bool D3DInterface_CreateImageTexture(D3DInterface* card, PixelImage* image) {
    bool dropsPixels = false;
    if (!image->texture) {
        image->texture = TextureData_Construct(static_cast<TextureData*>(Widget_NewBlock(sizeof(TextureData))));
        dropsPixels = image->dropsPixels;
        const HeldImages held;
        TreeAdded<ImageSet::Node> added;
        Images_Add(&card->images, &added, &image);
    }
    TextureData* data = image->texture;
    TextureData_CheckCreateTextures(data, image, card->device, card->directDraw);
    if (dropsPixels) CallVirtual<void>(image, kPixelsDrop);
    return data->format != kNoFormat;
}
REPLACE(0x56CBB0, 4, D3DInterface_CreateImageTexture, ecx, s0)

void D3DInterface_RemoveImage(D3DInterface* card, PixelImage* image) {
    if (!image->texture) return;
    DeleteTextures(image);
    const HeldImages held;
    Images_Remove(&card->images, &image);
}
REPLACE_VOID(0x56D020, 4, D3DInterface_RemoveImage, ecx, s0)
}  // namespace pvzre::graphics
