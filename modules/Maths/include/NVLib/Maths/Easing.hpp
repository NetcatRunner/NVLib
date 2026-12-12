/// @file
/// @brief Maths::ease(), the standard easing curves of animations and transitions (Robert Penner's, as on https://easings.net).
#pragma once

#include <NVLib/Maths/Constants.hpp>

#include <cmath>
#include <concepts>
#include <cstdint>

namespace NVLib::Maths {

    /// An easing curve, the shape of a transition: In starts slowly, Out ends slowly, InOut does both; ease() evaluates it.
    enum class Easing : std::uint8_t {
        Linear,         ///< t: a constant speed.
        InQuad,         ///< t².
        OutQuad,        ///< 1 - (1 - t)².
        InOutQuad,      ///< InQuad over the first half, OutQuad over the second.
        InCubic,        ///< t³.
        OutCubic,       ///< 1 - (1 - t)³.
        InOutCubic,     ///< InCubic over the first half, OutCubic over the second.
        InQuart,        ///< t⁴.
        OutQuart,       ///< 1 - (1 - t)⁴.
        InOutQuart,     ///< InQuart over the first half, OutQuart over the second.
        InSine,         ///< 1 - cos(tπ/2), the gentlest.
        OutSine,        ///< sin(tπ/2).
        InOutSine,      ///< (1 - cos(tπ)) / 2.
        InExpo,         ///< 2^(10t - 10), the sharpest.
        OutExpo,        ///< 1 - 2^(-10t).
        InOutExpo,      ///< InExpo over the first half, OutExpo over the second.
        InCirc,         ///< 1 - √(1 - t²), a quarter of a circle.
        OutCirc,        ///< √(1 - (t - 1)²).
        InOutCirc,      ///< InCirc over the first half, OutCirc over the second.
        InBack,         ///< Pulls back first, down to -0.1.
        OutBack,        ///< Overshoots at the end, up to 1.1.
        InOutBack,      ///< Pulls back first and overshoots at the end, by 0.1 each.
        InElastic,      ///< Oscillates like a plucked spring first, down to -0.37.
        OutElastic,     ///< Oscillates like a released spring at the end, up to 1.37.
        InOutElastic,   ///< Oscillates first and at the end, by 0.12 each.
        InBounce,       ///< Bounces three times first: InBounce(t) = 1 - OutBounce(1 - t).
        OutBounce,      ///< Falls and bounces three times at the end, like a dropped ball.
        InOutBounce,    ///< InBounce over the first half, OutBounce over the second.
    };

    namespace detail {

        // Each family is written once, as its In curve; out() and inOut() build the two others the way the reference
        // formulas of easings.net do, and the tests check every curve against those formulas.

        /// The Out curve of `in`: `in` played backward and upside down.
        template <std::floating_point T, typename In>
        constexpr T out(In in, T t) noexcept { return 1 - in(1 - t); }

        /// The InOut curve of `in`: `in` at double speed over the first half, its Out curve over the second.
        template <std::floating_point T, typename In>
        constexpr T inOut(In in, T t) noexcept { return t < T{1} / 2 ? in(2 * t) / 2 : 1 - (in(2 - (2 * t)) / 2); }

        template <std::floating_point T>
        constexpr T quad(T t) noexcept { return t * t; }

        template <std::floating_point T>
        constexpr T cubic(T t) noexcept { return t * t * t; }

        template <std::floating_point T>
        constexpr T quart(T t) noexcept { return (t * t) * (t * t); }

        template <std::floating_point T>
        T sine(T t) noexcept { return 1 - std::cos(t * kHalfPi<T>); }

        /// How steep Expo and Elastic are: 2^(10t - 10) rises from 2^-10, about 0.001, at t = 0 to 1 at t = 1.
        template <std::floating_point T>
        inline constexpr T kSteepness = 10;

        template <std::floating_point T>
        T expo(T t) noexcept { return std::exp2(kSteepness<T> * (t - 1)); }

        template <std::floating_point T>
        T circ(T t) noexcept { return 1 - std::sqrt(1 - (t * t)); }

        /// Back with a given pull: t²((pull + 1)t - pull), which dips below 0 before it rises to 1.
        template <std::floating_point T>
        constexpr T back(T t, T pull) noexcept { return t * t * (((pull + 1) * t) - pull); }

        /// Penner's pull, which dips to -0.1.
        template <std::floating_point T>
        inline constexpr T kPull = static_cast<T>(1.70158L);

        /// The pull of the halves of InOutBack: played at double speed, they need it 1.525 times stronger to dip to -0.1 too.
        template <std::floating_point T>
        inline constexpr T kHalfPull = kPull<T> * static_cast<T>(1.525L);

