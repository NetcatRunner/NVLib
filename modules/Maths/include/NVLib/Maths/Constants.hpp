/// @file
/// @brief Mathematical constants for every floating-point type, at compile time.
#pragma once

#include <concepts>
#include <numbers>

namespace NVLib::Maths {

    /// @name Constants
    /// Each constant is a variable template, rounded to its type: `kPi<float>`, `kPi<double>`, `kPi<long double>`.
    /// Only floating-point types are allowed: `kPi<int>` does not compile, rather than silently being 3.
    /// Every value is the correctly rounded one: those of `<numbers>` are its values, kTau, kHalfPi and kQuarterPi
    /// multiply π by a power of 2, which is exact, and the degree factors are computed in `long double`, then rounded once.
    /// @{

    // ── π and the circle ────────────────────────────────────────────────────────────────────────

    /// π, a half turn in radians: 3.14159…
    template <std::floating_point T>
    inline constexpr T kPi = std::numbers::pi_v<T>;

    /// τ = 2π, a full turn in radians: 6.28318…
    template <std::floating_point T>
    inline constexpr T kTau = kPi<T> * 2;

    /// π/2, a right angle in radians: 1.57079…
    template <std::floating_point T>
    inline constexpr T kHalfPi = kPi<T> / 2;

    /// π/4, half a right angle in radians: 0.78539…
    template <std::floating_point T>
    inline constexpr T kQuarterPi = kPi<T> / 4;

    /// 1/π: 0.31830…
    template <std::floating_point T>
    inline constexpr T kInvPi = std::numbers::inv_pi_v<T>;

    // ── Degrees and radians ─────────────────────────────────────────────────────────────────────

    /// π/180, the radians in one degree: `90 * kRadiansPerDegree<double>` is π/2.
    template <std::floating_point T>
    inline constexpr T kRadiansPerDegree = static_cast<T>(std::numbers::pi_v<long double> / 180);

    /// 180/π, the degrees in one radian: 57.29577…
    template <std::floating_point T>
    inline constexpr T kDegreesPerRadian = static_cast<T>(180 / std::numbers::pi_v<long double>);   // 180 / kPi<float> is 1 ulp off

    // ── Other constants ─────────────────────────────────────────────────────────────────────────

    /// e, the base of the natural logarithm: 2.71828…
    template <std::floating_point T>
    inline constexpr T kE = std::numbers::e_v<T>;

    /// √2: 1.41421…
    template <std::floating_point T>
    inline constexpr T kSqrt2 = std::numbers::sqrt2_v<T>;

    /// √3: 1.73205…
    template <std::floating_point T>
    inline constexpr T kSqrt3 = std::numbers::sqrt3_v<T>;

    /// ln 2: 0.69314…
    template <std::floating_point T>
    inline constexpr T kLn2 = std::numbers::ln2_v<T>;

    /// ln 10: 2.30258…
    template <std::floating_point T>
    inline constexpr T kLn10 = std::numbers::ln10_v<T>;

    /// φ = (1 + √5)/2, the golden ratio: 1.61803…
    template <std::floating_point T>
    inline constexpr T kGoldenRatio = std::numbers::phi_v<T>;

    /// @}
}
