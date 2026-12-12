/// @file
/// @brief Comparing floating-point numbers within a tolerance.
#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>

namespace NVLib::Maths {

    /// @name Approximate comparison
    /// `==` fails on rounding errors (`0.1 + 0.2 != 0.3`): these functions compare within a tolerance instead.
    /// NaN is never equal to anything, a tolerance of 0 means `==`, and a negative tolerance is an `assert`.
    /// @{

    /// The default tolerance: `1e-5` for `float`, `1e-9` for `double` and `long double`.
    template <std::floating_point T>
    inline constexpr T kDefaultTolerance = static_cast<T>(1e-9L);

    /// `1e-5` for `float`, which holds only about 7 significant digits.
    template <>
    inline constexpr float kDefaultTolerance<float> = 1e-5F;

    /// Whether `a` and `b` are equal within `tolerance`, absolute below 1 and relative above: `approxEqual(0.1 + 0.2, 0.3)` is true.
    /// An infinity is only equal to itself.
    template <std::floating_point T>
    [[nodiscard]] constexpr bool approxEqual(T a, T b, T tolerance = kDefaultTolerance<T>) noexcept
    {
        assert(tolerance >= 0 && "approxEqual(): the tolerance must not be negative");
        if (a == b)
            return true;
        if (!std::isfinite(a) || !std::isfinite(b))   // else |∞ - x| <= t * ∞ would be true
            return false;
        return std::abs(a - b) <= tolerance * std::max({T{1}, std::abs(a), std::abs(b)});
    }

    /// Whether `value` is zero within `tolerance`, absolute: `isApproxZero(1e-12)` is true.
    template <std::floating_point T>
    [[nodiscard]] constexpr bool isApproxZero(T value, T tolerance = kDefaultTolerance<T>) noexcept
    {
        assert(tolerance >= 0 && "isApproxZero(): the tolerance must not be negative");
        return std::abs(value) <= tolerance;
    }

    /// @}
}
