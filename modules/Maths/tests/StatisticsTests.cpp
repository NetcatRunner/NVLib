#include <NVLib/Maths/Statistics.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <list>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

namespace Maths = NVLib::Maths;

namespace {

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr double kQuarter = 0.25;
    constexpr double kHalf = 0.5;
    constexpr double kThreeQuarters = 0.75;
    constexpr double kAboveOne = 1.5;
    constexpr int kIotaEnd = 101;
    constexpr double kIotaMean = 50.5;
    constexpr std::size_t kSampleSize = 1001;
    constexpr std::size_t kQuantileSteps = 100;
    constexpr int kMultiplier = 7919;   // a prime, so that the values of sample() are a shuffled permutation
    constexpr double kSampleTolerance = 1e-9;
    constexpr std::size_t kSmallSizes = 9;
    constexpr double kThreshold = 4.0;
    constexpr double kOneToFourMean = 2.5;
    constexpr double kOneToFourVariance = 1.25;
    constexpr double kOneToFourSampleVariance = 5.0 / 3.0;

    /// The textbook data set: mean 5, population variance 4, population standard deviation 2.
    const std::vector<double> kTextbook{2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0};

    /// `size` values 0 … size - 1 in a scrambled order, so that the quantiles have to sort.
    std::vector<int> sample(std::size_t size)
    {
        std::vector<int> values;
        values.reserve(size);
        for (std::size_t i = 0; i < size; ++i)
            values.push_back(static_cast<int>(i * kMultiplier % size));
        return values;
    }

    /// The `q` quantile by the definition: sort, then interpolate between the closest ranks.
    double referenceQuantile(std::vector<int> values, double q)
    {
        std::ranges::sort(values);
        const double rank = q * static_cast<double>(values.size() - 1);
        const auto below = static_cast<std::size_t>(std::floor(rank));
        const std::size_t above = std::min(below + 1, values.size() - 1);
        const double fraction = rank - static_cast<double>(below);
        return (static_cast<double>(values[below]) * (1.0 - fraction)) + (static_cast<double>(values[above]) * fraction);
    }

    // ── Compile time ────────────────────────────────────────────────────────────────────────────────────────────────

    constexpr std::array kOneToFour{1, 2, 3, 4};
    constexpr std::array kUnsorted{3, 1, 2};
    constexpr std::array<int, 0> kEmpty{};

    static_assert(Maths::mean(kOneToFour) == kOneToFourMean);
    static_assert(Maths::variance(kOneToFour) == kOneToFourVariance);
    static_assert(Maths::sampleVariance(kOneToFour) == kOneToFourSampleVariance);
    static_assert(!Maths::mean(kEmpty) && !Maths::variance(kEmpty) && !Maths::minMax(kEmpty));
    static_assert(Maths::minMax(kUnsorted) == Maths::MinMax<int>{.min = 1, .max = 3});

    static_assert(Maths::ArithmeticRange<std::vector<int>>);
    static_assert(Maths::ArithmeticRange<const std::array<double, 3>&>);
    static_assert(Maths::ArithmeticRange<std::list<unsigned char>>);
    static_assert(Maths::ArithmeticRange<std::ranges::iota_view<int, int>>);
    static_assert(!Maths::ArithmeticRange<std::vector<bool>>);
    static_assert(!Maths::ArithmeticRange<std::vector<std::string>>);
    static_assert(!Maths::ArithmeticRange<int>);

    static_assert(std::same_as<decltype(Maths::minMax(std::vector<std::int8_t>{})), std::optional<Maths::MinMax<std::int8_t>>>);
    static_assert(std::same_as<decltype(Maths::median(std::vector<int>{})), std::optional<double>>);

}

// ── mean() ──────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsStatisticsTests, MeanOfIntegersIsADouble)
{
    EXPECT_EQ(Maths::mean(std::vector{1, 2, 3, 4}), 2.5);
    EXPECT_EQ(Maths::mean(kTextbook), 5.0);
}

TEST(MathsStatisticsTests, MeanOfNothingIsNullopt)
{
    EXPECT_EQ(Maths::mean(std::vector<double>{}), std::nullopt);
}

TEST(MathsStatisticsTests, MeanOfOneValueIsThatValue)
{
    EXPECT_EQ(Maths::mean(std::vector{-7}), -7.0);
}

TEST(MathsStatisticsTests, MeanTakesViews)
{
    EXPECT_EQ(Maths::mean(std::views::iota(1, kIotaEnd)), kIotaMean);
    EXPECT_EQ(Maths::mean(kTextbook | std::views::filter([](double value) { return value > kThreshold; })), 6.5);
    EXPECT_EQ(Maths::mean(std::list{1, 2}), 1.5);
}

TEST(MathsStatisticsTests, MeanDoesNotOverflowTheElementType)
{
    constexpr int kMax = std::numeric_limits<int>::max();
    EXPECT_EQ(Maths::mean(std::vector{kMax, kMax, kMax}), static_cast<double>(kMax));
    EXPECT_EQ(Maths::mean(std::vector<std::uint8_t>{255, 255}), 255.0);
}

