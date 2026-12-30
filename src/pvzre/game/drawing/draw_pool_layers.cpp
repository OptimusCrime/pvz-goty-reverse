// The water of the pool: three layers on a net of 15 by 5 fields whose knots drift in waves; the third is the light (re/drawing.md).
#include <cmath>
#include <initializer_list>

#include "game/effects/triangles_shared.h"
#include "game/modes/mode_drawing.h"

namespace pvzre {
struct PoolEffect { void* noise; void* light; App* app; int counter; };
void PoolEffect_MakeCaustics(PoolEffect* effect);

namespace drawing {
ORIGINAL(0x5A12C0, int, Image_GetWidth, (const void* picture), REG(ecx, 0))
ORIGINAL(0x5A12E0, int, Image_GetHeight, (const void* picture), REG(ecx, 0))
ORIGINAL(0x59FA30, void, Graphics_DrawTrianglesTex, (Graphics* g, void* picture, const Corner (*triangles)[3], int count), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x567F30, void, D3DInterface_CheckResult, (int result, const char* where), STACK(1) STACK(0))

namespace {
template <std::uint32_t address> void* PictureAt() { return *reinterpret_cast<void**>(address); }
constexpr auto kPool = PictureAt<0x72EB54>, kPoolNight = PictureAt<0x72F198>, kBase = PictureAt<0x72F1CC>, kBaseNight = PictureAt<0x72EF68>, kShading = PictureAt<0x72F244>, kShadingNight = PictureAt<0x72F6D8>;

constexpr int kColumns = 15, kRows = 5, kLayers = 3, kCornersPerField = 6, kTrianglesPerLayer = kColumns * kRows * 2;
enum Layer { kBottom = 0, kShade = 1, kLight = 2 };
constexpr double kPerColumn = 1.0f / 15, kPerRow = 0.2f, kCircle = 6.2831854820251465;
constexpr std::uint32_t kWhite = 0xFFFFFFFF, kNothing = 0x00FFFFFF;

float Narrow(double value) { return static_cast<float>(value); }
float Wave(double at) { return Narrow(std::sin(static_cast<double>(Narrow(at)))); }

using Net = Point[kLayers][kColumns + 1][kRows + 1];
// How far each knot's place in the picture is moved. The knots of the edge stay where they are.
void MoveKnots(Net& net, int counter) {
    const double time = counter * kCircle;
    const float slow = Narrow(time / 800), quick = Narrow(time / 150), slowest = Narrow(time / 900), quicker = Narrow(time / 110);
    for (int column = 0; column <= kColumns; ++column) {
        for (int row = 0; row <= kRows; ++row) {
            const float ownX = Narrow(column * kPerColumn), ownY = Narrow(row * kPerRow);
            Point &bottom = net[kBottom][column][row], &shade = net[kShade][column][row], &light = net[kLight][column][row];
            if (column == 0 || column == kColumns || row == 0 || row == kRows) {
                bottom = shade = {0, 0};
                light = {ownX, ownY};
                continue;
            }
            const float across = Narrow(column * 3.0 * kCircle / kColumns), down = Narrow(row * 3.0 * kCircle / kRows);
            const double acrossWide = across * kPerRow, downWide = down * kPerRow;  // waves five times as long
            bottom.x = Narrow(Wave(static_cast<double>(down) + quick) * static_cast<double>(0.002f) + Wave(static_cast<double>(down) + slow) * static_cast<double>(0.005f));
            bottom.y = Narrow(Wave(static_cast<double>(across) + quicker) * static_cast<double>(0.01f)
                              + (Wave(static_cast<double>(across) + slowest) * static_cast<double>(0.015f) + Wave(static_cast<double>(across) + slow) * static_cast<double>(0.005f)));
            shade.x = Narrow(Wave(quick + downWide) * static_cast<double>(0.015f) + Wave(downWide + slow) * static_cast<double>(0.012f));
            shade.y = Narrow(Wave(quicker + acrossWide) * static_cast<double>(0.005f)
                             + (Wave(slowest + acrossWide) * static_cast<double>(0.015f) + Wave(acrossWide + slow) * static_cast<double>(0.02f)));
            light.x = Narrow(Wave(slow * 1.5 + down) * static_cast<double>(0.004f) + Wave(quick * 1.5 + down) * static_cast<double>(0.005f) + ownX);
            light.y = Narrow(Wave(across * 4.0 + quicker * 2.5) * static_cast<double>(0.005f)
                             + (Wave(static_cast<double>(across) + across + slowest * 2.5) * static_cast<double>(0.04f) + Wave(across * 3.0 + slow * 2.5) * static_cast<double>(0.02f)) + ownY);
        }
    }
}
// How strong the light is: weaker at night, on the right half and at the edges other than the lower one.
std::uint32_t LightAt(int column, int row, bool night) {
    constexpr std::uint32_t kAtTheEdge = 0x20FFFFFF, kAtNight = 0x30FFFFFF, kLeft = 0xC0FFFFFF, kRight = 0x80FFFFFF;
    if (column == 0 || column == kColumns || row == 0) return kAtTheEdge;
    if (night) return kAtNight;
    return column <= kColumns / 2 ? kLeft : kRight;
}
struct FieldSize { float width, height; };
Corner CornerAt(const Net& net, int layer, int column, int row, const FieldSize& size, const Rect& clip, bool night) {
    constexpr double kLightWidth = 704.0f / 15, kLightHeight = 30;
    const Point& moved = net[layer][column][row];
    Corner corner;
    corner.x = Narrow(layer == kLight ? column * kLightWidth + 45 : column * static_cast<double>(size.width) + 35);
    corner.y = Narrow(layer == kLight ? row * kLightHeight + 288 : row * static_cast<double>(size.height) + 279);
    corner.u = Narrow(column * kPerColumn + moved.x);
    corner.v = Narrow(row * kPerRow + moved.y);
    const int x = Whole(corner.x), y = Whole(corner.y);
    const bool shown = x >= clip.x && x < clip.x + clip.width && y >= clip.y && y < clip.y + clip.height;
    corner.colour = !shown ? kNothing : layer == kLight ? LightAt(column, row, night) : kWhite;
    return corner;
}

// Pictures go on beyond their edges, or end there.
enum class Beyond : int { Repeats = 1, Ends = 3 };
void SetBeyond(void* device, Beyond how) {
    constexpr int kSetTextureState = 0x94, kFirst = 0;
    for (int direction : {13, 14}) {  // across and down
        using Set = int(__stdcall*)(void*, int, int, Beyond);
        const int result = (*reinterpret_cast<Set*>(*static_cast<char**>(device) + kSetTextureState))(device, kFirst, direction, how);
        D3DInterface_CheckResult(result, reinterpret_cast<const char*>(0x6F2E44));
    }
}
template <class T> T& Field(void* record, int at) { return *reinterpret_cast<T*>(static_cast<char*>(record) + at); }
}  // namespace
}  // namespace drawing

void PoolEffect_Draw(PoolEffect* effect, Graphics* g, bool night) {
    using namespace drawing;
    if (!App_Is3D(effect->app)) {  // without the graphics card a still picture
        Graphics_DrawImage(g, night ? kPoolNight() : kPool(), 34, 278);
        return;
    }
    const FieldSize size{Narrow(Image_GetWidth(kPool()) / static_cast<double>(kColumns)), Narrow(Image_GetHeight(kPool()) / static_cast<double>(kRows))};
    Net net;
    MoveKnots(net, effect->counter);

    constexpr struct { int column, row; } kCorners[kCornersPerField] = {{0, 0}, {0, 1}, {1, 1}, {0, 0}, {1, 1}, {1, 0}};
    static_assert(kCornersPerField == 6);
    Corner triangles[kLayers][kTrianglesPerLayer][3];
    const Rect& clip = *reinterpret_cast<const Rect*>(g->look);
    for (int layer = 0; layer < kLayers; ++layer) {
        Corner* corner = triangles[layer][0];
        for (int column = 0; column < kColumns; ++column)
            for (int row = 0; row < kRows; ++row)
                for (const auto& at : kCorners) *corner++ = CornerAt(net, layer, column + at.column, row + at.row, size, clip, night);
    }
    Graphics_DrawTrianglesTex(g, night ? kBaseNight() : kBase(), triangles[kBottom], kTrianglesPerLayer);
    Graphics_DrawTrianglesTex(g, night ? kShadingNight() : kShading(), triangles[kShade], kTrianglesPerLayer);

    PoolEffect_MakeCaustics(effect);
    void* const surface = Field<void*>(g->target, 0x6C);
    void* const card = Field<void*>(surface, 0x30);
    SetBeyond(Field<void*>(card, 0x20), Beyond::Repeats);
    Graphics_DrawTrianglesTex(g, effect->light, triangles[kLight], kTrianglesPerLayer);
    SetBeyond(Field<void*>(card, 0x20), Beyond::Ends);
}
REPLACE_VOID(0x4712B0, 12, PoolEffect_Draw, s0, s1, s2)
}  // namespace pvzre
