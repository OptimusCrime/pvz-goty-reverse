#pragma once
// Pictures: what each can do, those in memory, those of the card. See virtual_call.h.
#include <cstdint>
#include "framework/tables/virtual_call.h"

namespace pvzre {
enum class BlitMode : int;
struct Colour;
struct CornerTriangle;
struct CoveredRow;
struct FillLine;
struct Matrix3;
struct Picture;
struct Rect;
struct ScreenInterface;
struct Shift;
struct Text;

struct PictureTable {
    Entry<void*(int how)> Delete;                                                                               // 0x0
    Entry<bool(const Shift* corners, int count, const Rect* clip, const Colour* colour, BlitMode mode, int x, int y, bool isConvex)> PolyFill3D;  // 0x4
    Entry<void(const Rect* where, const Colour* colour, BlitMode)> FillRect;                                    // 0x8
    Entry<void(const Rect* where, const Colour* colour, BlitMode mode)> DrawRect;                               // 0xc
    Entry<void(const Rect* where)> ClearRect;                                                                   // 0x10
    Entry<void(double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode)> DrawLine;  // 0x14
    Entry<void(double startX, double startY, double endX, double endY, const Colour* colour, BlitMode mode)> DrawLineAA;  // 0x18
    Entry<void(const FillLine* lines, int count, const Colour* colour, BlitMode mode)> FillScanLines;           // 0x1c
    Entry<void(const CoveredRow* rows, int count, const Colour* colour, BlitMode, const std::uint8_t* covers, int coverX, int coverY, int coverWidth, int)> FillScanLinesWithCoverage;  // 0x20
    Entry<void(Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode)> Blt;      // 0x24
    Entry<void(Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode)> BltF;  // 0x28
    Entry<void(Picture* source, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, double angle, float centreX, float centreY)> BltRotated;  // 0x2c
    Entry<void(Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast)> StretchBlt;  // 0x30
    Entry<void(Picture* source, float x, float y, const Matrix3* matrix, const Rect* clip, const Colour* colour, BlitMode mode, const Rect* part, bool isSmooth)> BltMatrix;  // 0x34
    Entry<void(Picture* source, const CornerTriangle* triangles, int count, const Rect* clip, const Colour* colour, BlitMode mode, float x, float y, bool isSmooth)> BltTrianglesTex;  // 0x38
    Entry<void(Picture* source, int x, int y, const Rect* part, const Colour* colour, BlitMode mode)> BltMirror;  // 0x3c
    Entry<void(Picture* source, const Rect* where, const Rect* part, const Rect* clip, const Colour* colour, BlitMode mode, bool isFast)> StretchBltMirror;  // 0x40
};

struct MemoryPictureTable : PictureTable {
    Entry<void*(const ScreenInterface* screen)> GetNativeAlphaData;                       // 0x44
    Entry<std::uint8_t*()> GetRLAlphaData;                                                // 0x48
    Entry<std::uint8_t*(const ScreenInterface* screen)> GetRLAdditiveData;                // 0x4c
    Entry<void()> PurgeBits;                                                              // 0x50
    Entry<void()> DeleteSWBuffers;                                                        // 0x54
    Entry<void()> Delete3DBuffers;                                                        // 0x58
    Entry<void()> DeleteExtraBuffers;                                                     // 0x5c
    Entry<void()> ReInit;                                                                 // 0x60
    Entry<void()> BitsChanged;                                                            // 0x64
    Entry<void()> CommitBits;                                                             // 0x68
    Entry<void()> DeleteNativeData;                                                       // 0x6c
    Entry<void()> Clear;                                                                  // 0x70
    Entry<void(const std::uint32_t* bits, int width, int height, bool commits)> SetBits;  // 0x74
    Entry<void(int width, int height)> Create;                                            // 0x78
    Entry<std::uint32_t*()> GetBits;                                                      // 0x7c
    Entry<void(bool hasClearPixels, bool isPartlyClear)> SetImageMode;                    // 0x80
    Entry<void(bool changesOften)> SetVolatile;                                           // 0x84
    Entry<bool()> Palletize;                                                              // 0x88
};

struct SurfacePictureTable : MemoryPictureTable {
    Entry<void(bool isInCardMemory)> SetVideoMemory;                                                            // 0x8c
    Entry<void()> SetColorKey;                                                                                  // 0x90
    Entry<void(const Rect* where, const Colour* colour)> NormalFillRect;                                        // 0x94
    Entry<void(const Rect* where, const Colour* colour)> AdditiveFillRect;                                      // 0x98
    Entry<void(Picture* source, int x, int y, const Rect* part, const Colour* colour)> NormalBlt;               // 0x9c
    Entry<void(Picture* source, int x, int y, const Rect* part, const Colour* colour)> AdditiveBlt;             // 0xa0
    Entry<void(double startX, double startY, double endX, double endY, const Colour* colour)> NormalDrawLine;   // 0xa4
    Entry<void(double startX, double startY, double endX, double endY, const Colour* colour)> AdditiveDrawLine;  // 0xa8
    Entry<void(double startX, double startY, double endX, double endY, const Colour* colour)> NormalDrawLineAA;  // 0xac
    Entry<void(double startX, double startY, double endX, double endY, const Colour* colour)> AdditiveDrawLineAA;  // 0xb0
    Entry<void(Picture* source, int x, int y, const Rect* part, const Colour* colour)> NormalBltMirror;         // 0xb4
    Entry<void(Picture* source, int x, int y, const Rect* part, const Colour* colour)> AdditiveBltMirror;       // 0xb8
    Entry<bool()> LockSurface;                                                                                  // 0xbc
    Entry<bool()> UnlockSurface;                                                                                // 0xc0
    Entry<void(void* surface)> SetSurface;                                                                      // 0xc4
    Entry<void(const Text* path, const Text* name)> WriteToCache;                                               // 0xc8
};
}  // namespace pvzre
