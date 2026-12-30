// Pictures, lines and areas as lists of corners for the graphics card (re/framework_drawing.md).
#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
namespace {
constexpr float kHalfPixel = 0.5f;  // the card counts from the middle of a pixel

Vertex At(float x, float y, std::uint32_t colour, float u = 0, float v = 0) { return {x, y, 0, 1, colour, 0, u, v}; }
float Sum(double a, double b) { return static_cast<float>(a + b); }
}  // namespace

// Piece by piece, unturned.
void D3DInterface_BltTexture(const TextureData* data, void* device, float x, float y, const Rect* part, const Colour* colour) {
    const int left = part->x, right = left + part->width, top = part->y, bottom = top + part->height;
    const std::uint32_t packed = Packed(*colour);
    if (left >= right || top >= bottom) return;
    float toY = y;
    for (int fromY = top, height; fromY < bottom; fromY += height) {
        float toX = x;
        height = bottom - fromY;
        for (int fromX = left, width; fromX < right; fromX += width) {
            float u, v, u2, v2;
            width = right - fromX;
            height = bottom - fromY;
            void* texture = TextureData_GetTexture(data, fromX, fromY, &width, &height, &u, &v, &u2, &v2);
            const float x1 = toX - kHalfPixel, y1 = toY - kHalfPixel, x2 = Sum(width, x1), y2 = Sum(height, y1);
            const Vertex corners[] = {At(x1, y1, packed, u, v), At(x1, y2, packed, u, v2), At(x2, y1, packed, u2, v), At(x2, y2, packed, u2, v2)};
            UseTexture(device, texture);
            Draw(device, Shape::Strip, corners, 4, call_name::DrawPiece);
            toX = Sum(width, toX);
        }
        toY = Sum(height, toY);
    }
}
REPLACE_VOID(0x56A940, 20, D3DInterface_BltTexture, ecx, s0, s1, s2, s3, s4)

