// Triangles with a picture on them. If the picture lies in several textures, each triangle is cut along their edges (re/framework_drawing.md).
#include <algorithm>
#include <cmath>

#include "framework/graphics/direct3d_shared.h"

namespace pvzre::graphics {
namespace {
constexpr int kCorners = 3, kMostTriangles = 100;
struct Corners { Vertex at[kCorners]; };

// A corner takes the colour of all if it has none of its own.
Corners Moved(const Triangle& triangle, const TextureData& data, std::uint32_t colour, float x, float y) {
    Corners moved;
    for (int i = 0; i < kCorners; ++i) {
        const TriangleCorner& corner = triangle.corners[i];
        moved.at[i] = {corner.x + x, corner.y + y, 0, 1, corner.colour ? corner.colour : colour, 0, corner.u * data.scaleU, corner.v * data.scaleV};
    }
    return moved;
}

// Triangles that go to the card together.
class Batch {
    void* device;
    int count = 0;
    Corners triangles[kMostTriangles];
public:
    explicit Batch(void* device) : device(device) {}
    bool IsFull() const { return count == kMostTriangles; }
    void Add(const Corners& triangle) { triangles[count++] = triangle; }
    void Send(std::uintptr_t what) {
        Draw(device, Shape::Triangles, triangles[0].at, count * kCorners, what);
        count = 0;
    }
};

// A triangle of which nothing is left goes to the card whole; it cuts what lies outside the screen itself.
void AddCut(Batch& batch, const Corners& triangle, const Rect* clip) {
    OwnVertices whole, cut;
    for (const Vertex& corner : triangle.at) VertexList_Add(&whole, &corner);
    D3DInterface_ClipPoints(static_cast<int>(Shape::Triangles), clip, &whole, &cut);
    if (cut.count < kCorners) return batch.Add(triangle);
    for (int i = 0; i < cut.count / kCorners; ++i) {
        batch.Add({cut.first[i * kCorners], cut.first[i * kCorners + 1], cut.first[i * kCorners + 2]});
        if (batch.IsFull()) batch.Send(call_name::DrawFullTriangles);
    }
}

void DrawOverPieces(void* device, const TextureData& data, const Corners& triangle) {
    float left = data.scaleU, top = data.scaleV, right = 0, bottom = 0;
    for (const Vertex& corner : triangle.at) {
        left = std::min(left, corner.u);
        top = std::min(top, corner.v);
        right = std::max(right, corner.u);
        bottom = std::max(bottom, corner.v);
    }
    OwnVertices whole;
    for (const Vertex& corner : triangle.at) VertexList_Add(&whole, &corner);
    const int firstColumn = std::max(static_cast<int>(std::floor(left)), 0), firstRow = std::max(static_cast<int>(std::floor(top)), 0);
    const int behindColumn = std::min(static_cast<int>(std::ceil(right)), data.across), behindRow = std::min(static_cast<int>(std::ceil(bottom)), data.down);
    const TexturePiece& full = data.pieces.first[0];
    for (int row = firstRow; row < behindRow; ++row)
        for (int column = firstColumn; column < behindColumn; ++column) {
            const TexturePiece& piece = data.pieces.first[row * data.across + column];
            OwnVertices cut(&whole);
            for (int i = 0; i < kCorners; ++i) {
                Vertex& corner = cut.first[i];
                corner.u -= column;
                corner.v -= row;
                if (row == data.down - 1) corner.v = static_cast<float>(static_cast<double>(full.height) / piece.height * corner.v);
                if (column == data.across - 1) corner.u = static_cast<float>(static_cast<double>(full.width) / piece.width * corner.u);
            }
            D3DInterface_ClipTriangle(&cut);
            if (cut.count < kCorners) continue;
            UseTexture(device, piece.texture);
            Draw(device, Shape::Fan, cut.first, cut.count, call_name::DrawTrianglePieces);
        }
}
}  // namespace

void D3DInterface_BltTrianglesTexture(const TextureData* data, void* device, const Triangle* triangles, int count, std::uint32_t colour, float x, float y, const Rect* clip) {
    if (data->scaleU > 1 || data->scaleV > 1) {  // nothing is cut at the clip here
        for (int i = 0; i < count; ++i) DrawOverPieces(device, *data, Moved(triangles[i], *data, colour, x, y));
        return;
    }
    UseTexture(device, data->pieces.first[0].texture);
    Batch batch(device);
    for (int i = 0; i < count; ++i) {
        const Corners triangle = Moved(triangles[i], *data, colour, x, y);
        if (clip) AddCut(batch, triangle, clip);
        else batch.Add(triangle);
        if (batch.IsFull() || i == count - 1) batch.Send(call_name::DrawTriangles);
    }
}
REPLACE_VOID(0x56BD90, 28, D3DInterface_BltTrianglesTexture, ecx, s0, s1, s2, s3, s4, s5, s6)
}  // namespace pvzre::graphics
