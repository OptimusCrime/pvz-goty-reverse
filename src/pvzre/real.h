#pragma once
// A number as the original's processor keeps it between two steps of a calculation.
//
// Direct3D sets the x87 to 24 binary digits, so every sum and every product is rounded at once, also where the source says double. In 32 bits our code is made for the same unit and a
// plain double does that by itself. A 64-bit processor keeps 53 digits until the result is stored, and the last digit of a zombie's speed comes out different. There Real rounds each step:
//
//   const Real way = Real(x) * 0.5 + 3.0;      two steps, two roundings
//   const float half = static_cast<float>(x * 0.5);   one step into a float needs no Real
//
// What it holds may have more digits (a constant, a result of sin), as in the original: only what is calculated is rounded. Real and a literal make a Real; a float and a literal make a
// double, so a calculation of several steps has to begin with a Real. tools/chains.py lists where that was forgotten.
#include <concepts>
#include <cstdint>
#include <type_traits>

namespace pvzre {
#if defined(_M_IX86)
using Real = double;
constexpr Real operator""_r(long double value) { return static_cast<double>(value); }
#else
class Real {
public:
    Real() = default;
    template <class Number> requires std::is_arithmetic_v<Number> constexpr Real(Number value) : value_(static_cast<double>(value)) {}
    constexpr operator double() const { return value_; }

    constexpr Real operator-() const { return Real(-value_); }
    friend constexpr Real operator+(Real a, Real b) { return Rounded(a.value_ + b.value_); }
    friend constexpr Real operator-(Real a, Real b) { return Rounded(a.value_ - b.value_); }
    friend constexpr Real operator*(Real a, Real b) { return Rounded(a.value_ * b.value_); }
    friend constexpr Real operator/(Real a, Real b) { return Rounded(a.value_ / b.value_); }
#define PVZRE_WITH_NUMBERS(sign)                                                                                                                       \
    template <class Number> requires std::is_arithmetic_v<Number> friend constexpr Real operator sign(Real a, Number b) { return a sign Real(b); }     \
    template <class Number> requires std::is_arithmetic_v<Number> friend constexpr Real operator sign(Number a, Real b) { return Real(a) sign b; }     \
    template <class Number> constexpr Real& operator sign##=(Number b) { return *this = *this sign b; }
    PVZRE_WITH_NUMBERS(+)
    PVZRE_WITH_NUMBERS(-)
    PVZRE_WITH_NUMBERS(*)
    PVZRE_WITH_NUMBERS(/)
#undef PVZRE_WITH_NUMBERS

private:
    // 24 digits, and the unit has a wider range than a float: what is too small or too large for one is moved into its range first, or the smallest numbers would lose digits.
    // (To 53 digits and then to 24 is the same as at once when both numbers had 24.)
    static constexpr Real Rounded(double value) {
        constexpr double kLargest = 1e38, kSmallest = 1e-37, kUp = 0x1p200, kDown = 0x1p-200;
        const double size = value < 0 ? -value : value;
        if (size < kLargest && size > kSmallest) return Real(static_cast<double>(static_cast<float>(value)));
        if (size <= kSmallest && size > kSmallest * kDown) return Real(static_cast<double>(static_cast<float>(value * kUp)) * kDown);
        if (size >= kLargest && size < kLargest * kUp) return Real(static_cast<double>(static_cast<float>(value * kDown)) * kUp);
        return Real(value);  // 0, endless, not a number
    }
    double value_;
};
static_assert(sizeof(Real) == sizeof(double) && std::is_trivially_copyable_v<Real> && std::is_trivially_default_constructible_v<Real>);
constexpr Real operator""_r(long double value) { return Real(static_cast<double>(value)); }
#endif
}  // namespace pvzre
