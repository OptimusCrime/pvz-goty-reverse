// Lists of corners, and cutting what they draw at a rectangle (re/framework_textures.md, "Small helpers"; re/framework_drawing.md).
#include <algorithm>
#include <cstring>
#include <limits>
#include <utility>

#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
namespace {
ORIGINAL(0x68EAD7, Vertex*, Vertices_New, (std::size_t size), STACK(0))
constexpr int kLeastCorners = 3;

// By what a corner is cut.
enum Coordinate : int { kX = 0, kY = 1, kZ = 2, kU = 3, kV = 4 };
float Of(const Vertex& vertex, int coordinate) {
    switch (coordinate) {
        case kX: return vertex.x;
        case kY: return vertex.y;
        case kZ: return vertex.z;
        case kU: return vertex.u;
        case kV: return vertex.v;
        default: return 0;
    }
}

int ByteOf(std::uint32_t colour, int shift) { return colour >> shift & kOpaque; }
// A smaller end makes the difference wrap around, as in the original: the part then is too large for an int, and
// the processor answers with the smallest one. The colour comes out as noise.
int Between(std::uint32_t from, std::uint32_t to, float share) {
    const double part = static_cast<double>(to - from) * share + from;
    const bool fits = part > -2147483649.0 && part < 2147483648.0;
    return fits ? static_cast<int>(part) : std::numeric_limits<int>::min();
}
}  // namespace

void VertexList_Free(VertexList* list) {
    if (list->first != list->inside) Widget_FreeBlock(list->first);
}
REPLACE_VOID(0x56AC60, 0, VertexList_Free, ecx)

void VertexList_Reserve(VertexList* list, int room) {
    if (list->room >= room) return;
    list->room = room;
    Vertex* first = Vertices_New(room * sizeof(Vertex));
    std::memcpy(first, list->first, list->count * sizeof(Vertex));
    VertexList_Free(list);
    list->first = first;
}
REPLACE_VOID(0x56ACA0, 4, VertexList_Reserve, ecx, s0)

VertexList* VertexList_ConstructCopy(VertexList* list, const VertexList* from) {
    list->first = list->inside;
    list->count = from->count;
    list->room = VertexList::kInside;
    VertexList_Reserve(list, list->count);
    std::memcpy(list->first, from->first, list->count * sizeof(Vertex));
    return list;
}
REPLACE(0x56ABE0, 4, VertexList_ConstructCopy, ecx, s0)

void VertexList_Add(VertexList* list, const Vertex* vertex) {
    if (list->count == list->room) VertexList_Reserve(list, list->room * 2);
    list->first[list->count++] = *vertex;
}
REPLACE_VOID(0x56AD50, 4, VertexList_Add, ecx, s0)

void VertexList_Assign(VertexList* list, const VertexList* from) {
    VertexList_Reserve(list, from->count);
    list->count = from->count;
    std::memcpy(list->first, from->first, list->count * sizeof(Vertex));
}
REPLACE_VOID(0x56ADD0, 4, VertexList_Assign, ecx, s0)

float D3DInterface_GetCoord(const Vertex* vertex, int coordinate) { return Of(*vertex, coordinate); }
REPLACE_VOID(0x56AE30, 0, D3DInterface_GetCoord, s0, s1)

// The point between two corners; depth and shine stay those of the first.
Vertex* D3DInterface_ClipPoint(Vertex* point, const Vertex* from, const Vertex* to, float share) {
    const auto between = [share](float a, float b) { return static_cast<float>((static_cast<double>(b) - a) * share + a); };
    Vertex result = *from;
    result.x = between(from->x, to->x);
    result.y = between(from->y, to->y);
    result.u = between(from->u, to->u);
    result.v = between(from->v, to->v);
    if (from->colour != to->colour) {
        const auto part = [&](int shift) { return static_cast<std::uint32_t>(Between(ByteOf(from->colour, shift), ByteOf(to->colour, shift), share)); };
        result.colour = part(24) << 24 | part(16) << 16 | part(8) << 8 | part(0);
    }
    *point = result;
    return point;
}
REPLACE(0x56AE90, 0, D3DInterface_ClipPoint, s0, s1, s2, s3)

