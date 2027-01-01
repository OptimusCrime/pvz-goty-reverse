#pragma once
// Drawing by the graphics card, through Direct3D 7 (re/framework_drawing.md, re/framework_textures.md). The card's objects are only called.
#include <cstdint>
#include <iterator>

#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/graphics/graphics_shared.h"
#include "framework/graphics/graphics_trees.h"

namespace pvzre {  // written elsewhere
Text* DirectX_GetErrorName(Text* name, std::uint32_t answer);
}  // namespace pvzre

namespace pvzre::graphics {
using Byte = unsigned char;

// Objects of DirectX: a table of functions that take the object as their first argument. Below 0 the answer is a failure.
template <class Result = int, class... Arguments> Result CallDirectX(void* object, int place, Arguments... arguments) {
    return CallLibrary<Result>(*static_cast<void**>(object), place, object, arguments...);
}
struct CriticalSection { int words[6]; };
class Held {  // from here to the end of the block of code no other thread enters
    static constexpr std::uintptr_t kEnter = 0x6D50E4, kLeave = 0x6D50D4;  // of Windows
    CriticalSection* section;
public:
    explicit Held(CriticalSection* section) : section(section) { CallLibrary<void>(WindowsFunction(kEnter), 0, section); }
    ~Held() { CallLibrary<void>(WindowsFunction(kLeave), 0, section); }
    Held(const Held&) = delete;
    Held& operator=(const Held&) = delete;
};
constexpr int kAskFor = 0, kRelease = 8;  // the first functions of all of them
enum Direct3DCall : int { kD3DMakeDevice = 0x10, kD3DListDepthFormats = 0x18 };
enum DeviceCall : int {
    kDeviceAbilities = 0xC, kDeviceListFormats = 0x10, kDeviceBegin = 0x14, kDeviceEnd = 0x18, kDeviceSetTarget = 0x20, kDeviceClear = 0x28, kDeviceSetViewport = 0x34, kDeviceSetState = 0x50, kDeviceDraw = 0x64, kDeviceSetTexture = 0x8C,
    kDeviceSetStageState = 0x94
};
enum State : int { kDepthTest = 7, kDepthWrite = 0xE, kSourceShare = 0x13, kGroundShare = 0x14, kCulling = 0x16, kDithering = 0x1A, kBlending = 0x1B, kShine = 0x1D, kLighting = 0x89 };  // of the device
constexpr int kShareOne = 2, kShareAlpha = 5, kShareOppositeAlpha = 6, kNoCulling = 1, kClearPicture = 1;
enum DirectDrawCall : int { kDrawMakePalette = 0x14, kDrawMakeSurface = 0x18 };
enum SurfaceCall : int { kSurfaceCopy = 0x14, kSurfaceDescribe = 0x58, kSurfaceLock = 0x64, kSurfaceSetPalette = 0x7C, kSurfaceUnlock = 0x80 };
constexpr int kPaletteRead = 0x10;

inline void Release(void*& object) {
    if (object) CallDirectX(object, kRelease);
    object = nullptr;
}

struct Point { int x, y; };

// What the lists of corners mean.
enum class Shape : int { Triangles = 4, Strip = 5, Fan = 6, LineStrip = 3 };
constexpr int kVertexFormat = 0x1C4;  // place already on the screen, both colours, one place in the texture

struct Vertex { float x, y, z, w; std::uint32_t colour, shine; float u, v; };
static_assert(sizeof(Vertex) == 0x20);
struct TriangleCorner { float x, y, u, v; std::uint32_t colour; };  // colour 0: the one of all
struct Triangle { TriangleCorner corners[3]; };
static_assert(sizeof(Triangle) == 0x3C);

// Corners of a piece while it is cut: the first hundred need no memory of their own.
struct VertexList {
    static constexpr int kInside = 100;
    Vertex inside[kInside];
    Vertex* first;
    int count, room;
};
static_assert(In32Bits(sizeof(VertexList) == 0xC8C));
VertexList* VertexList_ConstructCopy(VertexList* list, const VertexList* from);
void VertexList_Free(VertexList* list);
void VertexList_Add(VertexList* list, const Vertex* vertex);
void VertexList_Assign(VertexList* list, const VertexList* from);
struct OwnVertices : VertexList {
    OwnVertices() { first = inside; count = 0; room = kInside; }
    explicit OwnVertices(const VertexList* from) { VertexList_ConstructCopy(this, from); }
    ~OwnVertices() { VertexList_Free(this); }
    OwnVertices(const OwnVertices&) = delete;
    OwnVertices& operator=(const OwnVertices&) = delete;
};

// How pixels lie in a texture. As bits they say what the card takes.
enum PixelFormat : int { kNoFormat = 0, k8888 = 1, k4444 = 2, k565 = 4, kNumbered = 8 };
struct SurfacePixels { int size, flags, code, bits, red, green, blue, alpha; };
static_assert(sizeof(SurfacePixels) == 0x20);
struct SurfaceDescription {
    int size, flags, height, width, pitch, backSurfaces, unused[3];
    Byte* bits;
    int unused2[8];
    SurfacePixels pixels;
    int abilities, abilities2, unused3[3];
};
static_assert(In32Bits(offsetof(SurfaceDescription, bits) == 0x24 && offsetof(SurfaceDescription, pixels) == 0x48 && offsetof(SurfaceDescription, abilities) == 0x68 && sizeof(SurfaceDescription) == 0x7C));
enum DescriptionField : int { kHasAbilities = 1, kHasHeight = 2, kHasWidth = 4, kHasBackSurfaces = 0x20, kHasPixels = 0x1000 };
constexpr int kOldDescriptionSize = 0x6C;  // of the older surfaces: the same record without its last words

// A picture in the card's textures: cut into pieces, because textures have sides of a power of two.
struct TexturePiece { void* texture; int width, height; };
struct TextureData {
    Row<TexturePiece> pieces;   // row by row
    void* palette;
    int width, height;          // of the picture when they were made
    int across, down;
    int pieceWidth, pieceHeight;
    int changes;                // the picture's count when it was copied last
    int bytes;
    float scaleU, scaleV;       // the picture's size in pieces
    int format, switches;
};
static_assert(In32Bits(offsetof(TextureData, palette) == 0x18 && offsetof(TextureData, bytes) == 0x38 && sizeof(TextureData) == 0x4C));

// A picture with pixels of its own.
enum TextureSwitch : int { kFewPieces = 1, kSmallPieces = 2, kWant4444 = 4, kWant8888 = 8 };
struct PixelImage : Image {
    std::uint32_t* pixels;
    int changes;
    TextureData* texture;
    int switches;
    std::uint32_t* palette;
    Byte* numbers;     // of its colours, if it has a palette
    bool changed, hasClear, hasHalfClear, unknown53, dropsPixels;  // dropsPixels: the texture is enough
};
static_assert(In32Bits(offsetof(PixelImage, texture) == 0x40 && offsetof(PixelImage, dropsPixels) == 0x54));
enum PixelImageSlot : int { kPixelsDrop = 0x50, kPixelsLeaveSurface = 0x54, kPixelsLookForClear = 0x68, kPixelsGet = 0x7C };

struct Viewport { int x, y, width, height; float nearest, farthest; };
struct D3DInterface {
    void* table;
    void* window;
    int width, height;
    void* directDraw;
    void* target;
    void* depth;
    void* direct3D;
    void* device;
    Viewport viewport;
    bool drawing;               // between begin and end
    bool inWindow;
    using ImageSet = Tree<PixelImage*, void>;
    ImageSet images;            // those with textures
    Chain<Matrix3> transforms;  // the last one is for everything that is drawn
    bool IsPlain() const { return transforms.count == 0; }
    const Matrix3* Transform() const { return &transforms.end->before->value; }
};
static_assert(In32Bits(offsetof(D3DInterface, viewport) == 0x24 && offsetof(D3DInterface, images) == 0x40 && offsetof(D3DInterface, transforms) == 0x60 && sizeof(D3DInterface) == 0x7C));

// The test whether the card draws as it should: small pictures of its own, and what it found.
struct TestImage {
    void* table;
    std::uint32_t* pixels;
    int width, height;
    std::uint32_t* At(int x, int y) const { return pixels + y * width + x; }
};
struct Tester {
    void* table;                              // 0x0
    void* directDraw;                         // 0x4
    void* target;                             // 0x8
    void* texture;                            // 0xc
    void* otherTexture;                       // 0x10
    void* direct3D;                           // 0x14
    void* device;                             // 0x18
    void* settings;                           // 0x1c: the key of Windows' registry with the results
    int card[4];                              // 0x20: its number
    Text driver;                              // 0x30
    Text cardName;                            // 0x4c
    TestImage image;                          // 0x68
    Text error;                               // 0x78
    Text notice;                              // 0x94
    int leastMemory;                          // 0xb0
    int wantedMemory;                         // 0xb4
    bool mayKeepResults;                      // 0xb8
    bool hasNewResults;                       // 0xb9
    bool works;                               // 0xba: was tested now, not read
    int driverYear;                           // 0xbc
};
static_assert(In32Bits(sizeof(Tester) == 0xC0));

// The functions of a set of pictures.
using ImageSet = D3DInterface::ImageSet;
inline void Images_Construct(ImageSet* images, const char* order, const char* room) { return Same<void>(containers::NumberSet_Construct, images, order, room); }
inline void Images_Destruct(ImageSet* images) { return Same<void>(containers::NumberSet_FreeAll, images); }
inline void Images_Empty(ImageSet* images) { return Same<void>(containers::NumberSet_Clear, images); }
inline void Images_Add(ImageSet* images, TreeAdded<ImageSet::Node>* added, PixelImage* const* image) { return Same<void>(containers::NumberSet_Add, images, added, image); }
inline int Images_Remove(ImageSet* images, PixelImage* const* image) { return Same<int>(containers::NumberSet_EraseKey, images, image); }

// The DirectDraw side of the program: the window's surfaces, the screen's picture and the pointer.
struct Proportion {  // of a screen's sides, as 4 to 3
    int across, down;
    bool operator==(const Proportion&) const = default;
};
struct DDInterface {
    void* table;                              // 0x0
    int pixelBits;                            // 0x4: of the screen
    std::uint32_t colourMasks[3];             // 0x8: red, green, blue; so are all lists of three
    int colourBits[3];                        // 0x14
    int colourShifts[3];                      // 0x20
    char* app;                                // 0x2c
    D3DInterface* card;                       // 0x30
    struct Tester* tester;                    // 0x34
    bool usesCard;                            // 0x38
    CriticalSection busy;                     // 0x3c
    bool redrawing;                           // 0x54: the pointer waits until that is done
    void* oldDirectDraw;                      // 0x58
    void* directDraw;                         // 0x5c
    void* primary;                            // 0x60: what the screen shows
    void* videoSurface;                       // 0x64
    void* drawSurface;                        // 0x68
    void* stretching[4];                      // 0x6c: from the largest size down
    int width;                                // 0x7c
    int height;                               // 0x80
    Proportion proportion;                    // 0x84
    int screenWidth;                          // 0x8c
    int screenHeight;                         // 0x90
    Proportion screenProportion;              // 0x94
    bool hasEdges;                            // 0x9c: the picture has not the size of what is shown
    int fullWidth;                            // 0xa0: what is shown without stretching
    int fullHeight;                           // 0xa4
    Proportion fullProportion;                // 0xa8
    Rect shown;                               // 0xb0
    int wantedBits;                           // 0xc0
    int frequency;                            // 0xc4
    unsigned millisecondsPerFrame;            // 0xc8
    int missedWaits;                          // 0xcc: redraws in a row that did not find the ray of the screen
    int* limits[3];                           // 0xd0: for the sum of two parts of a colour: what is too much becomes the most
    std::uint32_t shades[3][256];             // 0xdc: a part of a colour from 0 to 255 at its place in a pixel
    bool ready;                               // 0xcdc
    void* window;                             // 0xce0
    bool inWindow;                            // 0xce4
    Image* screenImage;                       // 0xce8
    Image* otherScreenImage;                  // 0xcec
    D3DInterface::ImageSet images;            // 0xcf0
    bool drawsInVideo;                        // 0xd10
    int starts;                               // 0xd14
    int cursorWidth;                          // 0xd18
    int cursorHeight;                         // 0xd1c
    Point nextCursor;                         // 0xd20
    Point cursor;                             // 0xd28
    Image* cursorImage;                       // 0xd30
    bool cursorShown;                         // 0xd34
    void* cursorSurfaces[2];                  // 0xd38: what lies under the pointer; the same with it, for the next drawing
    Image* cursorImages[2];                   // 0xd40: the same two as pictures
    Text error;                               // 0xd48
};
static_assert(In32Bits(sizeof(DDInterface) == 0xD64));

// Of the card.
inline bool& g_cardTakesAnySide = GameVariable<bool>(0x72EB3A);  // not only squares
inline bool& g_redIsHighest = GameVariable<bool>(0x731CCA);  // on the screen
inline bool& g_targetLost = GameVariable<bool>(0x731CC8);
inline int& g_smallestTextureWidth = GameVariable<int>(0x731310);
inline int& g_smallestTextureHeight = GameVariable<int>(0x73130C);
inline int& g_largestTextureWidth = GameVariable<int>(0x730F00);
inline int& g_largestTextureHeight = GameVariable<int>(0x731308);
inline int& g_largestTextureRatio = GameVariable<int>(0x730F04);
inline int& g_textureFormats = GameVariable<int>(0x731314);
inline bool& g_smoothed = GameVariable<bool>(0x731C87);

// Names of the calls for error messages, in the original's own data.
namespace call_name {
constexpr std::uintptr_t MakeDirect3D = 0x6FD2D8, MakeDevice = 0x6FD2F8, Abilities = 0x6EB2E8, FindDirectDraw = 0x6FD31C, NoTexture = 0x6FD330, Lock = 0x6FD340, Unlock = 0x6FD350, Smooth = 0x6FD360, Plain = 0x6FD37C, SetTexture = 0x6FD398, DrawPiece = 0x6FD3AC,
    DrawCut = 0x6FD3C4, DrawTurned = 0x6FD3DC, DrawFullTriangles = 0x6FD3F4, DrawTriangles = 0x6FD414, DrawTrianglePieces = 0x6FD42C, DrawLine = 0x6FD444, FillRect = 0x6FD45C, FillPolygon = 0x6FD474;
}

inline std::uint32_t Packed(const Colour& colour) { return static_cast<std::uint32_t>(colour.alpha << 24 | colour.red << 16 | colour.green << 8 | colour.blue); }
inline std::uint32_t SwappedRedBlue(std::uint32_t pixel) { return (pixel & 0xFF00FF00) | (pixel >> 16 & 0xFF) | (pixel << 16 & 0xFF0000); }
inline void DirectX_GetErrorName(Text* name, int answer) { return Same<void>(static_cast<Text* (*)(Text*, std::uint32_t)>(pvzre::DirectX_GetErrorName), name, answer); }
constexpr int kToTheEnd = -1;
inline Text& g_lastError = GameVariable<Text>(0x7E2CC8);  // of a call to DirectX

int D3DInterface_ClassifyPixelFormat(const SurfacePixels* pixels);
bool D3DInterface_CheckResult(int answer, const char* what);
// Whether the call went well.
inline bool Check(int answer, std::uintptr_t what) { return !D3DInterface_CheckResult(answer, GameText(what)); }
inline void Draw(void* device, Shape shape, const Vertex* vertices, int count, std::uintptr_t what) { Check(CallDirectX(device, kDeviceDraw, shape, kVertexFormat, vertices, count, 0), what); }
inline void UseTexture(void* device, void* texture) { Check(CallDirectX(device, kDeviceSetTexture, 0, texture), call_name::SetTexture); }

void D3DInterface_ClipPoints(int shape, const Rect* clip, const VertexList* from, VertexList* to);
void D3DInterface_DrawPolyClipped(void* device, const Rect* clip, const VertexList* vertices);
void D3DInterface_ClipTriangle(VertexList* vertices);
void D3DInterface_SetLinearFilter(void* device, bool smooth);
void D3DInterface_SetDrawMode(D3DInterface* card, DrawMode mode, const Colour* colour, const PixelImage* image);
bool D3DInterface_CreateImageTexture(D3DInterface* card, PixelImage* image);
bool D3DInterface_BeginDraw(D3DInterface* card);
void D3DInterface_EndDraw(D3DInterface* card);
void* D3DInterface_CreateTextureSurface(void* device, void* directDraw, int width, int height, int format);
void D3DInterface_CopyImageToTexture(void* texture, PixelImage* image, int x, int y, int width, int height, int format);

void D3DInterface_BltClipF(D3DInterface* card, PixelImage* image, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, DrawMode mode);
void D3DInterface_BltTransformed(D3DInterface* card, PixelImage* image, const Rect* clip, const Colour* colour, DrawMode mode, const Rect* part, const Matrix3* matrix, bool smooth, float x, float y, bool aboutMiddle);
void D3DInterface_BltTrianglesTexture(const TextureData* data, void* device, const Triangle* triangles, int count, std::uint32_t colour, float x, float y, const Rect* clip);

TextureData* TextureData_Construct(TextureData* data);
void TextureData_Destruct(TextureData* data);
void TextureData_CheckCreateTextures(TextureData* data, PixelImage* image, void* device, void* directDraw);
void* TextureData_GetTexture(const TextureData* data, int x, int y, int* width, int* height, float* left, float* top, float* right, float* bottom);
}  // namespace pvzre::graphics
