/// @file
/// @brief Converting angles between degrees and radians, and wrapping them into one turn.
#pragma once

#include <NVLib/Maths/Constants.hpp>

#include <cmath>
#include <concepts>

namespace NVLib::Maths {

    namespace detail {

        /// `angle` in `[-halfTurn, halfTurn)`, exactly: std::fmod() is exact, and so is the one correction (Sterbenz lemma).
        /// Wrapping `angle + halfTurn` into `[0, turn)` would round, and change even an angle already in range.
        template <std::floating_point T>
        T wrapHalfTurn(T angle, T halfTurn) noexcept
        {
            const T turn = halfTurn * 2;
            T result = std::fmod(angle, turn);   // in (-turn, turn); NaN for NaN or an infinity
            if (result >= halfTurn)
                result -= turn;
            else if (result < -halfTurn)
                result += turn;
            return result;
        }

    }

    /// @name Angles
    /// The wrapping functions are exact, and give NaN for NaN or an infinity.
    /// They are not `constexpr`: they use `std::fmod`.
    /// @{

    /// `degrees` in radians: `toRadians(180.0)` is `kPi<double>`.
    template <std::floating_point T>
    [[nodiscard]] constexpr T toRadians(T degrees) noexcept
    {
        return degrees * kRadiansPerDegree<T>;
    }

    /// `radians` in degrees: `toDegrees(kPi<double>)` is 180.0.
    template <std::floating_point T>
    [[nodiscard]] constexpr T toDegrees(T radians) noexcept
    {
        return radians * kDegreesPerRadian<T>;
    }

    /// `radians` wrapped into `[-π, π)`: `wrapAngle(3π/2)` is `-π/2`, `wrapAngle(π)` is `-π`.
    template <std::floating_point T>
    [[nodiscard]] T wrapAngle(T radians) noexcept
    {
        return detail::wrapHalfTurn(radians, kPi<T>);
    }

    /// `degrees` wrapped into `[-180, 180)`: `wrapDegrees(540.0)` is -180.0, `wrapDegrees(-190.0)` is 170.0.
    template <std::floating_point T>
    [[nodiscard]] T wrapDegrees(T degrees) noexcept
    {
        constexpr T kHalfTurn = 180;
        return detail::wrapHalfTurn(degrees, kHalfTurn);
    }

    /// The shortest signed turn from `from` to `to`, in radians, in `[-π, π)`: from 350° to 10° is +20°. A half turn is `-π`.
    template <std::floating_point T>
    [[nodiscard]] T angleDifference(T from, T to) noexcept
    {
        return wrapAngle(to - from);
    }

    /// @}
}