// Piece by piece through a matrix; cut only where a corner lies outside the clip.
void D3DInterface_BltTransformedTexture(const TextureData* data, void* device, const Matrix3* matrix, const Rect* part, const Colour* colour, const Rect* clip, float x, float y, bool aboutMiddle) {
    const int left = part->x, right = left + part->width, top = part->y, bottom = top + part->height;
    const float startX = aboutMiddle ? static_cast<float>(-part->width / 2.0) : 0.0f, startY = aboutMiddle ? static_cast<float>(-part->height / 2.0) : 0.0f;
    const double half = aboutMiddle ? 0 : kHalfPixel;
    const std::uint32_t packed = Packed(*colour);
    if (left >= right || top >= bottom) return;
    float toY = startY;
    for (int fromY = top, height; fromY < bottom; fromY += height) {
        float toX = startX;
        height = bottom - fromY;
        for (int fromX = left, width; fromX < right; fromX += width) {
            float u, v, u2, v2;
            width = right - fromX;
            height = bottom - fromY;
            void* texture = TextureData_GetTexture(data, fromX, fromY, &width, &height, &u, &v, &u2, &v2);
            const float x2 = Sum(width, toX), y2 = Sum(height, toY);
            PointF places[] = {{toX, toY}, {toX, y2}, {x2, toY}, {x2, y2}};
            for (PointF& place : places) {
                PointF turned;
                Matrix3_TransformPoint(matrix, &turned, &place);
                place = {static_cast<float>(turned.x - (half - x)), static_cast<float>(turned.y - (half - y))};
            }
            bool cut = false;
            if (clip)
                for (const PointF& place : places) cut |= place.x < clip->x || place.x >= clip->x + clip->width || place.y < clip->y || place.y >= clip->y + clip->height;
            const Vertex corners[] = {At(places[0].x, places[0].y, packed, u, v), At(places[1].x, places[1].y, packed, u, v2), At(places[2].x, places[2].y, packed, u2, v), At(places[3].x, places[3].y, packed, u2, v2)};
            UseTexture(device, texture);
            if (cut) {
                OwnVertices around;
                for (const int i : {0, 1, 3, 2}) VertexList_Add(&around, &corners[i]);
                D3DInterface_DrawPolyClipped(device, clip, &around);
            } else Draw(device, Shape::Strip, corners, 4, call_name::DrawTurned);
            toX = Sum(width, toX);
        }
        toY = Sum(height, toY);
    }
}
REPLACE_VOID(0x56B740, 32, D3DInterface_BltTransformedTexture, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

void D3DInterface_Blt(D3DInterface* card, PixelImage* image, float x, float y, const Rect* part, const Colour* colour, DrawMode mode, bool smooth) {
    if (!card->IsPlain()) return D3DInterface_BltClipF(card, image, x, y, part, nullptr, colour, mode);
    if (!D3DInterface_BeginDraw(card) || !D3DInterface_CreateImageTexture(card, image)) return;
    D3DInterface_SetDrawMode(card, mode, colour, image);
    D3DInterface_SetLinearFilter(card->device, smooth);
    D3DInterface_BltTexture(image->texture, card->device, x, y, part, colour);
}
REPLACE_VOID(0x56D360, 28, D3DInterface_Blt, ecx, s0, s1, s2, s3, s4, s5, s6)

void D3DInterface_BltMirror(D3DInterface* card, PixelImage* image, float x, float y, const Rect* part, const Colour* colour, DrawMode mode, bool smooth) {
    Matrix3 matrix;
    Matrix3_Construct(&matrix);
    Matrix3_Translate(&matrix, static_cast<float>(-part->width), 0);
    Matrix3_Scale(&matrix, -1, 1);
    Matrix3_Translate(&matrix, x, y);
    D3DInterface_BltTransformed(card, image, nullptr, colour, mode, part, &matrix, smooth, 0, 0, false);
}
REPLACE_VOID(0x56D440, 28, D3DInterface_BltMirror, ecx, s0, s1, s2, s3, s4, s5, s6)

void D3DInterface_BltClipF(D3DInterface* card, PixelImage* image, float x, float y, const Rect* part, const Rect* clip, const Colour* colour, DrawMode mode) {
    Matrix3 matrix;
    Matrix3_Construct(&matrix);
    Matrix3_Translate(&matrix, x, y);
    D3DInterface_BltTransformed(card, image, clip, colour, mode, part, &matrix, true, 0, 0, false);
}
REPLACE_VOID(0x56D4E0, 28, D3DInterface_BltClipF, ecx, s0, s1, s2, s3, s4, s5, s6)

void D3DInterface_StretchBlt(D3DInterface* card, PixelImage* image, const Rect* to, const Rect* part, const Rect* clip, const Colour* colour, DrawMode mode, bool fast, bool mirrored) {
    const float scaleX = static_cast<float>(static_cast<double>(to->width) / part->width), scaleY = static_cast<float>(static_cast<double>(to->height) / part->height);
    Matrix3 matrix;
    Matrix3_Construct(&matrix);
    if (mirrored) Matrix3_Translate(&matrix, static_cast<float>(-part->width), 0);
    Matrix3_Scale(&matrix, mirrored ? -scaleX : scaleX, scaleY);
    Matrix3_Translate(&matrix, static_cast<float>(to->x), static_cast<float>(to->y));
    D3DInterface_BltTransformed(card, image, clip, colour, mode, part, &matrix, !fast, 0, 0, false);
}
REPLACE_VOID(0x56D540, 32, D3DInterface_StretchBlt, ecx, s0, s1, s2, s3, s4, s5, s6, s7)

void D3DInterface_BltRotated(D3DInterface* card, PixelImage* image, float x, float y, const Rect* clip, const Colour* colour, DrawMode mode, double angle, float middleX, float middleY, const Rect* part) {
    Matrix3 matrix;
    Matrix3_Construct(&matrix);
    Matrix3_Translate(&matrix, -middleX, -middleY);
    Matrix3_Rotate(&matrix, static_cast<float>(angle));
    Matrix3_Translate(&matrix, Sum(x, middleX), Sum(y, middleY));
    D3DInterface_BltTransformed(card, image, clip, colour, mode, part, &matrix, true, 0, 0, false);
}
REPLACE_VOID(0x56D630, 44, D3DInterface_BltRotated, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10)

// With a matrix kept for everything that comes last.
void D3DInterface_BltTransformed(D3DInterface* card, PixelImage* image, const Rect* clip, const Colour* colour, DrawMode mode, const Rect* part, const Matrix3* matrix, bool smooth, float x, float y, bool aboutMiddle) {
    if (!D3DInterface_BeginDraw(card) || !D3DInterface_CreateImageTexture(card, image)) return;
    D3DInterface_SetDrawMode(card, mode, colour, image);
    const TextureData* data = image->texture;
    if (card->IsPlain()) {
        D3DInterface_SetLinearFilter(card->device, smooth);
        return D3DInterface_BltTransformedTexture(data, card->device, matrix, part, colour, clip, x, y, aboutMiddle);
    }
    D3DInterface_SetLinearFilter(card->device, true);
    Matrix3 whole;
    if (x == 0 && y == 0) {
        Matrix3_Multiply(card->Transform(), &whole, matrix);
        return D3DInterface_BltTransformedTexture(data, card->device, &whole, part, colour, clip, x, y, aboutMiddle);
    }
    Matrix3_Construct(&whole);
    if (aboutMiddle) Matrix3_Translate(&whole, static_cast<float>(-part->width / 2.0), static_cast<float>(-part->height / 2.0));
    Matrix3_Multiply(matrix, &whole, &whole);
    Matrix3_Translate(&whole, x, y);
    Matrix3_Multiply(card->Transform(), &whole, &whole);
    D3DInterface_BltTransformedTexture(data, card->device, &whole, part, colour, clip, 0, 0, false);
}
REPLACE_VOID(0x56D6D0, 40, D3DInterface_BltTransformed, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)

// The last pixel of a line is not drawn by the card: a third point half a pixel on brings it.
void D3DInterface_DrawLine(D3DInterface* card, double x1, double y1, double x2, double y2, const Colour* colour, DrawMode mode) {
    if (!D3DInterface_BeginDraw(card)) return;
    D3DInterface_SetDrawMode(card, mode, nullptr, nullptr);
    const std::uint32_t packed = Packed(*colour);
    PointF from = {static_cast<float>(x1), static_cast<float>(y1)}, to = {static_cast<float>(x2), static_cast<float>(y2)};
    if (!card->IsPlain())
        for (PointF* point : {&from, &to}) {
            const PointF before = *point;
            Matrix3_TransformPoint(card->Transform(), point, &before);
        }
    const Vertex corners[] = {At(from.x, from.y, packed), At(to.x, to.y, packed), At(to.x + kHalfPixel, to.y + kHalfPixel, packed)};
    Check(CallDirectX(card->device, kDeviceSetTexture, 0, 0), call_name::NoTexture);
    Draw(card->device, Shape::LineStrip, corners, 3, call_name::DrawLine);
}
REPLACE_VOID(0x56D940, 40, D3DInterface_DrawLine, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9)

void D3DInterface_FillRect(D3DInterface* card, const Rect* rect, const Colour* colour, DrawMode mode) {
    if (!D3DInterface_BeginDraw(card)) return;
    D3DInterface_SetDrawMode(card, mode, nullptr, nullptr);
    const std::uint32_t packed = Packed(*colour);
    const float left = Sum(rect->x, -kHalfPixel), top = Sum(rect->y, -kHalfPixel), right = Sum(left, static_cast<float>(rect->width)), bottom = Sum(top, static_cast<float>(rect->height));
    Vertex corners[] = {At(left, top, packed), At(left, bottom, packed), At(right, top, packed), At(right, bottom, packed)};
    if (!card->IsPlain())
        for (Vertex& corner : corners) {
            const PointF before = {corner.x, corner.y};
            PointF after;
            Matrix3_TransformPoint(card->Transform(), &after, &before);
            corner.x = after.x - kHalfPixel;  // a second time
            corner.y = after.y - kHalfPixel;
        }
    Check(CallDirectX(card->device, kDeviceSetTexture, 0, 0), call_name::NoTexture);
    Draw(card->device, Shape::Strip, corners, 4, call_name::FillRect);
}
REPLACE_VOID(0x56DBB0, 12, D3DInterface_FillRect, ecx, s0, s1, s2)

void D3DInterface_FillPoly(D3DInterface* card, const Point* points, int count, const Rect* clip, const Colour* colour, DrawMode mode, int x, int y) {
    if (count < 3 || !D3DInterface_BeginDraw(card)) return;
    D3DInterface_SetDrawMode(card, mode, nullptr, nullptr);
    const std::uint32_t packed = Packed(*colour);
    Check(CallDirectX(card->device, kDeviceSetTexture, 0, 0), call_name::NoTexture);
    OwnVertices around;
    for (int i = 0; i < count; ++i) {
        PointF place = {static_cast<float>(points[i].x + x), static_cast<float>(points[i].y + y)};
        if (!card->IsPlain()) {
            const PointF before = place;
            Matrix3_TransformPoint(card->Transform(), &place, &before);
        }
        const Vertex corner = At(place.x, place.y, packed);
        VertexList_Add(&around, &corner);
    }
    if (clip) D3DInterface_DrawPolyClipped(card->device, clip, &around);
    else Draw(card->device, Shape::Fan, around.first, around.count, call_name::FillPolygon);
}
REPLACE_VOID(0x56DF70, 28, D3DInterface_FillPoly, ecx, s0, s1, s2, s3, s4, s5, s6)

void D3DInterface_BltTriangles(D3DInterface* card, const Triangle* triangles, int count, const Colour* colour, DrawMode mode, PixelImage* image, float x, float y, bool smooth, const Rect* clip) {
    if (!D3DInterface_BeginDraw(card) || !D3DInterface_CreateImageTexture(card, image)) return;
    D3DInterface_SetDrawMode(card, mode, colour, image);
    const std::uint32_t packed = Packed(*colour);
    D3DInterface_SetLinearFilter(card->device, smooth);
    D3DInterface_BltTrianglesTexture(image->texture, card->device, triangles, count, packed, x, y, clip);
}
REPLACE_VOID(0x56E240, 36, D3DInterface_BltTriangles, ecx, s0, s1, s2, s3, s4, s5, s6, s7, s8)
}  // namespace pvzre::graphics