        template <std::floating_point T>
        constexpr T backIn(T t) noexcept { return back(t, kPull<T>); }

        template <std::floating_point T>
        constexpr T backInHalf(T t) noexcept { return back(t, kHalfPull<T>); }

        /// Elastic with a given period, in tenths of t: 2^(10t - 10) times a sine that ends on its trough, so at 1.
        template <std::floating_point T>
        T elastic(T t, T period) noexcept
        {
            const T phase = (kSteepness<T> * (t - 1)) - (period / 4);
            return -std::exp2(kSteepness<T> * (t - 1)) * std::sin(phase * kTau<T> / period);
        }

        /// Penner's period of Elastic, 0.3 of t, and the longer one of the halves of InOutElastic, 0.45.
        template <std::floating_point T>
        inline constexpr T kPeriod = 3;

        template <std::floating_point T>
        inline constexpr T kHalfPeriod = static_cast<T>(4.5L);

        template <std::floating_point T>
        T elasticIn(T t) noexcept { return elastic(t, kPeriod<T>); }

        template <std::floating_point T>
        T elasticInHalf(T t) noexcept { return elastic(t, kHalfPeriod<T>); }

        /// Out Bounce, the curve of its family: with u = 2.75t, a fall u² up to 1 at u = 1, then three bounces, each half
        /// as long and a quarter as high as the previous one, that end at u = 2, 2.5 and 2.75.
        template <std::floating_point T>
        constexpr T bounceOut(T t) noexcept
        {
            constexpr T kLength = static_cast<T>(2.75L);
            constexpr T kLastStart = static_cast<T>(2.5L);
            const T u = t * kLength;
            // The bounce from `start`, `length` long: it leaves 1 and comes back to it, (length / 2)² lower at its middle.
            const auto bounce = [u](T start, T length) {
                const T fromMiddle = u - start - (length / 2);
                return (fromMiddle * fromMiddle) + 1 - (length * length / 4);
            };
            if (u < 1)
                return u * u;
            if (u < 2)
                return bounce(1, 1);
            if (u < kLastStart)
                return bounce(2, T{1} / 2);
            return bounce(kLastStart, T{1} / 4);
        }

        template <std::floating_point T>
        constexpr T bounceIn(T t) noexcept { return out(bounceOut<T>, t); }

    }

    /// The eased progress at `t`, the fraction of the transition elapsed, clamped to [0, 1]: `ease(Easing::InQuad, 0.5)` is 0.25.
    /// Every curve gives exactly 0 at 0 and 1 at 1; between them, Back and Elastic leave [0, 1] on purpose. NaN gives NaN,
    /// and a value outside the enumeration (from a cast) behaves as Linear.
    template <std::floating_point T>
    [[nodiscard]] T ease(Easing easing, T t) noexcept
    {
        if (std::isnan(t))
            return t;
        if (t <= 0)
            return 0;
        if (t >= 1)
            return 1;
        using enum Easing;
        switch (easing) {
            case Linear: return t;
            case InQuad: return detail::quad(t);
            case OutQuad: return detail::out(detail::quad<T>, t);
            case InOutQuad: return detail::inOut(detail::quad<T>, t);
            case InCubic: return detail::cubic(t);
            case OutCubic: return detail::out(detail::cubic<T>, t);
            case InOutCubic: return detail::inOut(detail::cubic<T>, t);
            case InQuart: return detail::quart(t);
            case OutQuart: return detail::out(detail::quart<T>, t);
            case InOutQuart: return detail::inOut(detail::quart<T>, t);
            case InSine: return detail::sine(t);
            case OutSine: return detail::out(detail::sine<T>, t);
            case InOutSine: return detail::inOut(detail::sine<T>, t);
            case InExpo: return detail::expo(t);
            case OutExpo: return detail::out(detail::expo<T>, t);
            case InOutExpo: return detail::inOut(detail::expo<T>, t);
            case InCirc: return detail::circ(t);
            case OutCirc: return detail::out(detail::circ<T>, t);
            case InOutCirc: return detail::inOut(detail::circ<T>, t);
            case InBack: return detail::backIn(t);
            case OutBack: return detail::out(detail::backIn<T>, t);
            case InOutBack: return detail::inOut(detail::backInHalf<T>, t);
            case InElastic: return detail::elasticIn(t);
            case OutElastic: return detail::out(detail::elasticIn<T>, t);
            case InOutElastic: return detail::inOut(detail::elasticInHalf<T>, t);
            case InBounce: return detail::bounceIn(t);
            case OutBounce: return detail::bounceOut(t);
            case InOutBounce: return detail::inOut(detail::bounceIn<T>, t);
        }
        return t;   // a value outside the enumeration: Linear
    }
}
