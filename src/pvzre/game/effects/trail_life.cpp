// A trail: its places, its time, its band of triangles (re/particles.md, "Trail").
#include <algorithm>
#include <cmath>

#include "game/effects/trail_shared.h"
#include "game/effects/triangles_shared.h"

namespace pvzre {
float FloatTrack_Value(const FloatTrack* track, float at, float chance);

namespace effects {
ORIGINAL(0x476ED0, Point*, Vector_Normalise, (Point* result, const Point* vector), REG(edi, 0) REG(eax, 1))
ORIGINAL(0x567E40, std::uint32_t, Color_ToInt, (const Colour* colour), REG(ecx, 0))
ORIGINAL(0x59FA30, void, Graphics_DrawTrianglesTex, (Graphics* g, void* picture, const Corner (*triangles)[3], int count), STACK(3) STACK(2) STACK(1) REG(ecx, 0))

namespace {
constexpr float kNothing = 1e-6f;
constexpr int kBrightest = 255, kTrianglesPerPiece = 2;

float Difference(float a, float b) { return static_cast<float>(static_cast<double>(a) - b); }
float Sum(float a, float b) { return static_cast<float>(static_cast<double>(a) + b); }
float Product(float a, float b) { return static_cast<float>(static_cast<double>(a) * b); }
Point Way(const Point& from, const Point& to) { return {Difference(to.x, from.x), Difference(to.y, from.y)}; }
Point Across(const Point& way) { return {-way.y, way.x}; }
float LengthOf(const Point& way) {
    const float square = static_cast<float>(static_cast<double>(way.x) * way.x + static_cast<double>(way.y) * way.y);
    return static_cast<float>(std::sqrt(static_cast<double>(square)));
}
}  // namespace

// A new place counts only when it is far enough from the last one. The newest stay.
void Trail_AddPoint(TrailRecord* trail, float x, float y) {
    const TrailKind& kind = *trail->kind;
    const int most = std::clamp(kind.mostPoints, kFewestPoints, kMostPoints);
    if (trail->count > 0 && kind.leastDistance > LengthOf(Way({x, y}, trail->points[trail->count - 1]))) return;
    if (trail->count == most) {
        std::copy(trail->points + 1, trail->points + most, trail->points);
        --trail->count;
    }
    trail->points[trail->count] = {x, y};
    ++trail->count;
}
REPLACE_VOID(0x52A360, 8, Trail_AddPoint, esi, s0, s1)

void Trail_Update(TrailRecord* trail) {
    if (++trail->age < trail->duration) return;
    if (trail->kind->flags & kTrailLoops) trail->age = 0;
    else trail->gone = true;
}
REPLACE_VOID(0x52A430, 0, Trail_Update, eax)

// Which way the edge lies from a place: across the way at both ends, half between the two directions elsewhere. False where that is no direction.
bool Trail_NormalAt(const TrailRecord* trail, int number, Point* result) {
    const Point* const at = &trail->points[number];
    Point edge;
    if (number == 0) edge = Across(Way(at[0], at[1]));
    else if (number == trail->count - 1) edge = Across(Way(at[-1], at[0]));
    else {
        const Point on = Way(at[0], at[1]), back = Way(at[0], at[-1]);
        Point onward, backward;
        Vector_Normalise(&onward, &on);
        Vector_Normalise(&backward, &back);
        edge = {Sum(backward.x, onward.x), Sum(backward.y, onward.y)};
    }
    const float length = LengthOf(edge);
    if (std::fabs(length) < kNothing) return false;
    *result = {static_cast<float>(static_cast<double>(edge.x) / length), static_cast<float>(static_cast<double>(edge.y) / length)};
    return true;
}
REPLACE(0x52A470, 0, Trail_NormalAt, ecx, eax, esi)

namespace {
// Both edges of the band at one place, and how it looks there.
struct Edge { Point left, right; float along; std::uint32_t colour; };
Edge EdgeAt(const TrailRecord& trail, const Point& place, const Point& normal, float along, float time) {
    const TrailKind& kind = *trail.kind;
    const float ofLength = FloatTrack_Value(&kind.widthOverLength, along, trail.widthOverLengthChance), ofTime = FloatTrack_Value(&kind.widthOverTime, time, trail.widthOverTimeChance);
    const float alphaOfLength = FloatTrack_Value(&kind.alphaOverLength, along, trail.alphaOverLengthChance), alphaOfTime = FloatTrack_Value(&kind.alphaOverTime, time, trail.alphaOverTimeChance);
    const Point side{Product(Product(normal.x, ofLength), ofTime), Product(Product(normal.y, ofLength), ofTime)}, middle{Sum(trail.shift.x, place.x), Sum(trail.shift.y, place.y)};
    Colour colour = trail.colour;
    colour.alpha = std::clamp(Rounded(static_cast<float>(static_cast<double>(alphaOfTime) * alphaOfLength * static_cast<float>(trail.colour.alpha))), 0, kBrightest);
    return {{Sum(middle.x, side.x), Sum(middle.y, side.y)}, {Difference(middle.x, side.x), Difference(middle.y, side.y)}, along, Color_ToInt(&colour)};
}
}  // namespace

// From two places on. The picture is stretched once over the whole length.
void Trail_Draw(TrailRecord* trail, Graphics* g) {
    if (trail->gone || trail->count < 2) return;
    const float time = static_cast<float>(static_cast<double>(trail->age) / (trail->duration - 1));
    Corner triangles[kTrianglesPerPiece * (kMostPoints - 1)][3] = {};
    const int pieces = trail->count - 1;
    const float length = static_cast<float>(pieces);
    Point last{0, 0};
    bool hasLast = false;
    for (int i = 0; i < pieces; ++i) {
        if (!hasLast) {  // two places that are the same at the beginning: nothing to see there
            if (!Trail_NormalAt(trail, i, &last)) continue;
            hasLast = true;
        }
        const Point before = last;
        Point now{0, 0};
        if (Trail_NormalAt(trail, i + 1, &now)) last = now;  // on a straight line the direction before stays
        const auto along = [&](int number) { return static_cast<float>(1.0 - number / static_cast<double>(length)); };
        const Edge from = EdgeAt(*trail, trail->points[i], before, along(i), time), to = EdgeAt(*trail, trail->points[i + 1], last, along(i + 1), time);
        const auto left = [](const Edge& e) { return Corner{e.left.x, e.left.y, e.along, 1, e.colour}; };
        const auto right = [](const Edge& e) { return Corner{e.right.x, e.right.y, e.along, 0, e.colour}; };
        Corner(*const piece)[3] = &triangles[kTrianglesPerPiece * i];
        piece[0][0] = left(from);
        piece[0][1] = right(from);
        piece[0][2] = left(to);
        piece[1][0] = left(to);
        piece[1][1] = right(from);
        piece[1][2] = right(to);
    }
    Graphics_DrawTrianglesTex(g, trail->kind->picture, triangles, kTrianglesPerPiece * pieces);
}
REPLACE_VOID(0x52A600, 4, Trail_Draw, edi, s0)
}  // namespace effects
}  // namespace pvzre
