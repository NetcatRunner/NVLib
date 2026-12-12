/// @file
/// @brief Maths::Random, a seeded random number generator whose sequences are the same on every platform: uniform, normal and
/// weighted draws, shuffles, directions and rotations.
#pragma once

#include <NVLib/Maths/Export.hpp>
#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Quaternion.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <optional>
#include <random>
#include <ranges>
#include <span>
#include <type_traits>

namespace NVLib::Maths {

    /// A random number generator: `Random random{42};`, then `random.uniform(1, 6)` rolls a die.
    /// The same seed gives the same sequence everywhere: the engine is `std::mt19937_64`, whose sequence the standard fixes,
    /// and the distributions are NVLib's own, since those of `<random>` differ between standard libraries. They use only
    /// exact operations and `std::sqrt`, which IEEE 754 rounds the same everywhere; normal() alone also needs `std::log`.
    /// Copying a `Random` copies its state, about 2.5 KB: both copies then give the same sequence.
    /// @warning Not thread-safe: use one `Random` per thread.
    /// @warning Not cryptographic: its output can be predicted, so never use it for keys, tokens or passwords.
    class Random final {
    public:
        /// A generator seeded with `seed`, for a reproducible sequence.
        explicit Random(std::uint64_t seed) noexcept : _engine(seed) {}

        /// A generator seeded by `std::random_device`, for a different sequence on each run.
        /// Throws only what `std::random_device` throws when the system has no source of entropy.
        [[nodiscard]] NVLIB_MATHS_API static Random fromEntropy();

        /// @name Numbers
        /// @{

        /// 64 raw random bits.
        [[nodiscard]] std::uint64_t next() noexcept { return _engine(); }

        /// An integer in `[min, max]`, both included, without bias: `uniform(1, 6)` rolls a die.
        /// Any range of `T` works, `uniform(INT64_MIN, INT64_MAX)` included; `uniform(5, 5)` is 5 without drawing.
        /// `min > max` is an `assert`.
        template <Integer T>
        [[nodiscard]] T uniform(T min, T max) noexcept
        {
            assert(min <= max && "Random::uniform(): min must not exceed max");
            using Unsigned = std::make_unsigned_t<T>;
            const auto low = static_cast<Unsigned>(min);
            const auto span = static_cast<std::uint64_t>(static_cast<Unsigned>(static_cast<Unsigned>(max) - low));
            if (span == 0)
                return min;
            return static_cast<T>(static_cast<Unsigned>(low + static_cast<Unsigned>(below(span + 1))));   // span + 1 is 0 for 2⁶⁴ values
        }

        /// A floating-point number in `[min, max)`, `max` excluded even after rounding: `uniform(0.0, 1.0)`.
        /// Any finite bounds work, `(-DBL_MAX, DBL_MAX)` included; `uniform(1.0, 1.0)` is 1 without drawing.
        /// `min > max`, NaN or an infinite bound is an `assert`.
        template <std::floating_point T>
        [[nodiscard]] T uniform(T min, T max) noexcept
        {
            assert(min <= max && std::isfinite(min) && std::isfinite(max) && "Random::uniform(): needs finite bounds, min <= max");
            if (min == max)
                return min;
            constexpr T kHalf = T{1} / 2;
            const bool overflows = !std::isfinite(max - min);   // the width of (-DBL_MAX, DBL_MAX) is not a double
            while (true) {
                const T unit = unitInterval<T>();
                const T value = overflows ? 2 * ((kHalf * min) + (unit * ((kHalf * max) - (kHalf * min)))) : min + (unit * (max - min));
                if (value < max)   // rounding can reach max: draw again, which keeps the distribution uniform
                    return value;
            }
        }

        /// True with the probability `probability`: `chance(0.25)` is true once in four.
        /// Always false for `probability <= 0` or NaN, always true for `probability >= 1`, and then without drawing.
        [[nodiscard]] bool chance(double probability) noexcept
        {
            if (!(probability > 0.0))
                return false;
            if (probability >= 1.0)
                return true;
            return unitInterval<double>() < probability;
        }

