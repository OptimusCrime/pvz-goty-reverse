// Pictures: what all kinds share, and the times and order of their cells (re/framework_drawing.md, re/framework_textures.md).
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
namespace {
void* const kImageTable = reinterpret_cast<void*>(0x6FDD94);
void* const kNativeDisplayTable = reinterpret_cast<void*>(0x6FDCBC);

void Fill(Image* image, const Rect& place, const Colour* colour, DrawMode mode) { CallVirtual<void>(image, kImageFillRect, &place, colour, mode); }
void DropAnimation(Image* image) {
    if (!image->animation) return;
    AnimInfo_Destruct(image->animation);
    Widget_FreeBlock(image->animation);
}
}  // namespace

// The format of the screen: masks, shifts and bits of the colours.
struct NativeDisplay { void* table; int values[10]; };
static_assert(sizeof(NativeDisplay) == 0x2C);
struct FillLine { int y, x, width; };

NativeDisplay* NativeDisplay_Construct(NativeDisplay* display) {
    *display = {kNativeDisplayTable, {}};
    return display;
}
REPLACE(0x5A0F60, 0, NativeDisplay_Construct, ecx)

void NativeDisplay_Destruct(NativeDisplay* display) { display->table = kNativeDisplayTable; }
REPLACE_VOID(0x5A1010, 0, NativeDisplay_Destruct, ecx)

NativeDisplay* NativeDisplay_Delete(NativeDisplay* display, int how) { return DeleteWith(display, how, NativeDisplay_Destruct); }
REPLACE(0x5A0FE0, 4, NativeDisplay_Delete, ecx, s0)

AnimInfo* AnimInfo_Construct(AnimInfo* animation) {
    Numbers_Construct(&animation->delays);
    Numbers_Construct(&animation->cells);
    animation->order = CellOrder::None;
    animation->usualDelay = animation->count = 1;
    return animation;
}
REPLACE(0x5A1340, 0, AnimInfo_Construct, ecx)

AnimInfo* AnimInfo_Copy(AnimInfo* animation, const AnimInfo* from) {
    animation->order = from->order;
    animation->usualDelay = from->usualDelay;
    animation->count = from->count;
    Numbers_ConstructCopy(&animation->delays, &from->delays);
    Numbers_ConstructCopy(&animation->cells, &from->cells);
    animation->total = from->total;
    return animation;
}
REPLACE(0x5A11B0, 4, AnimInfo_Copy, ecx, s0)

void AnimInfo_SetPerFrameDelay(AnimInfo* animation, int cell, int delay) {
    if (animation->delays.Count() <= cell) Numbers_Resize(&animation->delays, cell + 1, 0);
    animation->delays.first[cell] = delay;
}
REPLACE_VOID(0x5A13E0, 8, AnimInfo_SetPerFrameDelay, ecx, s0, s1)

// Works out how many cells are shown and how long it takes. The first and the last one may have times of their own.
void AnimInfo_Compute(AnimInfo* animation, int cells, int firstDelay, int lastDelay) {
    animation->count = cells > 0 ? cells : 1;
    if (animation->usualDelay <= 0) animation->usualDelay = 1;
    if (animation->order == CellOrder::ForthAndBack && animation->count > 1) {  // both ends only once
        Numbers_Resize(&animation->cells, 2 * cells - 2, 0);
        int* next = animation->cells.first;
        for (int i = 0; i < cells; ++i) *next++ = i;
        for (int i = cells - 2; i >= 1; --i) *next++ = i;
    }
    if (animation->cells.Count() != 0) animation->count = animation->cells.Count();
    if (firstDelay > 0) AnimInfo_SetPerFrameDelay(animation, 0, firstDelay);
    if (lastDelay > 0) AnimInfo_SetPerFrameDelay(animation, animation->count - 1, lastDelay);
    if (animation->delays.Count() == 0) {
        animation->total = static_cast<int>(static_cast<unsigned>(animation->usualDelay) * static_cast<unsigned>(animation->count));
    } else {
        animation->total = 0;
        Numbers_Resize(&animation->delays, animation->count, 0);
        for (int i = 0; i < animation->count; ++i) {
            int& delay = animation->delays.first[i];
            if (delay <= 0) delay = animation->usualDelay;
            animation->total += delay;
        }
    }
    if (animation->cells.Count() != 0) Numbers_Resize(&animation->cells, animation->count, 0);
}
REPLACE_VOID(0x5A1460, 12, AnimInfo_Compute, ecx, s0, s1, s2)

Image* Image_Construct(Image* image) {
    image->table = kImageTable;
    MakeEmpty(image->name);
    image->width = image->height = 0;
    image->rows = image->columns = 1;
    image->animation = nullptr;
    image->drawn = false;
    return image;
}
REPLACE(0x5A1030, 0, Image_Construct, ecx)

