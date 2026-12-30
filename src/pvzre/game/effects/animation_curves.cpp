// The courses a number can take on its way from one value to another (re/particles.md). Every step is rounded to float, as the original stores it.
#include <cmath>

#include "game/modes/mode_originals.h"

namespace pvzre {
namespace {
constexpr double kFullCircle = 6.2831854820251465;
enum Curve { kStays = 0, kLine = 1, kStartsSlow = 2, kEndsSlow = 3, kSteepS = 4, kS = 5, kVerySlowMiddle = 6, kSlowMiddle = 7,
             kThereAndBack = 9, kPointed = 10, kRound = 11, kSwing = 12, kSoftSwing = 13 };
// Curves that end where they began.
bool ComesBack(int curve) { return curve >= kThereAndBack && curve <= kSoftSwing; }
}  // namespace

float Curve_SCurve(float at) { const double t = at; return static_cast<float>(3.0 * t * t - (t + t) * t * t); }
REPLACE_VOID(0x51FC20, 0, Curve_SCurve, s0)

float Curve_Triangle(float at) {
    const float way = static_cast<float>(1.0 - (static_cast<double>(at) + at));
    return static_cast<float>(1.0 - std::fabs(static_cast<double>(way)));
}
REPLACE_VOID(0x51FCD0, 0, Curve_Triangle, s0)

float Curve_SlowMiddle(float at) {
    if (at <= 0.5) {
        const float t = static_cast<float>(at * 2.0), high = static_cast<float>(t * 2.0 - static_cast<double>(t) * t);
        return static_cast<float>(high * 0.5);
    }
    const double beyond = at - 0.5;
    const float t = static_cast<float>(beyond + beyond), square = static_cast<float>(static_cast<double>(t) * t);
    return static_cast<float>(square * 0.5 + 0.5);
}
REPLACE_VOID(0x51FC50, 0, Curve_SlowMiddle, s0)

float Curve_Value(CurveKind curve, float at, float from, float to) {
    float way = 0;
    switch (curve) {
        case kStays: way = 0; break;
        case kLine: way = at; break;
        case kStartsSlow: way = static_cast<float>(static_cast<double>(at) * at); break;
        case kEndsSlow: way = static_cast<float>(static_cast<double>(at) + at - static_cast<double>(at) * at); break;
        case kSteepS: way = Curve_SCurve(Curve_SCurve(at)); break;
        case kS: way = Curve_SCurve(at); break;
        case kVerySlowMiddle: way = Curve_SlowMiddle(Curve_SlowMiddle(at)); break;
        case kSlowMiddle: way = Curve_SlowMiddle(at); break;
        case kThereAndBack: way = Curve_Triangle(at); break;
        case kPointed: { const double t = Curve_Triangle(at); way = static_cast<float>(t * t); break; }
        case kRound: { const double t = Curve_Triangle(at); way = static_cast<float>(t + t - t * t); break; }
        case kSwing: way = Math_Sin(static_cast<float>(at * kFullCircle)); break;
        case kSoftSwing: way = Math_Sin(static_cast<float>(Curve_SCurve(at) * kFullCircle)); break;
        default: break;
    }
    return static_cast<float>(from + (static_cast<double>(to) - from) * way);
}
REPLACE_VOID(0x51FD10, 0, Curve_Value, eax, s0, s1, s2)

// The same with the time held between start and end.
float Curve_At(CurveKind curve, float at, float from, float to) {
    if (at <= 0) return from;
    if (at >= 1) return ComesBack(curve) ? from : to;
    return Curve_Value(curve, at, from, to);
}
REPLACE_VOID(0x51FE90, 0, Curve_At, ecx, s0, s1, s2)

float Curve_BetweenF(CurveKind curve, float start, float end, float now, float from, float to) {
    const float passed = static_cast<float>(static_cast<double>(now) - start), length = static_cast<float>(static_cast<double>(end) - start);
    return Curve_At(curve, static_cast<float>(static_cast<double>(passed) / length), from, to);
}
REPLACE_VOID(0x51FF00, 0, Curve_BetweenF, ecx, s0, s1, s2, s3, s4)

float Curve_BetweenTimes(int start, int end, int now, float from, float to, CurveKind curve) {
    return Curve_At(curve, static_cast<float>(static_cast<double>(now - start) / (end - start)), from, to);
}
REPLACE_VOID(0x51FF50, 0, Curve_BetweenTimes, edx, ecx, eax, s0, s1, s2)

int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve) {
    const float value = Curve_BetweenTimes(start, end, now, static_cast<float>(from), static_cast<float>(to), curve);
    return static_cast<int>(value > 0 ? value + 0.5 : value - 0.5);
}
REPLACE(0x51FFA0, 0, Curve_WholeNumber, edx, ecx, eax, s0, s1, s2)
}  // namespace pvzre