        /// A number of the normal (Gaussian) distribution: `normal(175.0, 7.0)`, a height in cm, is within 7 of 175 two times in three.
        /// Marsaglia's polar method, keeping no second value, so the state stays the engine alone. A deviation of 0 gives `mean`
        /// without drawing; a negative deviation, NaN or an infinite argument is an `assert`.
        /// @warning Through `std::log`, the value may differ in its last bit between standard libraries; the draws do not.
        template <std::floating_point T>
        [[nodiscard]] T normal(T mean, T standardDeviation) noexcept
        {
            assert(std::isfinite(mean) && std::isfinite(standardDeviation) && standardDeviation >= 0
                   && "Random::normal(): needs a finite mean and a finite, non-negative deviation");
            if (standardDeviation == 0)
                return mean;
            const Vector<T, 2> point = insideBall<T, 2>();
            const T squared = lengthSquared(point);
            return mean + (standardDeviation * point.x() * std::sqrt(-2 * std::log(squared) / squared));
        }

        /// The index of one of `weights`, chosen with a probability proportional to its weight: with the weights `{1, 0, 3}`,
        /// 2 comes three times as often as 0, and 1 never. `std::nullopt`, without drawing, for no weight, a negative or
        /// non-finite weight, a total of 0, or a total beyond the largest `double`.
        [[nodiscard]] std::optional<std::size_t> weightedIndex(std::span<const double> weights) noexcept
        {
            double total = 0;
            for (const double weight : weights) {
                if (!std::isfinite(weight) || weight < 0)
                    return std::nullopt;
                total += weight;
            }
            if (total == 0 || !std::isfinite(total))
                return std::nullopt;
            const double target = unitInterval<double>() * total;   // below total, unless total is subnormal: then `last` below
            double cumulative = 0;
            std::size_t last = 0;
            for (std::size_t i = 0; i < weights.size(); ++i) {
                if (weights[i] > 0) {   // a weight of 0 adds nothing, so it is never chosen
                    cumulative += weights[i];   // the same sums, in the same order, as total
                    last = i;
                    if (target < cumulative)
                        return i;
                }
            }
            return last;
        }

        /// @}

        /// @name Ranges
        /// @{

        /// Shuffles `values` in place, every order equally likely (Fisher-Yates driven by uniform(), unlike `std::shuffle`).
        template <std::ranges::random_access_range R>
            requires std::ranges::sized_range<R> && std::permutable<std::ranges::iterator_t<R>>
        void shuffle(R&& values) noexcept   // NOLINT(cppcoreguidelines-missing-std-forward): the range is permuted, never moved from
        {
            using Difference = std::ranges::range_difference_t<R>;
            const auto first = std::ranges::begin(values);
            const auto size = static_cast<std::uint64_t>(std::ranges::size(values));
            for (std::uint64_t i = size; i > 1; --i) {
                const std::uint64_t j = below(i);   // in [0, i - 1]
                std::ranges::iter_swap(std::ranges::next(first, static_cast<Difference>(i - 1)), std::ranges::next(first, static_cast<Difference>(j)));
            }
        }

        /// An iterator to an element of `values`, each equally likely, or its end when it is empty.
        /// @warning For a temporary range, the result is `std::ranges::dangling`, which cannot be dereferenced.
        template <std::ranges::random_access_range R>
            requires std::ranges::sized_range<R>
        [[nodiscard]] std::ranges::borrowed_iterator_t<R> pick(R&& values) noexcept   // NOLINT(cppcoreguidelines-missing-std-forward): only iterated
        {
            const auto size = static_cast<std::uint64_t>(std::ranges::size(values));
            return std::ranges::next(std::ranges::begin(values), static_cast<std::ranges::range_difference_t<R>>(size == 0 ? 0 : below(size)));
        }

        /// @}

        /// @name Directions and rotations
        /// Uniform: every direction, every point, every rotation equally likely. The points are drawn in a square or a cube
        /// until one falls inside the disc or the ball, so they do not crowd the centre as a random radius would; a direction
        /// is such a point scaled to length 1, within rounding.
        /// @{