namespace {
template <class IsInside> void ClipEdge(int coordinate, float limit, const Vertex* from, const Vertex* to, VertexList* list, IsInside inside) {
    const double start = Of(*from, coordinate), end = Of(*to, coordinate);
    const bool wasOut = !inside(start), isIn = inside(end);
    if (wasOut && !isIn) return;
    if (wasOut == isIn) {  // it crosses the limit
        Vertex crossing;
        D3DInterface_ClipPoint(&crossing, from, to, static_cast<float>((limit - start) / (end - start)));
        VertexList_Add(list, &crossing);
    }
    if (isIn) VertexList_Add(list, to);
}
template <class Clip> void ClipAll(int coordinate, float limit, const VertexList* from, VertexList* to, Clip clip) {
    if (from->count < 2) return;
    clip(coordinate, limit, &from->first[from->count - 1], &from->first[0], to);
    for (int i = 0; i < from->count - 1; ++i) clip(coordinate, limit, &from->first[i], &from->first[i + 1], to);
}
}  // namespace

// Lower: what is below the limit goes. The corners of the edge's end are taken over, and the point where it crosses.
void D3DInterface_ClipEdgeLower(int coordinate, float limit, const Vertex* from, const Vertex* to, VertexList* list) {
    ClipEdge(coordinate, limit, from, to, list, [limit](double value) { return limit <= value; });
}
REPLACE_VOID(0x5C8D20, 20, D3DInterface_ClipEdgeLower, s0, s1, s2, s3, s4)

void D3DInterface_ClipEdgeUpper(int coordinate, float limit, const Vertex* from, const Vertex* to, VertexList* list) {
    ClipEdge(coordinate, limit, from, to, list, [limit](double value) { return limit > value; });
}
REPLACE_VOID(0x5C9260, 20, D3DInterface_ClipEdgeUpper, s0, s1, s2, s3, s4)

void D3DInterface_ClipAgainstLower(int coordinate, float limit, const VertexList* from, VertexList* to) { ClipAll(coordinate, limit, from, to, D3DInterface_ClipEdgeLower); }
REPLACE_VOID(0x5C8330, 16, D3DInterface_ClipAgainstLower, s0, s1, s2, s3)

void D3DInterface_ClipAgainstUpper(int coordinate, float limit, const VertexList* from, VertexList* to) { ClipAll(coordinate, limit, from, to, D3DInterface_ClipEdgeUpper); }
REPLACE_VOID(0x5C8410, 16, D3DInterface_ClipAgainstUpper, s0, s1, s2, s3)

// The result has the shape asked for: a fan, or triangle by triangle.
void D3DInterface_ClipPoints(int shape, const Rect* clip, const VertexList* from, VertexList* to) {
    OwnVertices one, other;
    VertexList_Assign(&one, from);
    const float left = static_cast<float>(clip->x), right = static_cast<float>(clip->x + clip->width), top = static_cast<float>(clip->y), bottom = static_cast<float>(clip->y + clip->height);
    D3DInterface_ClipAgainstLower(kX, left, &one, &other);
    one.count = 0;
    D3DInterface_ClipAgainstLower(kY, top, &other, &one);
    other.count = 0;
    D3DInterface_ClipAgainstUpper(kX, right, &one, &other);
    one.count = 0;
    D3DInterface_ClipAgainstUpper(kY, bottom, &other, &one);
    if (one.count < kLeastCorners) return;
    if (shape == static_cast<int>(Shape::Fan)) VertexList_Assign(to, &one);
    else if (shape == static_cast<int>(Shape::Triangles))
        for (int i = 0; i < one.count - 2; ++i)
            for (const int corner : {0, i + 1, i + 2}) VertexList_Add(to, &one.first[corner]);
}
REPLACE_VOID(0x56B070, 0, D3DInterface_ClipPoints, s0, s1, s2, s3)

void D3DInterface_DrawPolyClipped(void* device, const Rect* clip, const VertexList* vertices) {
    OwnVertices cut;
    D3DInterface_ClipPoints(static_cast<int>(Shape::Fan), clip, vertices, &cut);
    if (cut.count >= kLeastCorners) Draw(device, Shape::Fan, cut.first, cut.count, call_name::DrawCut);
}
REPLACE_VOID(0x56B480, 0, D3DInterface_DrawPolyClipped, s0, s1, s2)

// To the inside of one texture.
void D3DInterface_ClipTriangle(VertexList* vertices) {
    OwnVertices cut;
    D3DInterface_ClipAgainstLower(kU, 0, vertices, &cut);
    vertices->count = 0;
    D3DInterface_ClipAgainstLower(kV, 0, &cut, vertices);
    cut.count = 0;
    D3DInterface_ClipAgainstUpper(kU, 1, vertices, &cut);
    vertices->count = 0;
    D3DInterface_ClipAgainstUpper(kV, 1, &cut, vertices);
}
REPLACE_VOID(0x56B580, 0, D3DInterface_ClipTriangle, s0)
}  // namespace pvzre::graphics
