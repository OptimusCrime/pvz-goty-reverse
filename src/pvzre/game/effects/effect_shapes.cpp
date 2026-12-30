// Matrices of nine numbers, row after row, and a place in a shape of four corners (re/drawing.md).
#include <algorithm>
#include <cmath>

#include "game/effects/animation_shared.h"
#include "game/effects/triangles_shared.h"

namespace pvzre {
namespace effects {
namespace {
constexpr int kSide = 3;
double Product(float a, float b) { return static_cast<double>(a) * b; }
float Difference(float a, float b) { return static_cast<float>(static_cast<double>(a) - b); }
}  // namespace

// The result may be one of the two.
void Matrix_Multiply(float* result, const float* a, const float* b) {
    float all[kSide * kSide];
    for (int row = 0; row < kSide; ++row) {
        for (int column = 0; column < kSide; ++column) {
            const float* const left = a + kSide * row;
            all[kSide * row + column] = static_cast<float>(Product(left[0], b[column]) + Product(left[1], b[kSide + column]) + Product(left[2], b[2 * kSide + column]));
        }
    }
    std::copy(all, all + kSide * kSide, result);
}
REPLACE_VOID(0x5212B0, 0, Matrix_Multiply, s0, ecx, eax)

// Made larger, turned and moved. A turn goes against the clock on the screen.
void Matrix_FromScaleAngle(float* matrix, float x, float y, float angle, float scaleX, float scaleY) {
    const float back = -static_cast<float>(std::sin(static_cast<double>(angle))), along = static_cast<float>(std::cos(static_cast<double>(angle)));
    const float all[] = {
        static_cast<float>(Product(along, scaleX)), static_cast<float>(Product(-back, scaleY)), x,
        static_cast<float>(Product(back, scaleX)), static_cast<float>(Product(along, scaleY)), y,
        0, 0, 1};
    std::copy(all, all + kSide * kSide, matrix);
}
REPLACE_VOID(0x5209C0, 0, Matrix_FromScaleAngle, esi, s0, s1, s2, s3, s4)

// Whether it can be turned round at all is not asked.
void Matrix_Invert(float* result, const float* m) {
    const auto minor = [&](int a, int b, int c, int d) { return Product(m[a], m[b]) - Product(m[c], m[d]); };
    const float determinant = static_cast<float>(minor(8, 4, 7, 5) * m[0] - minor(8, 3, 6, 5) * m[1] + minor(7, 3, 6, 4) * m[2]);
    const float part = static_cast<float>(1.0 / determinant);
    const float all[] = {
        static_cast<float>(minor(8, 4, 7, 5) * part), static_cast<float>(minor(2, 7, 8, 1) * part), static_cast<float>(minor(5, 1, 2, 4) * part),
        static_cast<float>(minor(6, 5, 8, 3) * part), static_cast<float>(minor(0, 8, 2, 6) * part), static_cast<float>(minor(2, 3, 5, 0) * part),
        static_cast<float>(minor(7, 3, 6, 4) * part), static_cast<float>(minor(6, 1, 7, 0) * part), static_cast<float>(minor(0, 4, 3, 1) * part)};
    std::copy(all, all + kSide * kSide, result);
}
REPLACE_VOID(0x521180, 0, Matrix_Invert, s0, eax)

// The corners go round clockwise on the screen; a place on an edge is inside.
bool Point_InFourCorners(const Point* corners, const Point* point) {
    constexpr int kCorners = 4;
    for (int i = 0; i < kCorners; ++i) {
        const Point &from = corners[i], &to = corners[(i + 1) % kCorners];
        const float alongX = Difference(to.x, from.x), alongY = Difference(to.y, from.y), offX = Difference(point->x, from.x), offY = Difference(point->y, from.y);
        if (static_cast<float>(Product(offX, -alongY) + Product(offY, alongX)) < 0) return false;
    }
    return true;
}
REPLACE(0x521BD0, 0, Point_InFourCorners, edx, esi)

Point* PointF_Clear(Point* point) { *point = {0, 0}; return point; }
REPLACE(0x44B260, 0, PointF_Clear, ecx)

float Math_Floor(float value) { return static_cast<float>(std::floor(static_cast<double>(value))); }
REPLACE_VOID(0x471B80, 0, Math_Floor, s0)

// Only the colours of the corners are set: they say whether one is given.
void TriangleGroup_Clear(Triangles* triangles) {
    for (Corner& corner : triangles->corners) corner.colour = 0;
    triangles->picture = nullptr;
    triangles->count = triangles->mode = 0;
}
REPLACE_VOID(0x44A860, 0, TriangleGroup_Clear, eax)

struct CharacterPlace { char character; Rect place; };
CharacterPlace* CharRect_Set(CharacterPlace* entry, const Rect* place, const char* character) {
    entry->character = *character;
    entry->place = *place;
    return entry;
}
REPLACE(0x522B90, 0, CharRect_Set, eax, ecx, edx)
}  // namespace effects
}  // namespace pvzre
