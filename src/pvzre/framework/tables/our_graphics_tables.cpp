#include "framework/tables/our_graphics_tables.h"

namespace pvzre {
// Defined beside the kinds they belong to. A declaration here that does not fit its function does not link.
enum class BlitMode : int;
enum class Encoding : int;
enum class LetterResult : int;
struct Colour;
struct CommandParser;
struct CornerTriangle;
struct CoveredRow;
struct DataElement;
struct EncodingParser;
struct Matrix3;
struct MemoryPicture;
struct Picture;
struct Rect;
struct ScreenInterface;
struct Shift;
struct SurfacePicture;
struct Text;
struct WideText;
template <class Value> struct Chain;
MemoryPicture* MemoryImage_Delete(MemoryPicture* picture, unsigned how);
void MemoryImage_FillRect(MemoryPicture* ground, const Rect* where, const Colour* colour, BlitMode);
void MemoryImage_ClearRect(MemoryPicture* ground, const Rect* where);
void MemoryImage_DrawLine(MemoryPicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode);
void MemoryImage_DrawLineAA(MemoryPicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode);
void MemoryImage_FillScanLinesWithCoverage(MemoryPicture* ground, const CoveredRow* rows, int count, const Colour* colour, BlitMode, const std::uint8_t* covers, int coverX, int coverY, int coverWidth, int);
void MemoryImage_Blt(MemoryPicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode);
void MemoryImage_BltF(MemoryPicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode);
void MemoryImage_BltRotated(MemoryPicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, double angle, float centreX, float centreY);
void MemoryImage_StretchBlt(MemoryPicture* ground, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast);
void MemoryImage_BltMatrix(MemoryPicture* ground, Picture* source, float x, float y, const Matrix3* matrix, const Rect* clip, const Colour* colour, BlitMode mode, const Rect* part, bool isSmooth);
void MemoryImage_BltTrianglesTex(MemoryPicture* ground, Picture* source, const CornerTriangle* triangles, int count, const Rect* clip, const Colour* colour, BlitMode mode, float x, float y, bool isSmooth);
void* MemoryImage_GetNativeAlphaData(MemoryPicture* picture, const ScreenInterface* screen);
std::uint8_t* MemoryImage_GetRLAlphaData(MemoryPicture* picture);
std::uint8_t* MemoryImage_GetRLAdditiveData(MemoryPicture* picture, const ScreenInterface* screen);
void MemoryImage_PurgeBits(MemoryPicture* picture);
void MemoryImage_DeleteSWBuffers(MemoryPicture* picture);
void MemoryImage_Delete3DBuffers(MemoryPicture* picture);
void MemoryImage_DeleteExtraBuffers(MemoryPicture* picture);
void MemoryImage_ReInit(MemoryPicture* picture);
void MemoryImage_BitsChanged(MemoryPicture* picture);
void MemoryImage_CommitBits(MemoryPicture* picture);
void MemoryImage_DeleteNativeData(MemoryPicture* picture);
void MemoryImage_Clear(MemoryPicture* ground);
void MemoryImage_SetBits(MemoryPicture* picture, const std::uint32_t* bits, int width, int height, bool commits);
void MemoryImage_Create(MemoryPicture* picture, int width, int height);
std::uint32_t* MemoryImage_GetBits(MemoryPicture* picture);
void MemoryImage_SetImageMode(MemoryPicture* picture, bool hasClearPixels, bool isPartlyClear);
void MemoryImage_SetVolatile(MemoryPicture* picture, bool changesOften);
bool MemoryImage_Palletize(MemoryPicture* picture);
SurfacePicture* DDImage_Delete(SurfacePicture* picture, unsigned how);
bool DDImage_PolyFill3D(SurfacePicture* ground, const Shift* corners, int count, const Rect* clip, const Colour* colour, BlitMode mode, int x, int y, bool);
void DDImage_FillRect(SurfacePicture* ground, const Rect* where, const Colour* colour, BlitMode mode);
void DDImage_DrawLine(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode);
void DDImage_DrawLineAA(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode);
void DDImage_FillScanLinesWithCoverage(SurfacePicture* ground, CoveredRow* rows, int count, const Colour* colour, BlitMode mode, const std::uint8_t* covers, int coverX, int coverY, int coverWidth, int coverHeight);
void DDImage_Blt(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode);
void DDImage_BltF(SurfacePicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode);
void DDImage_BltRotated(SurfacePicture* ground, Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, double angle, float centreX, float centreY);
void DDImage_StretchBlt(SurfacePicture* ground, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast);
void DDImage_BltMatrix(SurfacePicture* ground, Picture* source, float x, float y, const Matrix3* matrix, const Rect* clip, const Colour* colour, BlitMode mode, const Rect* part, bool isSmooth);
void DDImage_BltTrianglesTex(SurfacePicture* ground, Picture* source, const CornerTriangle* triangles, int count, const Rect* clip, const Colour* colour, BlitMode mode, float x, float y, bool isSmooth);
void DDImage_BltMirror(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode);
void DDImage_StretchBltMirror(SurfacePicture* ground, Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast);
void DDImage_PurgeBits(SurfacePicture* picture);
void DDImage_DeleteExtraBuffers(SurfacePicture* picture);
void DDImage_ReInit(SurfacePicture* picture);
void DDImage_BitsChanged(SurfacePicture* picture);
void DDImage_CommitBits(SurfacePicture* picture);
void DDImage_DeleteNativeData(SurfacePicture* picture);
void DDImage_Create(SurfacePicture* picture, int width, int height);
std::uint32_t* DDImage_GetBits(SurfacePicture* picture);
bool DDImage_Palletize(SurfacePicture* picture);
void DDImage_SetVideoMemory(SurfacePicture* picture, bool isInCardMemory);
void DDImage_SetColorKey(SurfacePicture* ground);
void DDImage_NormalFillRect(SurfacePicture* ground, const Rect* where, const Colour* colour);
void DDImage_AdditiveFillRect(SurfacePicture* ground, const Rect* where, const Colour* colour);
void DDImage_NormalBlt(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour);
void DDImage_AdditiveBlt(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour);
void DDImage_NormalDrawLine(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour);
void DDImage_AdditiveDrawLine(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour);
void DDImage_NormalDrawLineAA(SurfacePicture* ground, double startX, double startY, double endX, double endY, const Colour* colour);
void DDImage_NormalBltMirror(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour);
void DDImage_AdditiveBltMirror(SurfacePicture* ground, Picture* source, int x, int y, const Rect* part, const Colour* colour);
bool DDImage_LockSurface(SurfacePicture* picture);
bool DDImage_UnlockSurface(SurfacePicture* picture);
void DDImage_SetSurface(SurfacePicture* picture, void* surface);
void DDImage_WriteToCache(SurfacePicture* picture, const Text* path, const Text* name);
CommandParser* DescParser_Delete(CommandParser* parser, int flags);
void EncodingParser_SetEncoding(EncodingParser* parser, Encoding encoding);
bool EncodingParser_OpenFile(EncodingParser* parser, const Text* path);
bool EncodingParser_CloseFile(EncodingParser* parser);
bool EncodingParser_AtEnd(EncodingParser* parser);
void EncodingParser_SetStringSource(EncodingParser* parser, const WideText* text);
LetterResult EncodingParser_GetChar(EncodingParser* parser, char16_t* maybeLetter);
bool EncodingParser_PutChar(EncodingParser* parser, const char16_t* letter);
bool EncodingParser_PutString(EncodingParser* parser, const WideText* text);
bool DescParser_Error(CommandParser* parser, const Text* error);
DataElement* DescParser_RunCommand(CommandParser* parser, const Text* name);
bool DescParser_LoadDescriptor(CommandParser* parser, const Text* path);
namespace graphics {
enum class DrawMode : int;
struct ActiveFontLayer;
struct D3DInterface;
struct DDInterface;
struct Element;
struct FillLine;
struct Font;
struct FontData;
struct Graphics;
struct Image;
struct ImageFont;
struct NativeDisplay;
struct SysFont;
struct TestImage;
struct Tester;
Image* Image_Delete(Image* image, int how);
void Image_DrawRect(Image* image, const Rect* place, const Colour* colour, DrawMode mode);
void Image_FillScanLines(Image* image, const FillLine* lines, int count, const Colour* colour, DrawMode mode);
Graphics* Graphics_Delete(Graphics* g, int how);
NativeDisplay* NativeDisplay_Delete(NativeDisplay* display, int how);
D3DInterface* D3DInterface_Delete(D3DInterface* card, int how);
DDInterface* DDInterface_Delete(DDInterface* drawing, int how);
Tester* D3DTester_Delete(Tester* tester, int how);
TestImage* D3DTestImage_Delete(TestImage* image, int how);
Font* Font_Delete(Font* font, int how);
int Font_GetAscent(const Font* font);
int Font_GetAscentPadding(const Font* font);
int Font_GetDescent(const Font* font);
int Font_GetHeight(const Font* font);
int Font_GetLineSpacingOffset(const Font* font);
int Font_GetLineSpacing(const Font* font);
int Font_CharWidth(Font* font, char letter);
int Font_CharWidthKern(Font* font, char letter, char);
SysFont* SysFont_Delete(SysFont* font, int how);
int SysFont_StringWidth(const SysFont* font, const Text* text);
void SysFont_DrawString(const SysFont* font, Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect* clip);
SysFont* SysFont_Duplicate(const SysFont* font);
ImageFont* ImageFont_Delete(ImageFont* font, int how);
int ImageFont_StringWidth(ImageFont* font, const Text* text);
int ImageFont_CharWidth(ImageFont* font, char letter);
int ImageFont_CharWidthKern(ImageFont* font, char letter, char before);
void ImageFont_DrawString(ImageFont* font, Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect* clip);
ImageFont* ImageFont_Duplicate(const ImageFont* font);
void ImageFont_GenerateActiveFontLayers(ImageFont* font);
void ImageFont_DrawStringEx(ImageFont* font, Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect*, Chain<Rect>* places, int* width);
void ImageFont_SetPointSize(ImageFont* font, int pointSize);
int ImageFont_GetPointSize(const ImageFont* font);
void ImageFont_SetScale(ImageFont* font, double scale);
int ImageFont_GetDefinedPointSize(const ImageFont* font);
bool ImageFont_AddTag(ImageFont* font, const Text* tag);
bool ImageFont_RemoveTag(ImageFont* font, const Text* tag);
bool ImageFont_HasTag(const ImageFont* font, const Text* tag);
Text* ImageFont_GetDefine(const ImageFont* font, Text* value, const Text* name);
void ImageFont_Prepare(ImageFont* font);
void ImageFont_WriteToCache(const ImageFont* font, const Text* path, const Text* name);
FontData* FontData_Delete(FontData* data, int how);
bool FontData_Error(FontData* data, const Text* message);
bool FontData_HandleCommand(FontData* data, const Element* list);
ActiveFontLayer* ActiveFontLayer_Delete(ActiveFontLayer* active, int how);
}  // namespace graphics

PictureTable MakePictureTable() {
    PictureTable table{};
    table.Delete = Ours<graphics::Image_Delete>;
    table.PolyFill3D = DoesNothing;
    table.FillRect = DoesNothing;
    table.DrawRect = Ours<graphics::Image_DrawRect>;
    table.ClearRect = DoesNothing;
    table.DrawLine = DoesNothing;
    table.DrawLineAA = DoesNothing;
    table.FillScanLines = Ours<graphics::Image_FillScanLines>;
    table.FillScanLinesWithCoverage = DoesNothing;
    table.Blt = DoesNothing;
    table.BltF = DoesNothing;
    table.BltRotated = DoesNothing;
    table.StretchBlt = DoesNothing;
    table.BltMatrix = DoesNothing;
    table.BltTrianglesTex = DoesNothing;
    table.BltMirror = DoesNothing;
    table.StretchBltMirror = DoesNothing;
    return table;
}

MemoryPictureTable MakeMemoryPictureTable() {
    MemoryPictureTable table{kPictureTable.Ours()};
    table.Delete = Ours<MemoryImage_Delete>;
    table.FillRect = Ours<MemoryImage_FillRect>;
    table.ClearRect = Ours<MemoryImage_ClearRect>;
    table.DrawLine = Ours<MemoryImage_DrawLine>;
    table.DrawLineAA = Ours<MemoryImage_DrawLineAA>;
    table.FillScanLinesWithCoverage = Ours<MemoryImage_FillScanLinesWithCoverage>;
    table.Blt = Ours<MemoryImage_Blt>;
    table.BltF = Ours<MemoryImage_BltF>;
    table.BltRotated = Ours<MemoryImage_BltRotated>;
    table.StretchBlt = Ours<MemoryImage_StretchBlt>;
    table.BltMatrix = Ours<MemoryImage_BltMatrix>;
    table.BltTrianglesTex = Ours<MemoryImage_BltTrianglesTex>;
    table.GetNativeAlphaData = Ours<MemoryImage_GetNativeAlphaData>;
    table.GetRLAlphaData = Ours<MemoryImage_GetRLAlphaData>;
    table.GetRLAdditiveData = Ours<MemoryImage_GetRLAdditiveData>;
    table.PurgeBits = Ours<MemoryImage_PurgeBits>;
    table.DeleteSWBuffers = Ours<MemoryImage_DeleteSWBuffers>;
    table.Delete3DBuffers = Ours<MemoryImage_Delete3DBuffers>;
    table.DeleteExtraBuffers = Ours<MemoryImage_DeleteExtraBuffers>;
    table.ReInit = Ours<MemoryImage_ReInit>;
    table.BitsChanged = Ours<MemoryImage_BitsChanged>;
    table.CommitBits = Ours<MemoryImage_CommitBits>;
    table.DeleteNativeData = Ours<MemoryImage_DeleteNativeData>;
    table.Clear = Ours<MemoryImage_Clear>;
    table.SetBits = Ours<MemoryImage_SetBits>;
    table.Create = Ours<MemoryImage_Create>;
    table.GetBits = Ours<MemoryImage_GetBits>;
    table.SetImageMode = Ours<MemoryImage_SetImageMode>;
    table.SetVolatile = Ours<MemoryImage_SetVolatile>;
    table.Palletize = Ours<MemoryImage_Palletize>;
    return table;
}

SurfacePictureTable MakeSurfacePictureTable() {
    SurfacePictureTable table{kMemoryPictureTable.Ours()};
    table.Delete = Ours<DDImage_Delete>;
    table.PolyFill3D = Ours<DDImage_PolyFill3D>;
    table.FillRect = Ours<DDImage_FillRect>;
    table.DrawLine = Ours<DDImage_DrawLine>;
    table.DrawLineAA = Ours<DDImage_DrawLineAA>;
    table.FillScanLinesWithCoverage = Ours<DDImage_FillScanLinesWithCoverage>;
    table.Blt = Ours<DDImage_Blt>;
    table.BltF = Ours<DDImage_BltF>;
    table.BltRotated = Ours<DDImage_BltRotated>;
    table.StretchBlt = Ours<DDImage_StretchBlt>;
    table.BltMatrix = Ours<DDImage_BltMatrix>;
    table.BltTrianglesTex = Ours<DDImage_BltTrianglesTex>;
    table.BltMirror = Ours<DDImage_BltMirror>;
    table.StretchBltMirror = Ours<DDImage_StretchBltMirror>;
    table.PurgeBits = Ours<DDImage_PurgeBits>;
    table.DeleteExtraBuffers = Ours<DDImage_DeleteExtraBuffers>;
    table.ReInit = Ours<DDImage_ReInit>;
    table.BitsChanged = Ours<DDImage_BitsChanged>;
    table.CommitBits = Ours<DDImage_CommitBits>;
    table.DeleteNativeData = Ours<DDImage_DeleteNativeData>;
    table.Create = Ours<DDImage_Create>;
    table.GetBits = Ours<DDImage_GetBits>;
    table.Palletize = Ours<DDImage_Palletize>;
    table.SetVideoMemory = Ours<DDImage_SetVideoMemory>;
    table.SetColorKey = Ours<DDImage_SetColorKey>;
    table.NormalFillRect = Ours<DDImage_NormalFillRect>;
    table.AdditiveFillRect = Ours<DDImage_AdditiveFillRect>;
    table.NormalBlt = Ours<DDImage_NormalBlt>;
    table.AdditiveBlt = Ours<DDImage_AdditiveBlt>;
    table.NormalDrawLine = Ours<DDImage_NormalDrawLine>;
    table.AdditiveDrawLine = Ours<DDImage_AdditiveDrawLine>;
    table.NormalDrawLineAA = Ours<DDImage_NormalDrawLineAA>;
    table.AdditiveDrawLineAA = DoesNothing;
    table.NormalBltMirror = Ours<DDImage_NormalBltMirror>;
    table.AdditiveBltMirror = Ours<DDImage_AdditiveBltMirror>;
    table.LockSurface = Ours<DDImage_LockSurface>;
    table.UnlockSurface = Ours<DDImage_UnlockSurface>;
    table.SetSurface = Ours<DDImage_SetSurface>;
    table.WriteToCache = Ours<DDImage_WriteToCache>;
    return table;
}

DeletableTable MakeGraphicsTable() {
    DeletableTable table{};
    table.Delete = Ours<graphics::Graphics_Delete>;
    return table;
}

DeletableTable MakeNativeDisplayTable() {
    DeletableTable table{};
    table.Delete = Ours<graphics::NativeDisplay_Delete>;
    return table;
}

DeletableTable MakeCardTable() {
    DeletableTable table{};
    table.Delete = Ours<graphics::D3DInterface_Delete>;
    return table;
}

DeletableTable MakeDrawingTable() {
    DeletableTable table{};
    table.Delete = Ours<graphics::DDInterface_Delete>;
    return table;
}

DeletableTable MakeTesterTable() {
    DeletableTable table{};
    table.Delete = Ours<graphics::D3DTester_Delete>;
    return table;
}

DeletableTable MakeTestImageTable() {
    DeletableTable table{};
    table.Delete = Ours<graphics::D3DTestImage_Delete>;
    return table;
}

FontTable MakeFontTable() {
    FontTable table{};
    table.Delete = Ours<graphics::Font_Delete>;
    table.GetAscent = Ours<graphics::Font_GetAscent>;
    table.GetAscentPadding = Ours<graphics::Font_GetAscentPadding>;
    table.GetDescent = Ours<graphics::Font_GetDescent>;
    table.GetHeight = Ours<graphics::Font_GetHeight>;
    table.GetLineSpacingOffset = Ours<graphics::Font_GetLineSpacingOffset>;
    table.GetLineSpacing = Ours<graphics::Font_GetLineSpacing>;
    table.StringWidth = DoesNothing;
    table.CharWidth = Ours<graphics::Font_CharWidth>;
    table.CharWidthKern = Ours<graphics::Font_CharWidthKern>;
    table.DrawString = DoesNothing;
    table.Duplicate = NotThere;
    return table;
}

FontTable MakeSysFontTable() {
    FontTable table = kFontTable.Ours();
    table.Delete = Ours<graphics::SysFont_Delete>;
    table.StringWidth = Ours<graphics::SysFont_StringWidth>;
    table.DrawString = Ours<graphics::SysFont_DrawString>;
    table.Duplicate = Ours<graphics::SysFont_Duplicate>;
    return table;
}

ImageFontTable MakeImageFontTable() {
    ImageFontTable table{kFontTable.Ours()};
    table.Delete = Ours<graphics::ImageFont_Delete>;
    table.StringWidth = Ours<graphics::ImageFont_StringWidth>;
    table.CharWidth = Ours<graphics::ImageFont_CharWidth>;
    table.CharWidthKern = Ours<graphics::ImageFont_CharWidthKern>;
    table.DrawString = Ours<graphics::ImageFont_DrawString>;
    table.Duplicate = Ours<graphics::ImageFont_Duplicate>;
    table.GenerateActiveFontLayers = Ours<graphics::ImageFont_GenerateActiveFontLayers>;
    table.DrawStringEx = Ours<graphics::ImageFont_DrawStringEx>;
    table.SetPointSize = Ours<graphics::ImageFont_SetPointSize>;
    table.GetPointSize = Ours<graphics::ImageFont_GetPointSize>;
    table.SetScale = Ours<graphics::ImageFont_SetScale>;
    table.GetDefinedPointSize = Ours<graphics::ImageFont_GetDefinedPointSize>;
    table.AddTag = Ours<graphics::ImageFont_AddTag>;
    table.RemoveTag = Ours<graphics::ImageFont_RemoveTag>;
    table.HasTag = Ours<graphics::ImageFont_HasTag>;
    table.GetDefine = Ours<graphics::ImageFont_GetDefine>;
    table.Prepare = Ours<graphics::ImageFont_Prepare>;
    table.WriteToCache = Ours<graphics::ImageFont_WriteToCache>;
    return table;
}

CommandParserTable MakeCommandParserTable() {
    CommandParserTable table{};
    table.Delete = Ours<DescParser_Delete>;
    table.SetEncoding = Ours<EncodingParser_SetEncoding>;
    table.OpenFile = Ours<EncodingParser_OpenFile>;
    table.CloseFile = Ours<EncodingParser_CloseFile>;
    table.AtEnd = Ours<EncodingParser_AtEnd>;
    table.SetStringSource = Ours<EncodingParser_SetStringSource>;
    table.GetChar = Ours<EncodingParser_GetChar>;
    table.PutChar = Ours<EncodingParser_PutChar>;
    table.PutString = Ours<EncodingParser_PutString>;
    table.Error = Ours<DescParser_Error>;
    table.RunCommand = Ours<DescParser_RunCommand>;
    table.HandleCommand = NotThere;
    table.LoadDescriptor = Ours<DescParser_LoadDescriptor>;
    return table;
}

CommandParserTable MakeFontDataTable() {
    CommandParserTable table = kCommandParserTable.Ours();
    table.Delete = Ours<graphics::FontData_Delete>;
    table.Error = Ours<graphics::FontData_Error>;
    table.HandleCommand = Ours<graphics::FontData_HandleCommand>;
    return table;
}

DeletableTable MakeActiveLayerTable() {
    DeletableTable table{};
    table.Delete = Ours<graphics::ActiveFontLayer_Delete>;
    return table;
}

void FillGraphicsTables() {
    kPictureTable.Fill();
    kMemoryPictureTable.Fill();
    kSurfacePictureTable.Fill();
    kGraphicsTable.Fill();
    kNativeDisplayTable.Fill();
    kCardTable.Fill();
    kDrawingTable.Fill();
    kTesterTable.Fill();
    kTestImageTable.Fill();
    kFontTable.Fill();
    kSysFontTable.Fill();
    kImageFontTable.Fill();
    kCommandParserTable.Fill();
    kFontDataTable.Fill();
    kActiveLayerTable.Fill();
}
}  // namespace pvzre
