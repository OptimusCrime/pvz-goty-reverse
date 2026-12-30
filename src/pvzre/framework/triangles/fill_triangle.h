#pragma once
// One filler for all triangles: the original has 97 copies of it, one for each layout of the ground and each set of options.
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "framework/triangles/fill_picture.h"

namespace pvzre {
constexpr std::uint32_t kFaintest = 8, kNearlySolid = 0xF0;  // up to 8 nothing is drawn, from 240 on the ground is not mixed in
constexpr int kNextWhole = kFillOne - 1;

// Sums that may leave the range, as the original's do for triangles far outside.
constexpr std::int32_t Plus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
constexpr std::int32_t Minus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }
constexpr std::int64_t Product(std::int64_t a, std::int64_t b) { return static_cast<std::int64_t>(static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(b)); }

// One divided by a length, in 2^32nds; times a length and cut by 32 bits that is a step per pixel.
inline std::int64_t Reciprocal(std::int32_t length) { return (std::int64_t{1} << 48) / length; }
inline std::int32_t StepOf(std::int64_t change, std::int64_t reciprocal) { return static_cast<std::int32_t>(Product(change, reciprocal) >> 32); }
inline std::int64_t Along(std::int32_t step, std::int32_t way) { return Product(step, way) >> 16; }

inline std::int32_t FirstPixel(std::int32_t place) { return Plus(place, kNextWhole) >> 16; }

template <class Format, unsigned kOptions, bool kAdds>
class TriangleFiller {
    using Pixel = typename Format::Pixel;
    static constexpr bool kSmooth = (kOptions & kFillSmooth) != 0, kWhole = (kOptions & kFillWhole) != 0, kCorners = (kOptions & kFillCorners) != 0, kAlpha = (kOptions & kFillAlpha) != 0;
    static constexpr std::size_t kValues = kCorners ? 6 : 2;
    using Values = std::array<std::int32_t, kValues>;  // u, v, then alpha, red, green, blue

    const FillPicture& picture_;
    const FillTint* const whole_;
    std::uint32_t pixelsPerRow_;
    Pixel* row_ = nullptr;
    // The long side, from the top corner to the bottom one, with all values along it.
    std::int32_t longX_ = 0, longStep_ = 0;
    Values values_{}, down_{}, across_{};
    bool longIsLeft_ = false;

    static Values ValuesOf(const FillCorner& c) {
        if constexpr (kCorners) return {c.u, c.v, c.alpha, c.red, c.green, c.blue};
        else return {c.u, c.v};
    }

    void ColourCorner(FillCorner& c) const {
        const auto times = [](std::int32_t& value, std::uint32_t factor) { value = static_cast<std::int32_t>(static_cast<std::uint32_t>(value) * factor >> 8); };
        times(c.alpha, whole_->alpha);
        times(c.red, whole_->red);
        times(c.green, whole_->green);
        times(c.blue, whole_->blue);
    }

    // With both corner colours and a colour of the whole the latter counts twice: ColourCorner has put it into the corners already.
    FillTint TintAt(const Values& at) const {
        if constexpr (kCorners) {
            const auto value = [&at](std::size_t i) { return static_cast<std::uint32_t>(at[i]); };
            if constexpr (kWhole) return {whole_->alpha * value(2) >> 24, whole_->red * value(3) >> 24, whole_->green * value(4) >> 24, whole_->blue * value(5) >> 24};
            else return {value(2) >> 16, value(3) >> 16, value(4) >> 16, value(5) >> 16};
        } else {
            return *whole_;
        }
    }

    void DrawPixel(Pixel* to, const Values& at) const {
        std::uint32_t colour = kSmooth ? SmoothPixel(picture_, at[0], at[1]) : NearestPixel(picture_, at[0], at[1]);
        std::uint32_t alpha = kFullAlpha;
        if constexpr (kAlpha) {
            alpha = colour >> 24;
            if (alpha <= kFaintest) return;
        }
        if constexpr (kCorners || kWhole) {
            const FillTint tint = TintAt(at);
            alpha = alpha * tint.alpha >> 8;
            colour = TimesColour(colour, tint.red, tint.green, tint.blue);
            if constexpr (kSmooth) colour = TimesAlpha(colour, tint.alpha);  // weighted with the picture's own alpha already
        }
        if constexpr (kAdds) {
            *to = Format::Add(*to, kSmooth ? colour : TimesAlpha(colour, alpha));
        } else if constexpr (kAlpha || kCorners || kWhole) {
            *to = alpha >= kNearlySolid ? Format::Copy(colour) : Format::Cover(*to, kSmooth ? colour : TimesAlpha(colour, alpha), alpha);
        } else {
            *to = Format::Copy(colour);
        }
    }

