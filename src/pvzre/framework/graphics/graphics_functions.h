// The functions of cards, windows, pictures and fonts that the rest of the program calls, with types it need not know.
// For drawing on a canvas: framework/graphics/drawing.h.
#pragma once
#include <cstdint>

#include "framework/graphics/picture_record.h"
#include "framework/texts.h"
#include "game/records.h"

namespace pvzre {
struct App;
struct Program;
}  // namespace pvzre

namespace pvzre::graphics {
enum class DrawMode : int;
enum class DrawingStart : int;
struct AnimInfo;
struct CharData;
struct D3DInterface;
struct DDInterface;
struct Font;
struct FontLayer;
struct Graphics;
struct Image;
struct ImageFont;
struct Matrix3;
using PixelImage = MemoryPicture;
struct Point;
struct PointF;
struct SharedImage;
struct SharedImageRef;
struct SurfaceDescription;
struct SysFont;
struct Tester;
struct Triangle;
struct Vector3;

void AnimInfo_Compute(AnimInfo* animation, int cells, int firstDelay, int lastDelay);
AnimInfo* AnimInfo_Construct(AnimInfo* animation);
AnimInfo* AnimInfo_Copy(AnimInfo* animation, const AnimInfo* from);

Colour* Color_ConstructFromInt(Colour* colour, int packed);

void D3DInterface_Blt(D3DInterface* card, PixelImage* image, float x, float y, const Rect* part, const Colour* colour, DrawMode mode, bool smooth);
void D3DInterface_BltClipF(D3DInterface* card, PixelImage* image, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, DrawMode mode);
void D3DInterface_BltMirror(D3DInterface* card, PixelImage* image, float x, float y, const Rect* part, const Colour* colour, DrawMode mode, bool smooth);
void D3DInterface_BltRotated(D3DInterface* card, PixelImage* image, float x, float y, const Rect* clip, const Colour* colour, DrawMode mode, double angle, float middleX, float middleY, const Rect* part);
void D3DInterface_BltTransformed(D3DInterface* card, PixelImage* image, const Rect* clip, const Colour* colour, DrawMode mode, const Rect* part, const Matrix3* matrix, bool smooth, float x, float y, bool aboutMiddle);
void D3DInterface_BltTriangles(D3DInterface* card, const Triangle* triangles, int count, const Colour* colour, DrawMode mode, PixelImage* image, float x, float y, bool smooth, const Rect* clip);
bool D3DInterface_CheckResult(int answer, const char* what);
void D3DInterface_DrawLine(D3DInterface* card, double x1, double y1, double x2, double y2, const Colour* colour, DrawMode mode);
void D3DInterface_FillPoly(D3DInterface* card, const Point* points, int count, const Rect* clip, const Colour* colour, DrawMode mode, int x, int y);
void D3DInterface_FillRect(D3DInterface* card, const Rect* rect, const Colour* colour, DrawMode mode);
bool D3DInterface_RecoverBits(D3DInterface* , PixelImage* image);
void D3DInterface_StretchBlt(D3DInterface* card, PixelImage* image, const Rect* to, const Rect* part, const Rect* clip, const Colour* colour, DrawMode mode, bool fast, bool mirrored);

bool D3DTester_HasNoErrorText(const Tester* tester);
void D3DTester_TestOrReadResults(Tester* tester, void* window, void* directDraw);

void DDInterface_AddImage(DDInterface* drawing, PixelImage* image);
DDInterface* DDInterface_Construct(DDInterface* drawing, char* app);
int DDInterface_CreateSurface(DDInterface* drawing, const SurfaceDescription* wanted, void** surface, void*);
Image* DDInterface_GetScreenImage(const DDInterface* drawing);
DrawingStart DDInterface_Init(DDInterface* drawing, void* window, bool inWindow);
void DDInterface_MakeDrawSurface(DDInterface* drawing, int width, int height);
bool DDInterface_Redraw(DDInterface* drawing, const Rect* part);
void DDInterface_Remove3DData(DDInterface* drawing, PixelImage* image);
void DDInterface_RemoveImage(DDInterface* drawing, PixelImage* image);
Text* DDInterface_ResultToText(Text* text, unsigned result);
bool DDInterface_SetCursorImage(DDInterface* drawing, Image* image);
void DDInterface_SetCursorPosition(DDInterface* drawing, int x, int y);
void DDInterface_SetVideoOnlyDraw(DDInterface* drawing, bool inVideo);

CharData* FontLayer_GetCharData(FontLayer* layer, char letter);

int Font_GetAscent(const Font* font);

void Graphics_DrawImageBox(Graphics* g, const Rect* to, Image* image);
void Graphics_DrawImageBoxPart(Graphics* g, const Rect* from, const Rect* to, Image* image);

ImageFont* ImageFont_ConstructFromFile(ImageFont* font, void* program, const Text* file);
ImageFont* ImageFont_ConstructLegacy(ImageFont* font, Image* picture, const Text* file);
std::uint8_t ImageFont_GetMappedChar(const ImageFont* font, char letter);
ImageFont* ImageFont_ReadFromCache(const Text* path, const Text* name);

Image* Image_Construct(Image* image);
Image* Image_ConstructCopy(Image* image, const Image* from);
void Image_CopyAttributes(Image* image, const Image* from);
void Image_Destruct(Image* image);

Matrix3* Matrix3_ConstructEmpty(Matrix3* matrix);
Matrix3* Matrix3_Multiply(const Matrix3* left, Matrix3* result, const Matrix3* right);
PointF* Matrix3_TransformPoint(const Matrix3* matrix, PointF* result, const PointF* point);
Vector3* Matrix3_TransformVector(const Matrix3* matrix, Vector3* result, const Vector3* v);

SharedImageRef* SharedImageRef_Assign(SharedImageRef* ref, const SharedImageRef* from);
SharedImageRef* SharedImageRef_AssignImage(SharedImageRef* ref, Image* own);
SharedImageRef* SharedImageRef_AssignShared(SharedImageRef* ref, SharedImage* shared);
SharedImageRef* SharedImageRef_ConstructCopy(SharedImageRef* ref, const SharedImageRef* from);
SharedImageRef* SharedImageRef_ConstructEmpty(SharedImageRef* ref);
SharedImageRef* SharedImageRef_ConstructFromImage(SharedImageRef* ref, SharedImage* shared);
void SharedImageRef_Destruct(SharedImageRef* ref);
Image* SharedImageRef_GetAsMemoryImage(const SharedImageRef* ref);
Image* SharedImageRef_GetImage(const SharedImageRef* ref);
void SharedImageRef_Release(SharedImageRef* ref);

SysFont* SysFont_Construct(SysFont* font, const Text* name, int points, bool bold, bool slanted, bool underlined);
void SysFont_Destruct(SysFont* font);
}  // namespace pvzre::graphics
