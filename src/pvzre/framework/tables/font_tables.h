#pragma once
// Fonts: what each can do, and those made of pictures. See virtual_call.h.
#include <cstdint>
#include "framework/tables/virtual_call.h"

namespace pvzre {
struct Colour;
struct Graphics;
struct Rect;
struct RectList;
struct Text;

struct FontTable {
    Entry<void*(int how)> Delete;                                                                               // 0x0
    Entry<int()> GetAscent;                                                                                     // 0x4
    Entry<int()> GetAscentPadding;                                                                              // 0x8
    Entry<int()> GetDescent;                                                                                    // 0xc
    Entry<int()> GetHeight;                                                                                     // 0x10
    Entry<int()> GetLineSpacingOffset;                                                                          // 0x14
    Entry<int()> GetLineSpacing;                                                                                // 0x18
    Entry<int(const Text* text)> StringWidth;                                                                   // 0x1c
    Entry<int(char letter)> CharWidth;                                                                          // 0x20
    Entry<int(char letter, char before)> CharWidthKern;                                                         // 0x24
    Entry<void(Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect* clip)> DrawString;  // 0x28
    Entry<void*()> Duplicate;                                                                                   // 0x2c
};

struct ImageFontTable : FontTable {
    Entry<void()> GenerateActiveFontLayers;                                                                     // 0x30
    Entry<void(Graphics* g, int x, int y, const Text* text, const Colour* colour, const Rect*, RectList* places, int* width)> DrawStringEx;  // 0x34
    Entry<void(int pointSize)> SetPointSize;                                                                    // 0x38
    Entry<int()> GetPointSize;                                                                                  // 0x3c
    Entry<void(double scale)> SetScale;                                                                         // 0x40
    Entry<int()> GetDefinedPointSize;                                                                           // 0x44
    Entry<bool(const Text* tag)> AddTag;                                                                        // 0x48
    Entry<bool(const Text* tag)> RemoveTag;                                                                     // 0x4c
    Entry<bool(const Text* tag)> HasTag;                                                                        // 0x50
    Entry<Text*(Text* value, const Text* name)> GetDefine;                                                      // 0x54
    Entry<void()> Prepare;                                                                                      // 0x58
    Entry<void(const Text* path, const Text* name)> WriteToCache;                                               // 0x5c
};
}  // namespace pvzre