TEST(MathsStatisticsTests, MeanWithANaNIsNaN)
{
    const std::optional<double> result = Maths::mean(std::vector{1.0, kNaN, 3.0});
    EXPECT_TRUE(result && std::isnan(*result));
}

// ── variance(), sampleVariance() ────────────────────────────────────────────────────────────────────────────────────

TEST(MathsStatisticsTests, VarianceOfTheTextbookDataSet)
{
    EXPECT_EQ(Maths::variance(kTextbook), 4.0);
    EXPECT_EQ(Maths::sampleVariance(kTextbook), 32.0 / 7.0);
}

TEST(MathsStatisticsTests, VarianceIsStableForLargeValuesWithASmallSpread)
{
    // The naive Σx² - n·mean² loses every digit here; Welford's algorithm stays exact.
    const std::vector values{1e9 + 4, 1e9 + 7, 1e9 + 13, 1e9 + 16};
    EXPECT_EQ(Maths::variance(values), 22.5);
    EXPECT_EQ(Maths::sampleVariance(values), 30.0);
    EXPECT_EQ(Maths::mean(values), 1e9 + 10);
}

TEST(MathsStatisticsTests, VarianceOfOneValue)
{
    EXPECT_EQ(Maths::variance(std::vector{42}), 0.0);
    EXPECT_EQ(Maths::sampleVariance(std::vector{42}), std::nullopt);
}

TEST(MathsStatisticsTests, VarianceOfNothingIsNullopt)
{
    EXPECT_EQ(Maths::variance(std::vector<int>{}), std::nullopt);
    EXPECT_EQ(Maths::sampleVariance(std::vector<int>{}), std::nullopt);
}

TEST(MathsStatisticsTests, VarianceOfEqualValuesIsZero)
{
    EXPECT_EQ(Maths::variance(std::vector{0.1, 0.1, 0.1, 0.1}), 0.0);
}

TEST(MathsStatisticsTests, VarianceWithANaNIsNaN)
{
    const std::optional<double> result = Maths::variance(std::vector{1.0, kNaN});
    EXPECT_TRUE(result && std::isnan(*result));
}

// ── standardDeviation(), sampleStandardDeviation() ──────────────────────────────────────────────────────────────────

TEST(MathsStatisticsTests, StandardDeviationIsTheSquareRootOfTheVariance)
{
    EXPECT_EQ(Maths::standardDeviation(kTextbook), 2.0);
    EXPECT_EQ(Maths::sampleStandardDeviation(kTextbook), std::sqrt(32.0 / 7.0));
}

TEST(MathsStatisticsTests, StandardDeviationOfTooFewValues)
{
    EXPECT_EQ(Maths::standardDeviation(std::vector<int>{}), std::nullopt);
    EXPECT_EQ(Maths::standardDeviation(std::vector{5}), 0.0);
    EXPECT_EQ(Maths::sampleStandardDeviation(std::vector{5}), std::nullopt);
}

// ── median() ────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsStatisticsTests, MedianOfAnOddCountIsTheMiddleValue)
{
    EXPECT_EQ(Maths::median(std::vector{5, 1, 3}), 3.0);
}

TEST(MathsStatisticsTests, MedianOfAnEvenCountIsTheMeanOfTheTwoMiddleValues)
{
    EXPECT_EQ(Maths::median(std::vector{4, 1, 3, 2}), 2.5);
    EXPECT_EQ(Maths::median(kTextbook), 4.5);
}

TEST(MathsStatisticsTests, MedianOfOneOrNoValue)
{
    EXPECT_EQ(Maths::median(std::vector{-3}), -3.0);
    EXPECT_EQ(Maths::median(std::vector<int>{}), std::nullopt);
}

TEST(MathsStatisticsTests, MedianLeavesTheInputUntouched)
{
    std::vector values(kUnsorted.begin(), kUnsorted.end());   // NOLINT(misc-const-correctness): non-const on purpose, median() must not sort it
    const std::vector copy = values;
    EXPECT_EQ(Maths::median(values), 2.0);
    EXPECT_EQ(values, copy);
}

TEST(MathsStatisticsTests, MedianTakesAnyInputRange)
{
    EXPECT_EQ(Maths::median(std::list{9, 7, 8}), 8.0);
    EXPECT_EQ(Maths::median(std::views::iota(1, kIotaEnd)), kIotaMean);
}

TEST(MathsStatisticsTests, MedianWithANaNIsNullopt)
{
    EXPECT_EQ(Maths::median(std::vector{1.0, kNaN, 3.0}), std::nullopt);
}

TEST(MathsStatisticsTests, MedianWithInfinities)
{
    EXPECT_EQ(Maths::median(std::vector{-kInfinity, 0.0, kInfinity}), 0.0);
}

// ── quantile() ──────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsStatisticsTests, QuantileZeroAndOneAreTheExtremes)
{
    const std::vector values{4, -2, 9, 0};
    EXPECT_EQ(Maths::quantile(values, 0.0), -2.0);
    EXPECT_EQ(Maths::quantile(values, 1.0), 9.0);
}

