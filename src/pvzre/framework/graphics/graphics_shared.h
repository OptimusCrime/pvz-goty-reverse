#pragma once
// Drawing in the framework: canvases, pictures, colours, fonts (re/framework_drawing.md, re/framework_fonts.md, re/framework_textures.md).
// All of it stands in a namespace of its own, because the game's files know the same functions as calls into the original.
#include <cstddef>
#include <cstdint>

#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/widgets/widget_shared.h"  // lists, rows, memory of the original
#include "game/records.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {  // written elsewhere
namespace definitions { struct CellMovement; void Picture_FreeAnimData(CellMovement* cells); }
struct SurfacePicture; bool DDImage_CheckImage3D(SurfacePicture* picture);
}  // namespace pvzre

namespace pvzre {
bool Image_IsOnScreen3D(void* image);
Rect* Rect_Set(Rect* rect, int x, int y, int width, int height);
Rect* Rect_Intersection(Rect* shared, const Rect* a, const Rect* b);
}  // namespace pvzre

namespace pvzre::graphics {
enum class DrawMode : int { Over = 0, Added = 1 };
enum class Align : int { Left = -1, Middle = 0, Right = 1 };
constexpr int kOpaque = 0xFF;

struct PointF { float x, y; };
struct PointD { double x, y; };
struct Matrix3 { float at[3][3]; };
struct RectDouble { double x, y, width, height; };

// How the cells of a picture follow each other.
enum class CellOrder : int { None = 0, Once = 1, ForthAndBack = 2, Loop = 3 };
struct AnimInfo {
    CellOrder order;
    int usualDelay;    // of a cell without a time of its own
    int count;         // cells, forth and back
    Row<int> delays;
    Row<int> cells;    // which one is shown when
    int total;
};
static_assert(In32Bits(offsetof(AnimInfo, delays) == 0xC && offsetof(AnimInfo, cells) == 0x24 && sizeof(AnimInfo) == 0x40));

struct Image {
    void* table;
    bool drawn;
    Text name;
    int width, height;
    int rows, columns;  // of its cells
    AnimInfo* animation;
};
static_assert(In32Bits(offsetof(Image, name) == 8 && offsetof(Image, width) == 0x24 && sizeof(Image) == 0x38));
// Its table of functions, places in bytes.
enum ImageSlot : int {
    kImageDelete = 0, kImagePolyFill3D = 4, kImageFillRect = 8, kImageDrawRect = 0xC, kImageClearRect = 0x10, kImageDrawLine = 0x14, kImageDrawLineSmooth = 0x18, kImageFillScanLines = 0x1C, kImageBlt = 0x24, kImageBltF = 0x28,
    kImageBltRotated = 0x2C, kImageStretchBlt = 0x30, kImageBltMatrix = 0x34, kImageBltTriangles = 0x38, kImageBltMirror = 0x3C, kImageStretchBltMirror = 0x40
};

struct Font {
    void* table;
    int ascent, ascentPadding, height, lineSpacingOffset;
};
static_assert(In32Bits(sizeof(Font) == 0x14));
enum FontSlot : int {
    kFontDelete = 0, kFontAscent = 4, kFontAscentPadding = 8, kFontDescent = 0xC, kFontHeight = 0x10, kFontLineSpacingOffset = 0x14, kFontLineSpacing = 0x18, kFontStringWidth = 0x1C, kFontCharWidth = 0x20, kFontCharWidthKern = 0x24,
    kFontDrawString = 0x28, kFontDuplicate = 0x2C
};

// What a canvas remembers and can put back.
struct GraphicsState {
    Image* target;
    float x, y;                // added to every place
    float scaleX, scaleY;
    float originX, originY;    // the point that stays where it is when scaled
    Rect clip;
    Colour colour;
    Font* font;
    DrawMode mode;
    bool colorizeImages;       // else pictures are drawn in their own colours
    bool fastStretch;
    bool readsColourCodes;     // in texts
    bool linearBlend;
    bool is3D;
    char unused[3];
};
static_assert(In32Bits(sizeof(GraphicsState) == 0x4C));
struct Graphics { void* table; GraphicsState now; int unused[3]; Chain<GraphicsState> kept; };
static_assert(In32Bits(offsetof(Graphics, kept) == 0x5C && sizeof(Graphics) == 0x78));

struct SharedImage { Image* image; int users; };
struct SharedImageRef { SharedImage* shared; Image* own; bool deletesOwn; };  // its own one comes first

// Variables of the original.
inline Colour& g_white = GameVariable<Colour>(0x7AACA8);
inline Image& g_noImage = GameVariable<Image>(0x7AAC70);  // what a canvas without a picture draws on

inline constexpr GamePlace<const void> g_imageKind{0x72D494};

// Parts of the library and of other areas that stay calls.
inline Row<int>* Numbers_Construct(Row<int>* row) { return Same<Row<int>*>(containers::IntVector_Construct, row); }
inline Row<int>* Numbers_ConstructCopy(Row<int>* row, const Row<int>* from) { return Same<Row<int>*>(containers::IntVector_ConstructCopy, row, from); }
inline void Numbers_Resize(Row<int>* row, int count, int value) { return Same<void>(containers::IntVector_Resize, row, count, value); }
inline void States_Construct(Chain<GraphicsState>* list) { return Same<void>(containers::GraphicsList_Construct, list); }
inline void States_Destruct(Chain<GraphicsState>* list) { return Same<void>(containers::AddressList_Destruct, list); }
inline void States_AddLast(Chain<GraphicsState>* list, const GraphicsState* state) { return Same<void>(containers::GraphicsList_AddLast, list, state); }
inline GraphicsState* States_Last(Chain<GraphicsState>* list) { return Same<GraphicsState*>(containers::AddressList_LastValue, list); }
inline void States_RemoveLast(Chain<GraphicsState>* list) { return Same<void>(containers::AddressList_RemoveLast, list); }
inline void AnimInfo_Destruct(AnimInfo* animation) { return Same<void>(definitions::Picture_FreeAnimData, animation); }

// The object if it is a picture of the graphics card's side, else nothing.
inline Image* AsCardImage(const Image* image) { return static_cast<Image*>(Library_CastTo(const_cast<Image*>(image), 0, g_imageKind, g_cardPictureKind, 0)); }
inline bool DDImage_CheckImage3D(Image* image) { return Same<bool>(static_cast<bool (*)(SurfacePicture*)>(pvzre::DDImage_CheckImage3D), image); }
inline const char* LettersOf(const Text& text) { return text.capacity < sizeof text.inside ? text.inside : text.elsewhere; }
inline void MakeEmpty(Text& text) {
    text.capacity = sizeof text.inside - 1;
    text.size = 0;
    text.inside[0] = 0;
}
struct OwnText : Text {  // given back at the end of its block of code
    OwnText() { MakeEmpty(*this); }
    ~OwnText() { String_Free(this); }
    OwnText(const OwnText&) = delete;
    OwnText& operator=(const OwnText&) = delete;
};

// The object is destroyed and, if the lowest bit says so, its memory given back: the first function of every table.
template <class Object> Object* DeleteWith(Object* object, int how, void (*destruct)(Object*)) {
    destruct(object);
    if (how & 1) Library_Delete(object);
    return object;
}

int Color_ToInt(const Colour* colour);
Colour* Color_ConstructFromInt(Colour* colour, int packed);

SharedImageRef* SharedImageRef_ConstructEmpty(SharedImageRef* ref);
SharedImageRef* SharedImageRef_ConstructCopy(SharedImageRef* ref, const SharedImageRef* from);
SharedImageRef* SharedImageRef_Assign(SharedImageRef* ref, const SharedImageRef* from);
Image* SharedImageRef_GetImage(const SharedImageRef* ref);
SharedImageRef* SharedImageRef_AssignImage(SharedImageRef* ref, Image* own);
Image* SharedImageRef_GetAsMemoryImage(const SharedImageRef* ref);
void SharedImageRef_Destruct(SharedImageRef* ref);

Font* Font_Construct(Font* font);
Font* Font_ConstructCopy(Font* font, const Font* from);
void Font_Destruct(Font* font);

Graphics* Graphics_Construct(Graphics* g, Image* target);
Graphics* Graphics_ConstructCopy(Graphics* g, const Graphics* from);
void Graphics_Destruct(Graphics* g);
void Graphics_SetColor(Graphics* g, const Colour* colour);
void Graphics_ClipRect(Graphics* g, int x, int y, int width, int height);
void Graphics_DrawImagePart(Graphics* g, Image* image, int x, int y, const Rect* part);
void Graphics_DrawImagePartStretched(Graphics* g, Image* image, const Rect* place, const Rect* part);
void Graphics_DrawString(Graphics* g, const Text* text, int x, int y);
PointF* Matrix3_TransformPoint(const Matrix3* matrix, PointF* result, const PointF* point);
Matrix3* Matrix3_Multiply(const Matrix3* left, Matrix3* result, const Matrix3* right);
Matrix3* Matrix3_Construct(Matrix3* matrix);
void Matrix3_Translate(Matrix3* matrix, float x, float y);
void Matrix3_Rotate(Matrix3* matrix, float angle);
void Matrix3_Scale(Matrix3* matrix, float x, float y);

// A canvas for one block of code: changes on it leave the first one alone.
struct OwnGraphics : Graphics {
    explicit OwnGraphics(const Graphics* from) { Graphics_ConstructCopy(this, from); }
    explicit OwnGraphics(Image* target) { Graphics_Construct(this, target); }
    ~OwnGraphics() { Graphics_Destruct(this); }
    OwnGraphics(const OwnGraphics&) = delete;
    OwnGraphics& operator=(const OwnGraphics&) = delete;
};
}  // namespace pvzre::graphics
