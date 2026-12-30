// Matrices of three rows with three numbers, and rectangles with fractions (re/framework_small.md, re/framework_blits.md).
#include "framework/graphics/graphics_shared.h"

namespace pvzre::graphics {
namespace {
constexpr int kSide = 3;
}
struct Matrix3 { float at[kSide][kSide]; };
struct Vector3 { float x, y, z; };

Matrix3* Matrix3_ConstructEmpty(Matrix3* matrix) { return matrix; }
REPLACE(0x5F6B40, 0, Matrix3_ConstructEmpty, ecx)

void Matrix3_SetIdentity(Matrix3* matrix) {
    for (int row = 0; row < kSide; ++row)
        for (int column = 0; column < kSide; ++column) matrix->at[row][column] = row == column ? 1.0f : 0.0f;
}
REPLACE_VOID(0x5F6B50, 0, Matrix3_SetIdentity, ecx)

// Left times right; the result may lie on either of them.
Matrix3* Matrix3_Multiply(const Matrix3* left, Matrix3* result, const Matrix3* right) {
    Matrix3 product;
    for (int row = 0; row < kSide; ++row)
        for (int column = 0; column < kSide; ++column) {
            float sum = 0;
            for (int i = 0; i < kSide; ++i) sum = static_cast<float>(static_cast<double>(left->at[row][i]) * right->at[i][column] + sum);
            product.at[row][column] = sum;
        }
    *result = product;
    return result;
}
REPLACE(0x5F6BB0, 8, Matrix3_Multiply, ecx, s0, s1)

PointF* Matrix3_TransformPoint(const Matrix3* matrix, PointF* result, const PointF* point) {
    const double x = point->x, y = point->y;
    const auto along = [&](const float (&row)[kSide]) { return static_cast<float>(row[0] * x + row[1] * y + row[2]); };
    *result = {along(matrix->at[0]), along(matrix->at[1])};
    return result;
}
REPLACE(0x5F6C70, 8, Matrix3_TransformPoint, ecx, s0, s1)

Vector3* Matrix3_TransformVector(const Matrix3* matrix, Vector3* result, const Vector3* v) {
    const double x = v->x, y = v->y, z = v->z;
    const auto along = [&](const float (&row)[kSide]) { return static_cast<float>(z * row[2] + (y * row[1] + x * row[0])); };
    *result = {along(matrix->at[0]), along(matrix->at[1]), along(matrix->at[2])};
    return result;
}
REPLACE(0x5F6CE0, 8, Matrix3_TransformVector, ecx, s0, s1)

// What two rectangles share; all 0 if they lie apart.
RectDouble* RectDouble_Intersection(const RectDouble* a, RectDouble* shared, const RectDouble* b) {
    const double left = b->x < a->x ? a->x : b->x, top = a->y > b->y ? a->y : b->y;
    const double right = b->x + b->width > a->x + a->width ? a->x + a->width : b->x + b->width, bottom = b->y + b->height > a->y + a->height ? a->y + a->height : b->y + b->height;
    if (right - left < 0 || bottom - top < 0) *shared = {0, 0, 0, 0};
    else *shared = {left, top, right - left, bottom - top};
    return shared;
}
REPLACE(0x5BD0D0, 8, RectDouble_Intersection, ecx, s0, s1)
}  // namespace pvzre::graphics