// Everything but the name.
Image* Image_ConstructCopy(Image* image, const Image* from) {
    image->table = kImageTable;
    MakeEmpty(image->name);
    image->width = from->width;
    image->height = from->height;
    image->rows = from->rows;
    image->columns = from->columns;
    image->drawn = false;
    image->animation = from->animation ? AnimInfo_Copy(static_cast<AnimInfo*>(Widget_NewBlock(sizeof(AnimInfo))), from->animation) : nullptr;
    return image;
}
REPLACE(0x5A10C0, 4, Image_ConstructCopy, ecx, s0)

void Image_Destruct(Image* image) {
    image->table = kImageTable;
    DropAnimation(image);
    String_Free(&image->name);
}
REPLACE_VOID(0x5A1250, 0, Image_Destruct, ecx)

Image* Image_Delete(Image* image, int how) { return DeleteWith(image, how, Image_Destruct); }
REPLACE(0x5A1090, 4, Image_Delete, ecx, s0)

void Image_CopyAttributes(Image* image, const Image* from) {
    image->columns = from->columns;
    image->rows = from->rows;
    DropAnimation(image);
    image->animation = nullptr;
    if (from->animation) image->animation = AnimInfo_Copy(static_cast<AnimInfo*>(Widget_NewBlock(sizeof(AnimInfo))), from->animation);
}
REPLACE_VOID(0x5A1800, 4, Image_CopyAttributes, ecx, s0)

int Image_GetWidth(const Image* image) { return image->width; }
REPLACE(0x5A12C0, 0, Image_GetWidth, ecx)

int Image_GetHeight(const Image* image) { return image->height; }
REPLACE(0x5A12E0, 0, Image_GetHeight, ecx)

int Image_CellHeight(const Image* image) { return image->height / image->rows; }
REPLACE(0x5A1300, 0, Image_CellHeight, ecx)

int Image_CellWidth(const Image* image) { return image->width / image->columns; }
REPLACE(0x5A1320, 0, Image_CellWidth, ecx)

// The frame lies around width and height: one pixel more each way.
void Image_DrawRect(Image* image, const Rect* place, const Colour* colour, DrawMode mode) {
    Fill(image, {place->x, place->y, place->width + 1, 1}, colour, mode);
    Fill(image, {place->x, place->y + place->height, place->width + 1, 1}, colour, mode);
    Fill(image, {place->x, place->y + 1, 1, place->height - 1}, colour, mode);
    Fill(image, {place->x + place->width, place->y + 1, 1, place->height - 1}, colour, mode);
}
REPLACE_VOID(0x5A1900, 12, Image_DrawRect, ecx, s0, s1, s2)

void Image_FillScanLines(Image* image, const FillLine* lines, int count, const Colour* colour, DrawMode mode) {
    for (int i = 0; i < count; ++i) Fill(image, {lines[i].x, lines[i].y, lines[i].width, 1}, colour, mode);
}
REPLACE_VOID(0x5A1A10, 16, Image_FillScanLines, ecx, s0, s1, s2, s3)

// Is it the screen's own picture, with a graphics card behind it?
bool Image_IsScreen3D(const Image* image) {
    Image* card = AsCardImage(image);
    return card && DDImage_CheckImage3D(card);
}
REPLACE(0x571DE0, 0, Image_IsScreen3D, s0)

// What this kind of picture can not do.
void Image_DrawLine(Image* /*image*/, double /*x1*/, double /*y1*/, double /*x2*/, double /*y2*/, const Colour* /*colour*/, DrawMode /*mode*/) {}
REPLACE_VOID(0x5A1A00, 40, Image_DrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)

bool Image_PolyFill3D(Image* /*image*/, const void* /*corners*/, int /*count*/, const Rect* /*clip*/, const Colour* /*colour*/, DrawMode /*mode*/, int /*x*/, int /*y*/, bool /*convex*/) { return false; }
REPLACE(0x5A1A80, 32, Image_PolyFill3D, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

void Image_StretchBltMirror(Image* /*image*/, Image* /*from*/, const Rect* /*to*/, const Rect* /*part*/, const Rect* /*clip*/, const Colour* /*colour*/, DrawMode /*mode*/, bool /*fast*/) {}
REPLACE_VOID(0x5A1A90, 28, Image_StretchBltMirror, ecx, s0, s1, s2, s3, s4, s5, s6)

void Image_BltRotated(Image* /*image*/, Image* /*from*/, float /*x*/, float /*y*/, const Rect* /*part*/, const Rect* /*clip*/, const Colour* /*colour*/, DrawMode /*mode*/, double /*angle*/, float /*centreX*/, float /*centreY*/) {}
REPLACE_VOID(0x5A1AA0, 44, Image_BltRotated, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)

void Image_BltMirror(Image* /*image*/, Image* /*from*/, int /*x*/, int /*y*/, const Rect* /*part*/, const Colour* /*colour*/, DrawMode /*mode*/) {}
REPLACE_VOID(0x5A1AB0, 24, Image_BltMirror, ecx, s0, s1, s2, s3, s4, s5)
}  // namespace pvzre::graphics