        /// A direction in the plane, a point on the unit circle: `onUnitCircle<double>()`.
        template <std::floating_point T>
        [[nodiscard]] Vector<T, 2> onUnitCircle() noexcept
        {
            return onBallSurface<T, 2>();
        }

        /// A point inside the unit disc, of length below 1: the spread of a shot, `insideUnitCircle<double>() * radius`.
        template <std::floating_point T>
        [[nodiscard]] Vector<T, 2> insideUnitCircle() noexcept
        {
            return insideBall<T, 2>();
        }

        /// A direction in space, a point on the unit sphere: `onUnitSphere<double>()`.
        template <std::floating_point T>
        [[nodiscard]] Vector<T, 3> onUnitSphere() noexcept
        {
            return onBallSurface<T, 3>();
        }

        /// A point inside the unit ball, of length below 1: `insideUnitSphere<double>() * radius`.
        template <std::floating_point T>
        [[nodiscard]] Vector<T, 3> insideUnitSphere() noexcept
        {
            return insideBall<T, 3>();
        }

        /// A rotation, a unit quaternion: `rotation<double>()` gives a random orientation, every one equally likely.
        /// Marsaglia's point on the 4D sphere, from two points in the disc: no sine, so the same on every platform.
        template <std::floating_point T>
        [[nodiscard]] Quaternion<T> rotation() noexcept
        {
            const Vector<T, 2> first = insideBall<T, 2>();
            const Vector<T, 2> second = insideBall<T, 2>();
            const T scale = std::sqrt((1 - lengthSquared(first)) / lengthSquared(second));
            return {.w = first.x(), .x = first.y(), .y = second.x() * scale, .z = second.y() * scale};
        }

        /// @}

    private:
        /// An integer in `[0, bound - 1]` without bias, for `bound > 0`, or any 64 bits when `bound` is 0, meaning 2⁶⁴:
        /// draws below the largest multiple of `bound` are kept, the others drawn again (less than half of them).
        std::uint64_t below(std::uint64_t bound) noexcept
        {
            if (bound == 0)
                return next();
            const std::uint64_t rejected = (0 - bound) % bound;   // 2⁶⁴ mod bound: the draws that would favour small values
            while (true) {
                const std::uint64_t value = next();
                if (value >= rejected)
                    return value % bound;
            }
        }

        /// A number in `[0, 1)` on the grid of the mantissa of `T`: the top bits of next(), scaled exactly.
        template <std::floating_point T>
        T unitInterval() noexcept
        {
            constexpr int kWordBits = std::numeric_limits<std::uint64_t>::digits;
            constexpr int kBits = std::min(std::numeric_limits<T>::digits, kWordBits);
            constexpr T kScale = T{1} / static_cast<T>(std::uint64_t{1} << (kBits - 1)) / 2;   // 2^-kBits, exact
            return static_cast<T>(next() >> (kWordBits - kBits)) * kScale;
        }

        /// A point strictly inside the unit ball of `N` dimensions, never its centre: points of the cube [-1, 1)^N, drawn
        /// coordinate by coordinate, until one falls inside (79 % of them in 2D, 52 % in 3D).
        template <std::floating_point T, std::size_t N>
        Vector<T, N> insideBall() noexcept
        {
            while (true) {
                Vector<T, N> point;
                for (T& coordinate : point.components)
                    coordinate = (2 * unitInterval<T>()) - 1;   // exact: the grid of unitInterval() doubled, then shifted
                const T squared = lengthSquared(point);
                if (squared < 1 && squared != 0)   // a sum of squares: never negative
                    return point;
            }
        }

        /// A point on the unit sphere of `N` dimensions: a point of the ball, scaled to length 1.
        template <std::floating_point T, std::size_t N>
        Vector<T, N> onBallSurface() noexcept
        {
            const Vector<T, N> point = insideBall<T, N>();
            return point / std::sqrt(lengthSquared(point));
        }

        std::mt19937_64 _engine;
    };

}
