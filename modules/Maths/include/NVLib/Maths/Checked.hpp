/// @file
/// @brief Integer arithmetic that detects or clamps overflow, and integer conversions that never truncate.
#pragma once

#include <NVLib/Maths/Concepts.hpp>

#include <limits>
#include <optional>
#include <type_traits>

namespace NVLib::Maths {

    /// @name Checked arithmetic
    /// The exact result, or `std::nullopt` when it does not fit in `T`, without undefined behaviour: `checkedAdd(INT_MAX, 1)` is `std::nullopt`.
    /// Both operands have the same type, and a small type is checked against its own range: `checkedAdd<std::uint8_t>(200, 100)` is `std::nullopt`.
    /// @{

    /// `a + b`, or `std::nullopt` on overflow.
    template <Integer T>
    [[nodiscard]] constexpr std::optional<T> checkedAdd(T a, T b) noexcept
    {
        using Limits = std::numeric_limits<T>;
        if constexpr (std::is_signed_v<T>) {
            if (b > 0 ? a > Limits::max() - b : a < Limits::min() - b)
                return std::nullopt;
        } else if (a > Limits::max() - b) {
            return std::nullopt;
        }
        return static_cast<T>(a + b);
    }

    /// `a - b`, or `std::nullopt` on overflow: `checkedSub(0U, 1U)` is `std::nullopt`.
    template <Integer T>
    [[nodiscard]] constexpr std::optional<T> checkedSub(T a, T b) noexcept
    {
        using Limits = std::numeric_limits<T>;
        if constexpr (std::is_signed_v<T>) {
            if (b < 0 ? a > Limits::max() + b : a < Limits::min() + b)
                return std::nullopt;
        } else if (a < b) {
            return std::nullopt;
        }
        return static_cast<T>(a - b);
    }

    /// `a * b`, or `std::nullopt` on overflow: `checkedMul<std::int64_t>(INT64_MIN, -1)` is `std::nullopt`.
    template <Integer T>
    [[nodiscard]] constexpr std::optional<T> checkedMul(T a, T b) noexcept
    {
        using Limits = std::numeric_limits<T>;
        if constexpr (std::is_signed_v<T>) {
            // Each bound divides a limit by an operand of the right sign: the divisions cannot overflow (CERT INT32-C).
            bool overflows = false;
            if (a > 0)
                overflows = b > 0 ? a > Limits::max() / b : b < Limits::min() / a;
            else if (b > 0)
                overflows = a < Limits::min() / b;
            else
                overflows = a != 0 && b < Limits::max() / a;
            if (overflows)
                return std::nullopt;
        } else if (a != 0 && b > Limits::max() / a) {
            return std::nullopt;
        }
        return static_cast<T>(a * b);
    }

    /// `a / b`, truncated toward zero like `/`, or `std::nullopt` for a division by zero or `min / -1`.
    template <Integer T>
    [[nodiscard]] constexpr std::optional<T> checkedDiv(T a, T b) noexcept
    {
        if (b == 0)
            return std::nullopt;
        if constexpr (std::is_signed_v<T>)
            if (a == std::numeric_limits<T>::min() && b == -1)
                return std::nullopt;
        return static_cast<T>(a / b);
    }

    /// @}

    /// @name Saturating arithmetic
    /// The result clamped to the limits of `T`: `saturatingAdd<std::uint8_t>(200, 100)` is 255.
    /// @{

    /// `a + b`, clamped to the limits of `T`.
    template <Integer T>
    [[nodiscard]] constexpr T saturatingAdd(T a, T b) noexcept
    {
        if (const std::optional<T> sum = checkedAdd(a, b))
            return *sum;
        return b > 0 ? std::numeric_limits<T>::max() : std::numeric_limits<T>::min();
    }

    /// `a - b`, clamped to the limits of `T`: `saturatingSub<std::int8_t>(-100, 100)` is -128.
    template <Integer T>
    [[nodiscard]] constexpr T saturatingSub(T a, T b) noexcept
    {
        if (const std::optional<T> difference = checkedSub(a, b))
            return *difference;
        if constexpr (std::is_signed_v<T>)
            if (b < 0)
                return std::numeric_limits<T>::max();
        return std::numeric_limits<T>::min();
    }

    /// `a * b`, clamped to the limits of `T`.
    template <Integer T>
    [[nodiscard]] constexpr T saturatingMul(T a, T b) noexcept
    {
        if (const std::optional<T> product = checkedMul(a, b))
            return *product;
        if constexpr (std::is_signed_v<T>)
            if ((a < 0) != (b < 0))
                return std::numeric_limits<T>::min();
        return std::numeric_limits<T>::max();
    }

    /// @}

    /// @name Conversion
    /// @{

    /// `value` converted to `To`, or `std::nullopt` when it does not fit: `narrow<std::uint8_t>(256)` and `narrow<unsigned>(-1)` are `std::nullopt`.
    template <Integer To, Integer From>
    [[nodiscard]] constexpr std::optional<To> narrow(From value) noexcept
    {
        // Compares values, never converted bits, like std::in_range(), which refuses the character types.
        using ToLimits = std::numeric_limits<To>;
        bool fits = false;
        if constexpr (std::is_signed_v<From> && std::is_signed_v<To>)
            fits = ToLimits::min() <= value && value <= ToLimits::max();
        else if constexpr (std::is_signed_v<From>)
            fits = value >= 0 && static_cast<std::make_unsigned_t<From>>(value) <= ToLimits::max();
        else
            fits = value <= static_cast<std::make_unsigned_t<To>>(ToLimits::max());
        if (!fits)
            return std::nullopt;
        return static_cast<To>(value);
    }

    /// @}
}
