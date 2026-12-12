/// @file
/// @brief Small numeric helpers: sign, rounded division, wrapping, mapping between ranges, smooth steps.
#pragma once

#include <NVLib/Maths/Concepts.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <limits>
#include <type_traits>

namespace NVLib::Maths {

    /// @name Sign
    /// @{

    /// The sign of `value` as a `T`, -1, 0 or 1: `sign(-3.5)` is `-1.0`. NaN gives NaN.
    template <Arithmetic T>
    [[nodiscard]] constexpr T sign(T value) noexcept
    {
        if (value > T{0})
            return T{1};
        if constexpr (std::is_signed_v<T>)
            if (value < T{0})
                return T{-1};
        return value;   // 0, -0.0 or NaN
    }

    /// @}

    /// @name Rounded division
    /// Unlike `/`, which truncates toward 0, they round correctly with negative numbers.
    /// A zero `divisor`, or `min / -1` for a signed type, is an `assert`.
    /// @{

    /// `dividend / divisor` rounded up: `ceilDiv(7, 2)` is 4, `ceilDiv(-7, 2)` is -3.
    template <Integer T>
    [[nodiscard]] constexpr T ceilDiv(T dividend, T divisor) noexcept
    {
        assert(divisor != 0 && "ceilDiv(): division by zero");
        if constexpr (std::is_signed_v<T>)
            assert((dividend != std::numeric_limits<T>::min() || divisor != -1) && "ceilDiv(): min / -1 overflows");
        const auto quotient = static_cast<T>(dividend / divisor);
        const auto remainder = static_cast<T>(dividend % divisor);
        if constexpr (std::is_signed_v<T>)
            return (remainder != 0 && (remainder < 0) == (divisor < 0)) ? static_cast<T>(quotient + 1) : quotient;   // same signs: quotient >= 0, + 1 cannot overflow
        else
            return remainder != 0 ? static_cast<T>(quotient + 1U) : quotient;
    }

    /// `dividend / divisor` rounded down: `floorDiv(-7, 2)` is -4, `floorDiv(7, -2)` is -4.
    template <Integer T>
    [[nodiscard]] constexpr T floorDiv(T dividend, T divisor) noexcept
    {
        assert(divisor != 0 && "floorDiv(): division by zero");
        if constexpr (std::is_signed_v<T>)
            assert((dividend != std::numeric_limits<T>::min() || divisor != -1) && "floorDiv(): min / -1 overflows");
        const auto quotient = static_cast<T>(dividend / divisor);
        if constexpr (std::is_signed_v<T>) {
            const auto remainder = static_cast<T>(dividend % divisor);
            return (remainder != 0 && (remainder < 0) != (divisor < 0)) ? static_cast<T>(quotient - 1) : quotient;   // opposite signs: quotient <= 0, - 1 cannot overflow
        } else {
            return quotient;
        }
    }

    /// @}

    /// @name Wrapping
    /// The Euclidean modulo: the result is in `[0, modulus)`, even for a negative `value`. A `modulus <= 0` is an `assert`.
    /// @{

    /// `value` wrapped into `[0, modulus)`: `wrap(-1, 5)` is 4, `wrap(7, 5)` is 2.
    template <Integer T>
    [[nodiscard]] constexpr T wrap(T value, T modulus) noexcept
    {
        assert(modulus > 0 && "wrap(): the modulus must be positive");
        const auto remainder = static_cast<T>(value % modulus);
        if constexpr (std::is_signed_v<T>)
            return remainder < 0 ? static_cast<T>(remainder + modulus) : remainder;
        else
            return remainder;
    }

    /// `value` wrapped into `[0, modulus)`: `wrap(-0.5, 1.0)` is 0.5. Never `modulus`, even after rounding: `wrap(-1e-20, 1.0)` is 0.
    /// NaN or an infinity gives NaN. Not `constexpr`: it uses `std::fmod`.
    template <std::floating_point T>
    [[nodiscard]] T wrap(T value, T modulus) noexcept
    {
        assert(modulus > 0 && "wrap(): the modulus must be positive");
        T result = std::fmod(value, modulus);   // exact, with the sign of value
        if (result < 0)
            result += modulus;                  // may round up to modulus
        return result >= modulus ? T{0} : result;
    }

    /// @}

    /// @name Ranges
    /// They extrapolate outside the range rather than clamp, except smoothStep(). Reversed ranges work.
    /// @{

    /// Where `value` lies from `a` (0) to `b` (1): `inverseLerp(10.0, 20.0, 15.0)` is 0.5. `a == b` gives 0.
    template <std::floating_point T>
    [[nodiscard]] constexpr T inverseLerp(T a, T b, T value) noexcept
    {
        return a == b ? T{0} : (value - a) / (b - a);
    }

    /// A closed range of values, from `min` to `max`; `min` may be greater than `max` (a reversed range).
    template <Arithmetic T>
    struct Interval {
        T min;   ///< The start of the range.
        T max;   ///< The end of the range.
    };

    /// `value` mapped from the range `from` to the range `to`: `remap(5.0, {0.0, 10.0}, {0.0, 100.0})` is 50.0.
    /// The ends map exactly, and an empty `from` (`min == max`) gives `to.min`.
    template <std::floating_point T>
    [[nodiscard]] constexpr T remap(T value, Interval<T> from, Interval<T> to) noexcept
    {
        return std::lerp(to.min, to.max, inverseLerp(from.min, from.max, value));
    }

    /// A smooth step from 0 at `edge0` to 1 at `edge1`, `3t² - 2t³` in between: `smoothStep(0.0, 1.0, 0.5)` is 0.5.
    /// `edge0 == edge1` is a step: 0 below, 1 at or above.
    template <std::floating_point T>
    [[nodiscard]] constexpr T smoothStep(T edge0, T edge1, T value) noexcept
    {
        if (edge0 == edge1)
            return value < edge0 ? T{0} : T{1};
        const T t = std::clamp((value - edge0) / (edge1 - edge0), T{0}, T{1});
        return t * t * (3 - 2 * t);
    }

    /// @}
}
