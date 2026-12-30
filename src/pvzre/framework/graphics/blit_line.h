#pragma once
// Lines pixel by pixel, hard and smooth, on any ground (re/framework_pixels.md; re/framework_textures.md, "Smoothed line on a surface").
#include <cmath>
#include <utility>

#include "framework/graphics/blit_surface.h"

namespace pvzre {
struct Line {
    double startX, startY, endX, endY;
    double Across() const { return endX - startX; }
    double Down() const { return endY - startY; }
    void TurnRound() { std::swap(startX, endX), std::swap(startY, endY); }
};
inline int Whole(double v) { return static_cast<int>(v); }

// Whether a start between two points counts in the steps. The original's copies differ: adding onto 32 bits forgot it, and half clear lines there take the wrong side.
enum class LineStart { ignored, shortSide, alwaysAcross };

// Walks the longer side point by point; a whole number tells when the shorter one is due. It ends where the box around the line ends.
template <LineStart start, class Word, class Sum> void WalkLine(const SurfaceGround<Word>& ground, Line line, const Sum& sum) {
    const double left = line.endX > line.startX ? line.startX : line.endX, right = line.endX < line.startX ? line.startX : line.endX;
    const double top = line.endY > line.startY ? line.startY : line.endY, bottom = line.endY < line.startY ? line.startY : line.endY;
    double across = line.Across(), down = line.Down();
    const bool isFlat = std::fabs(across) > std::fabs(down);
    double &longSide = isFlat ? across : down, &shortSide = isFlat ? down : across;
    if (longSide < 0) {
        longSide = -longSide, shortSide = -shortSide;
        line.TurnRound();
    }
    int turn = 1;
    if (shortSide < 0) shortSide = -shortSide, turn = -1;
    const int longStep = isFlat ? 1 : ground.rowWords, shortStep = turn * (isFlat ? ground.rowWords : 1);
    Word* at = ground.At(Whole(line.startX), Whole(line.startY));
    *at = sum(*at);
    at += longStep;
    const double longStart = isFlat ? line.startX : line.startY, shortStart = isFlat ? line.startY : line.startX, longEnd = isFlat ? line.endX : line.endY;
    int due = Whole(2.0 * shortSide - longSide);
    const int whenDue = Whole((shortSide - longSide) * 2.0), whenNot = Whole(2.0 * shortSide);
    if (start != LineStart::ignored) {
        const double counted = start == LineStart::alwaysAcross ? line.startX : shortStart;
        due = Whole((counted - Whole(counted)) * whenNot + due);
    }
    int across1 = Whole(longStart + 1.0), across2 = Whole(shortStart);
    const int &x = isFlat ? across1 : across2, &y = isFlat ? across2 : across1;
    for (; across1 <= longEnd; ++across1, at += longStep) {
        if (due > 0) {
            due += whenDue;
            across2 += turn;
            at += shortStep;
            if (x < left || y < top || x > right || y > bottom) return;
        } else due += whenNot;
        *at = sum(*at);
    }
}

constexpr double kShareOne = 65536.0;  // shares and slopes are whole numbers with 16 bits behind the point

// Downwards; each step along the longer side is shared by two neighbours. `mix(ground, share)`: share 0 to 255 of the line's colour.
// Both ends in one pixel: the original does not end then, and nor does this. No caller draws such lines.
template <class Word, class Mix> void WalkSmoothLine(const SurfaceGround<Word>& ground, int height, Line line, int alpha, const Mix& mix) {
    if (Whole(line.startY) > Whole(line.endY)) line.TurnRound();
    int x = Whole(line.startX), y = Whole(line.startY);
    const int endX = Whole(line.endX), endY = Whole(line.endY);
    int across = endX - x;
    const int down = endY - y;
    double slopeAcross = line.Across();
    const double slopeDown = line.Down();
    int turn = 1;
    if (across < 0) across = -across, slopeAcross = -slopeAcross, turn = -1;
    const auto cut = [](double v) { return static_cast<std::uint32_t>(static_cast<std::int64_t>(v)); };
    std::uint32_t share = cut(std::fabs(line.startY - y) * std::fabs(line.startX - x) * kShareOne);
    const auto put = [&](Word* at, std::uint32_t part) { *at = mix(*at, alpha == 255 ? part : part * (alpha + 1) >> 8); };
    const auto below = [&] { return share >> 8 & 0xFF; };
    const bool isFlat = across >= down;
    const std::uint32_t slope = cut((isFlat ? slopeDown / slopeAcross : slopeAcross / slopeDown) * kShareOne);
    Word* at = ground.At(x, y);
    put(at, 255 - below());
    for (int left = (isFlat ? across : down) - 1; left != 0; --left) {
        share += slope;
        if (share >= 0x10000) {
            share &= 0xFFFF;
            at += isFlat ? ground.rowWords : turn;
            isFlat ? ++y : x += turn;
        }
        at += isFlat ? turn : ground.rowWords;
        put(at, 255 - below());
        if (isFlat ? y < height - 1 : x < ground.rowWords - 1) put(at + (isFlat ? ground.rowWords : turn), below());
    }
    put(ground.At(endX, endY), 255 - below());
}
}  // namespace pvzre