    void DrawRow(std::int32_t left, std::int32_t right) const {
        const std::int32_t start = Plus(left, kNextWhole) & kWholePart;
        std::int32_t count = Minus(Plus(right, kNextWhole) & kWholePart, start) >> 16;
        if (count <= 0) return;
        Values at;
        for (std::size_t i = 0; i < kValues; ++i) at[i] = Plus(static_cast<std::int32_t>(Along(across_[i], Minus(start, longX_))), values_[i]);
        if constexpr (kSmooth) {  // the middle of a pixel is where it counts whole
            at[0] = Minus(at[0], kFillHalf);
            at[1] = Minus(at[1], kFillHalf);
        }
        for (Pixel* to = row_ + (start >> 16); count > 0; --count, ++to) {
            DrawPixel(to, at);
            for (std::size_t i = 0; i < kValues; ++i) at[i] = Plus(at[i], across_[i]);
        }
    }

    // The rows between two corners, the short side going from one to the other.
    void DrawPart(const FillCorner& from, const FillCorner& to) {
        const std::int32_t first = FirstPixel(from.y);
        const std::int32_t rows = FirstPixel(to.y) - first;
        if (rows == 0) return;
        const std::int32_t step = StepOf(Minus(to.x, from.x), Reciprocal(Minus(to.y, from.y)));
        std::int32_t shortX = Plus(from.x, static_cast<std::int32_t>(Along(step, Minus(first << 16, from.y))));
        for (int i = 0; i < rows; ++i) {
            if (longIsLeft_) DrawRow(longX_, shortX);
            else DrawRow(shortX, longX_);
            longX_ = Plus(longX_, longStep_);
            shortX = Plus(shortX, step);
            for (std::size_t k = 0; k < kValues; ++k) values_[k] = Plus(values_[k], down_[k]);
            row_ += pixelsPerRow_;
        }
    }

public:
    TriangleFiller(std::uint32_t pitch, const FillPicture& picture, const FillTint* whole) : picture_(picture), whole_(whole), pixelsPerRow_(pitch / sizeof(Pixel)) {}

    void Draw(FillCorner* corners, void* surface) {
        FillCorner *top = &corners[0], *middle = &corners[1], *bottom = &corners[2];
        if (top->y > middle->y) std::swap(top, middle);
        if (middle->y > bottom->y) std::swap(middle, bottom);
        if (top->y > middle->y) std::swap(top, middle);
        if constexpr (kCorners && kWhole)
            for (int i = 0; i < 3; ++i) ColourCorner(corners[i]);
        const std::int32_t firstRow = FirstPixel(top->y);
        if (firstRow == FirstPixel(bottom->y)) return;

        const std::int64_t perRow = Reciprocal(Minus(bottom->y, top->y));
        const Values above = ValuesOf(*top), below = ValuesOf(*bottom), between = ValuesOf(*middle);
        longStep_ = StepOf(Minus(bottom->x, top->x), perRow);
        const std::int32_t toMiddle = Minus(middle->y, top->y);
        const std::int32_t opposite = Plus(static_cast<std::int32_t>(Along(longStep_, toMiddle)), top->x);  // where the long side is at the middle corner's height
        if (middle->x == opposite) return;
        longIsLeft_ = opposite < middle->x;

        const std::int32_t toFirstRow = Minus(firstRow << 16, top->y);
        const std::int64_t perPixel = Reciprocal(Minus(middle->x, opposite));
        longX_ = Plus(static_cast<std::int32_t>(Along(longStep_, toFirstRow)), top->x);
        for (std::size_t i = 0; i < kValues; ++i) {
            down_[i] = StepOf(Minus(below[i], above[i]), perRow);
            values_[i] = Plus(static_cast<std::int32_t>(Along(down_[i], toFirstRow)), above[i]);
            across_[i] = StepOf(between[i] - Along(down_[i], toMiddle) - above[i], perPixel);
        }
        row_ = static_cast<Pixel*>(surface) + static_cast<std::uint32_t>(firstRow) * pixelsPerRow_;
        DrawPart(*top, *middle);
        DrawPart(*middle, *bottom);
    }
};

template <class Format, unsigned kOptions, bool kAdds = false>
void FillTriangle(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) {
    TriangleFiller<Format, kOptions, kAdds>(pitch, *picture, whole).Draw(corners, surface);
}

// The same with the program's switch for added light. A solid picture in plain white does not look at it, and two of the layouts then draw nothing at all.
template <class Format, unsigned kOptions>
void DrawTriangle(FillCorner* corners, void* surface, std::uint32_t pitch, const FillPicture* picture, const FillTint* whole) {
    if constexpr ((kOptions & ~kFillSmooth) != 0) {
        if (*g_fillAdds) {
            if constexpr (Format::kCanAdd) FillTriangle<Format, kOptions, true>(corners, surface, pitch, picture, whole);
            return;
        }
    }
    FillTriangle<Format, kOptions>(corners, surface, pitch, picture, whole);
}
}  // namespace pvzre
