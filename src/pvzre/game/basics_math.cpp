// Small sums on numbers, colours and matrices (re/small_functions.md).
#include <cmath>
#include <cstring>

#include "game/records.h"
#include "replace.h"

namespace pvzre {
struct Spot { float x, y; };
namespace {
constexpr int kFull = 255;
constexpr int Channel(int value) { return value <= 0 ? 0 : value >= kFull ? kFull : value; }
constexpr float Narrow(double value) { return static_cast<float>(value); }
// To the next whole number towards 0; what is too large for one becomes the lowest there is, as the processor does it.
int Whole(double value) { return value > -2147483649.0 && value < 2147483648.0 ? static_cast<int>(value) : -2147483647 - 1; }
}  // namespace

int Round(float value) { return value < 0 ? Whole(value - 0.5) : Whole(value + 0.5); }
REPLACE(0x40AFF0, 0, Round, s0)
float Distance2D(float x, float y, float otherX, float otherY) {
    const double across = static_cast<double>(otherX) - x, down = static_cast<double>(otherY) - y;
    return Narrow(std::sqrt(static_cast<double>(Narrow(across * across + down * down))));
}
REPLACE_VOID(0x40B020, 0, Distance2D, s0, s1, s2, s3)
float Math_Sin(float angle) { return Narrow(std::sin(static_cast<double>(angle))); }
REPLACE_VOID(0x422D30, 0, Math_Sin, s0)
float Math_Cos(float angle) { return Narrow(std::cos(static_cast<double>(angle))); }
REPLACE_VOID(0x436E20, 0, Math_Cos, s0)
float Math_Atan2(float y, float x) { return Narrow(std::atan2(static_cast<double>(y), static_cast<double>(x))); }
REPLACE_VOID(0x46E890, 0, Math_Atan2, s0, s1)
float Math_Floor(float value) { return Narrow(std::floor(static_cast<double>(value))); }
REPLACE_VOID(0x471B80, 0, Math_Floor, s0)
int Float_SameF(float a, float b) { return std::fabs(Narrow(static_cast<double>(a) - b)) < 1e-6f; }
REPLACE(0x474710, 0, Float_SameF, s0, s1)

// A grey that grows lighter and darker again within the period.
Colour* Colour_Flash(Colour* result, int period, int now) {
    constexpr int kSpread = 200, kDarkest = 55;
    const int half = period / 2, away = std::abs(half - now % period);
    const int grey = Channel(away * kSpread / half + kDarkest);
    *result = {grey, grey, grey, kFull};
    return result;
}
REPLACE(0x5213C0, 0, Colour_Flash, edi, esi, s0)

Colour* Colour_Add(Colour* result, const Colour* a, const Colour* b) {
    *result = {0, 0, 0, kFull};  // also when the result is one of the two
    *result = {Channel(a->red + b->red), Channel(a->green + b->green), Channel(a->blue + b->blue), Channel(a->alpha + b->alpha)};
    return result;
}
REPLACE(0x521420, 0, Colour_Add, esi, ebx, edi)

int Color_Multiply(int a, int b) { return Channel(a * b / kFull); }
REPLACE(0x5214C0, 0, Color_Multiply, eax, s0)

Colour* Colour_Multiply(Colour* result, const Colour* a, const Colour* b) {
    *result = {0, 0, 0, kFull};
    *result = {Color_Multiply(a->red, b->red), Color_Multiply(a->green, b->green), Color_Multiply(a->blue, b->blue), Color_Multiply(a->alpha, b->alpha)};
    return result;
}
REPLACE(0x5214F0, 0, Colour_Multiply, esi, edi, ebx)

// Matrices are three rows of three numbers.
void Matrix_FromScaleAngle(float* matrix, float x, float y, float angle, float scaleX, float scaleY) {
    const float sine = Math_Sin(angle), minusSine = -sine, cosine = Math_Cos(angle);
    const float made[9] = {Narrow(static_cast<double>(cosine) * scaleX), Narrow(static_cast<double>(sine) * scaleY), x,
                           Narrow(static_cast<double>(minusSine) * scaleX), Narrow(static_cast<double>(cosine) * scaleY), y, 0, 0, 1};
    std::memcpy(matrix, made, sizeof made);
}
REPLACE_VOID(0x5209C0, 0, Matrix_FromScaleAngle, esi, s0, s1, s2, s3, s4)

void Matrix_Multiply(float* out, const float* left, const float* right) {
    float product[9];
    for (int row = 0; row < 3; ++row) {
        const float* const from = left + 3 * row;
        for (int column = 0; column < 3; ++column)
            product[3 * row + column] = Narrow(static_cast<double>(from[0]) * right[column] + static_cast<double>(from[1]) * right[3 + column] + static_cast<double>(from[2]) * right[6 + column]);
    }
    std::memcpy(out, product, sizeof product);
}
REPLACE_VOID(0x5212B0, 0, Matrix_Multiply, s0, ecx, eax)

void Matrix_Invert(float* out, const float* m) {
    const auto cross = [m](int a, int b, int c, int d) { return static_cast<double>(m[a]) * m[b] - static_cast<double>(m[c]) * m[d]; };
    const float determinant = Narrow(cross(8, 4, 7, 5) * m[0] - cross(8, 3, 6, 5) * m[1] + cross(7, 3, 6, 4) * m[2]);
    const double part = Narrow(1.0 / determinant);
    const float inverse[9] = {Narrow(cross(8, 4, 7, 5) * part), Narrow(cross(2, 7, 8, 1) * part), Narrow(cross(5, 1, 2, 4) * part),
                              Narrow(cross(6, 5, 8, 3) * part), Narrow(cross(0, 8, 2, 6) * part), Narrow(cross(2, 3, 5, 0) * part),
                              Narrow(cross(7, 3, 6, 4) * part), Narrow(cross(6, 1, 7, 0) * part), Narrow(cross(0, 4, 3, 1) * part)};
    std::memcpy(out, inverse, sizeof inverse);
}
REPLACE_VOID(0x521180, 0, Matrix_Invert, s0, eax)

// Is the point on the inner side of all four edges?
bool Point_InFourCorners(const Spot* point, const Spot* corners) {
    for (int i = 0; i < 4; ++i) {
        const Spot &from = corners[i], &to = corners[(i + 1) % 4];
        const float alongX = Narrow(static_cast<double>(to.x) - from.x), alongY = Narrow(static_cast<double>(to.y) - from.y);
        const float awayX = Narrow(static_cast<double>(point->x) - from.x), awayY = Narrow(static_cast<double>(point->y) - from.y);
        if (Narrow(static_cast<double>(awayX) * -alongY + static_cast<double>(awayY) * alongX) < 0) return false;
    }
    return true;
}
REPLACE(0x521BD0, 0, Point_InFourCorners, esi, edx)

void PointF_Set(float* point, float x, float y) {
    point[0] = x;
    point[1] = y;
}
REPLACE_VOID(0x407280, 8, PointF_Set, eax, s0, s1)
float* PointF_Clear(float* point) {
    point[0] = point[1] = 0;
    return point;
}
REPLACE(0x44B260, 0, PointF_Clear, ecx)
}  // namespace pvzre
