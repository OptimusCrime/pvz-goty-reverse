#pragma once
// What the drawing of the level and of the screens shares (re/drawing.md, re/board_life.md).
// To be included after board_drawing.h or, for animations, mode_drawing.h: these two can not stand together.
#include "game/board/board_walk.h"

namespace pvzre {
// A picture of the framework's: several cells of one size beside and under each other.
struct ImageCells { union { char all[0x48];
    AT(0x4, bool, drawnOnce);
    AT(0x24, int, width);
    AT(0x28, int, height);
    AT(0x30, int, columns);
    AT(0x34, int, rows);
    AT(0x44, unsigned, flags);
}; };
inline ImageCells& CellsOf(void* picture) { return *static_cast<ImageCells*>(picture); }

// The state of a page behind its place (re/drawing.md): the clip rectangle, the colour and its switch, how colours are laid over what is there.
constexpr int kClipAt = 0, kColourAt = 4, kModeAt = 9;
constexpr int kLaidOver = 0, kAdded = 1;
inline const Rect& ClipOf(const Graphics& g) { return *reinterpret_cast<const Rect*>(&g.look[kClipAt]); }
inline const Colour& ColourOf(const Graphics& g) { return *reinterpret_cast<const Colour*>(&g.look[kColourAt]); }
inline int ModeOf(const Graphics& g) { return g.look[kModeAt]; }
inline bool IsTinted(const Graphics& g) { return reinterpret_cast<const char*>(&g)[0x48] != 0; }
inline bool IsSmoothed(const Graphics& g) { return reinterpret_cast<const char*>(&g)[0x4B] != 0; }
inline const Colour& TintOf(const Graphics& g) { return IsTinted(g) ? ColourOf(g) : g_white; }

ORIGINAL(0x59FBB0, void, Graphics_SetClipRectOf, (Graphics* g, const Rect* rect), STACK(1) REG(ecx, 0))
ORIGINAL(0x59EAE0, int, Graphics_GetDrawMode, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59EAA0, const Colour*, Graphics_GetColor, (Graphics* g), REG(ecx, 0))
ORIGINAL(0x59F9A0, void, Graphics_DrawImagePartF, (Graphics* g, void* picture, float x, float y, const Rect* part), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))

inline int Nearest(float value) { return Whole(value > 0 ? value + 0.5 : value - 0.5); }
inline bool AlmostEqual(float a, float b) {
    const float apart = static_cast<float>(static_cast<double>(a) - b);
    return (apart < 0 ? -apart : apart) < 1e-6f;
}
inline bool SameColour(const Colour& a, const Colour& b) { return a.red == b.red && a.green == b.green && a.blue == b.blue && a.alpha == b.alpha; }
inline int ShareOf(int a, int b) { return ToByte(static_cast<int>(static_cast<unsigned>(a) * b) / kFull); }  // of two values of 255
inline Colour Mixed(const Colour& a, const Colour& b) { return {ShareOf(a.red, b.red), ShareOf(a.green, b.green), ShareOf(a.blue, b.blue), ShareOf(a.alpha, b.alpha)}; }
// A string of the original's, given back at the end.
struct Words : Text {
    Words() { capacity = 15; size = 0; inside[0] = 0; }
    explicit Words(const char* letters) { String_FromC(this, letters); }
    ~Words() { String_Free(this); }
    Words(const Words&) = delete;
};
struct MadeWords : Words { MadeWords() { capacity = 0; } };  // to be made by the original
inline const char* LettersOf(const Text& text) { return text.capacity >= 16 ? text.elsewhere : text.inside; }
// The page back from where MoveBy took it.
inline void MoveBack(Graphics* g, int x, int y) {
    g->x = static_cast<float>(static_cast<double>(g->x) - x);
    g->y = static_cast<float>(static_cast<double>(g->y) - y);
}
}  // namespace pvzre
