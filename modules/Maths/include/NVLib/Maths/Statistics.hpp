/// @file
/// @brief Basic statistics over any range of numbers: mean, variance, standard deviation, median, quantile, minimum and maximum.
#pragma once

#include <NVLib/Maths/Concepts.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <optional>
#include <ranges>
#include <vector>

namespace NVLib::Maths {

    /// A range whose elements are Arithmetic: `std::vector<int>`, `std::array<double, 3>`, `std::views::iota(1, 101)`…
    template <typename R>
    concept ArithmeticRange = std::ranges::input_range<R> && Arithmetic<std::ranges::range_value_t<R>>;

    /// The smallest and the largest value of a range, given by minMax().
    template <Arithmetic T>
    struct MinMax {
        T min;   ///< The smallest value.
        T max;   ///< The largest value.

        [[nodiscard]] friend constexpr bool operator==(const MinMax&, const MinMax&) = default;
    };

    // NOLINTBEGIN(cppcoreguidelines-missing-std-forward): a range is iterated, never moved from

    namespace detail {

        /// The count, the mean and the sum of squared deviations, in one pass (Welford): stable for large values with a small spread.
        struct Moments {
            std::size_t count = 0;
            double mean = 0;
            double squaredDeviations = 0;
        };

        template <typename R>
        constexpr Moments moments(R&& values)
        {
            Moments result;
            for (const auto& element : values) {
                const auto value = static_cast<double>(element);
                ++result.count;
                const double delta = value - result.mean;
                result.mean += delta / static_cast<double>(result.count);
                result.squaredDeviations += delta * (value - result.mean);
            }
            return result;
        }

        /// The values as `double`s, copied once; std::nullopt when one is NaN, which cannot be ordered.
        template <typename R>
        std::optional<std::vector<double>> orderableCopy(R&& values)
        {
            std::vector<double> copy;
            if constexpr (std::ranges::sized_range<R>)
                copy.reserve(static_cast<std::size_t>(std::ranges::size(values)));
            for (const auto& element : values) {
                const auto value = static_cast<double>(element);
                if (std::isnan(value))
                    return std::nullopt;
                copy.push_back(value);
            }
            return copy;
        }

    }

    /// @name Statistics
    /// Over any input range, views included. An empty range gives `std::nullopt`.
    /// The results are `double`: integers beyond 2⁵³ lose precision. A NaN value gives NaN (mean and variance) or `std::nullopt` (the others).
    /// @{

    /// The arithmetic mean: `mean(std::vector{1, 2, 3, 4})` is 2.5.
    template <ArithmeticRange R>
    [[nodiscard]] constexpr std::optional<double> mean(R&& values)
    {
        const detail::Moments moments = detail::moments(values);
        if (moments.count == 0)
            return std::nullopt;
        return moments.mean;
    }

    /// The population variance, divided by n: 0 for one value.
    template <ArithmeticRange R>
    [[nodiscard]] constexpr std::optional<double> variance(R&& values)
    {
        const detail::Moments moments = detail::moments(values);
        if (moments.count == 0)
            return std::nullopt;
        return moments.squaredDeviations / static_cast<double>(moments.count);
    }

    /// The sample variance, divided by n - 1: `std::nullopt` for fewer than two values.
    template <ArithmeticRange R>
    [[nodiscard]] constexpr std::optional<double> sampleVariance(R&& values)
    {
        const detail::Moments moments = detail::moments(values);
        if (moments.count < 2)
            return std::nullopt;
        return moments.squaredDeviations / static_cast<double>(moments.count - 1);
    }

    /// The population standard deviation, the square root of variance().
    template <ArithmeticRange R>
    [[nodiscard]] std::optional<double> standardDeviation(R&& values)
    {
        return variance(values).transform([](double value) { return std::sqrt(value); });
    }

    /// The sample standard deviation, the square root of sampleVariance().
    template <ArithmeticRange R>
    [[nodiscard]] std::optional<double> sampleStandardDeviation(R&& values)
    {
        return sampleVariance(values).transform([](double value) { return std::sqrt(value); });
    }

    /// The `q` quantile, interpolated between the closest ranks like R and NumPy: 0 is the minimum, 0.5 the median, 1 the maximum.
    /// `std::nullopt` for `q` outside `[0, 1]` or NaN. Copies the values once, then O(n).
    template <ArithmeticRange R>
    [[nodiscard]] std::optional<double> quantile(R&& values, double q)
    {
        if (std::isnan(q) || q < 0.0 || q > 1.0)
            return std::nullopt;
        std::optional<std::vector<double>> copy = detail::orderableCopy(values);
        if (!copy || copy->empty())
            return std::nullopt;
        std::vector<double>& sorted = *copy;

        const double rank = q * static_cast<double>(sorted.size() - 1);
        const auto index = static_cast<std::size_t>(rank);   // ⌊rank⌋, since rank >= 0
        const double fraction = rank - static_cast<double>(index);
        const auto nth = std::next(sorted.begin(), static_cast<std::ptrdiff_t>(index));
        std::ranges::nth_element(sorted, nth);
        if (fraction == 0.0)
            return *nth;
        return std::lerp(*nth, *std::ranges::min_element(std::next(nth), sorted.end()), fraction);   // the next rank: the smallest above
    }

    /// The median, the middle value or the mean of the two middle values: `median(std::vector{1, 2, 3, 4})` is 2.5. O(n).
    template <ArithmeticRange R>
    [[nodiscard]] std::optional<double> median(R&& values)
    {
        constexpr double kHalf = 0.5;
        return quantile(values, kHalf);
    }

    /// The smallest and the largest value, in the type of the elements, in one pass: `minMax(std::vector{3, 1, 2})` is `{1, 3}`.
    template <ArithmeticRange R>
    [[nodiscard]] constexpr std::optional<MinMax<std::ranges::range_value_t<R>>> minMax(R&& values)
    {
        using T = std::ranges::range_value_t<R>;
        std::optional<MinMax<T>> result;
        for (const auto& element : values) {
            const T value = element;
            if constexpr (std::floating_point<T>)
                if (std::isnan(value))
                    return std::nullopt;
            if (!result)
                result = MinMax<T>{.min = value, .max = value};
            else
                *result = MinMax<T>{.min = std::min(result->min, value), .max = std::max(result->max, value)};
        }
        return result;
    }

    /// @}

    // NOLINTEND(cppcoreguidelines-missing-std-forward)
}