TEST(MathsStatisticsTests, QuantileInterpolatesLikeNumPy)
{
    // numpy.quantile([1, 2, 3, 4], [0.25, 0.5, 0.75]) == [1.75, 2.5, 3.25]
    const std::vector values{4, 3, 2, 1};
    EXPECT_EQ(Maths::quantile(values, kQuarter), 1.75);
    EXPECT_EQ(Maths::quantile(values, kHalf), 2.5);
    EXPECT_EQ(Maths::quantile(values, kThreeQuarters), 3.25);
    EXPECT_EQ(Maths::quantile(std::vector{1, 2, 3, 4, 5}, kQuarter), 2.0);
}

TEST(MathsStatisticsTests, QuantileOutsideZeroOneIsNullopt)
{
    const std::vector values{1, 2, 3};
    EXPECT_EQ(Maths::quantile(values, -kQuarter), std::nullopt);
    EXPECT_EQ(Maths::quantile(values, kAboveOne), std::nullopt);
    EXPECT_EQ(Maths::quantile(values, kNaN), std::nullopt);
    EXPECT_EQ(Maths::quantile(values, kInfinity), std::nullopt);
}

TEST(MathsStatisticsTests, QuantileOfOneOrNoValue)
{
    EXPECT_EQ(Maths::quantile(std::vector{7}, kQuarter), 7.0);
    EXPECT_EQ(Maths::quantile(std::vector<int>{}, kHalf), std::nullopt);
}

TEST(MathsStatisticsTests, QuantileWithANaNIsNullopt)
{
    EXPECT_EQ(Maths::quantile(std::vector{kNaN}, 0.0), std::nullopt);
}

TEST(MathsStatisticsTests, QuantileMatchesTheSortedDefinition)
{
    const std::vector<int> values = sample(kSampleSize);
    for (std::size_t step = 0; step <= kQuantileSteps; ++step) {
        const double q = static_cast<double>(step) / static_cast<double>(kQuantileSteps);
        const std::optional<double> result = Maths::quantile(values, q);
        ASSERT_TRUE(result.has_value()) << q;
        EXPECT_NEAR(result.value_or(kNaN), referenceQuantile(values, q), kSampleTolerance) << q;
    }
}

TEST(MathsStatisticsTests, QuantileOfEveryRankOfASmallSample)
{
    for (std::size_t size = 1; size <= kSmallSizes; ++size) {
        const std::vector<int> values = sample(size);
        for (std::size_t step = 0; step <= kQuantileSteps; ++step) {
            const double q = static_cast<double>(step) / static_cast<double>(kQuantileSteps);
            EXPECT_NEAR(Maths::quantile(values, q).value_or(kNaN), referenceQuantile(values, q), kSampleTolerance)
                << size << ' ' << q;
        }
    }
}

// ── minMax() ────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsStatisticsTests, MinMaxFindsBothInOnePass)
{
    EXPECT_EQ(Maths::minMax(std::vector{3, -1, 7, 2}), (Maths::MinMax<int>{.min = -1, .max = 7}));
}

TEST(MathsStatisticsTests, MinMaxOfOneOrNoValue)
{
    EXPECT_EQ(Maths::minMax(std::vector{-2.5}), (Maths::MinMax<double>{.min = -2.5, .max = -2.5}));
    EXPECT_EQ(Maths::minMax(std::vector<double>{}), std::nullopt);
}

TEST(MathsStatisticsTests, MinMaxKeepsTheElementTypeExact)
{
    // Through double, these two 64-bit values would round to the same number.
    constexpr std::uint64_t kMax = std::numeric_limits<std::uint64_t>::max();
    EXPECT_EQ(Maths::minMax(std::vector{kMax, kMax - 1}), (Maths::MinMax<std::uint64_t>{.min = kMax - 1, .max = kMax}));
}

TEST(MathsStatisticsTests, MinMaxOfNumericLimits)
{
    constexpr std::int8_t kLowest = std::numeric_limits<std::int8_t>::lowest();
    constexpr std::int8_t kHighest = std::numeric_limits<std::int8_t>::max();
    EXPECT_EQ(Maths::minMax(std::vector<std::int8_t>{0, kHighest, kLowest}),
              (Maths::MinMax<std::int8_t>{.min = kLowest, .max = kHighest}));
}

TEST(MathsStatisticsTests, MinMaxWithInfinities)
{
    EXPECT_EQ(Maths::minMax(std::vector{1.0, kInfinity, -kInfinity}), (Maths::MinMax<double>{.min = -kInfinity, .max = kInfinity}));
}

TEST(MathsStatisticsTests, MinMaxWithANaNIsNullopt)
{
    EXPECT_EQ(Maths::minMax(std::vector{kNaN, 1.0}), std::nullopt);
    EXPECT_EQ(Maths::minMax(std::vector{1.0, kNaN}), std::nullopt);
}

TEST(MathsStatisticsTests, MinMaxTakesViews)
{
    EXPECT_EQ(Maths::minMax(std::views::iota(-5, 6) | std::views::transform([](int value) { return value * value; })),
              (Maths::MinMax<int>{.min = 0, .max = 25}));
}
