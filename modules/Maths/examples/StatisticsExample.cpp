/// @file
/// @brief Statistics of NVLib::Maths over any range: mean, variance, standard deviation, median, quantile, min and max.

#include <NVLib/Maths/Statistics.hpp>

#include <array>
#include <cstdlib>
#include <print>
#include <ranges>
#include <vector>

int main()
{
    namespace Maths = NVLib::Maths;

    // Response times of a server, in milliseconds: the mean hides the slow request, the median and the 90th percentile show it.
    const std::vector<int> latencies{12, 15, 11, 14, 13, 250, 12, 16, 13, 14};
    constexpr double kP90 = 0.9;
    std::println("{:.1f} {:.1f} {:.1f}", Maths::mean(latencies).value_or(0), Maths::median(latencies).value_or(0),
                 Maths::quantile(latencies, kP90).value_or(0));   // 37.0 13.5 39.4

    // The spread of a sample: the textbook data set has a population standard deviation of exactly 2.
    const std::vector samples{2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0};
    std::println("{} {:.4f}", Maths::standardDeviation(samples).value_or(0),
                 Maths::sampleStandardDeviation(samples).value_or(0));   // 2 2.1381

    // The range of the values, in their own type; nothing to report for an empty range.
    if (const auto range = Maths::minMax(latencies))
        std::println("{} {}", range->min, range->max);   // 11 250
    std::println("{}", Maths::mean(std::vector<double>{}).has_value());   // false

    // Views work too: the mean of the first 100 integers, and of the squares of the even ones.
    constexpr int kEnd = 101;
    std::println("{}", Maths::mean(std::views::iota(1, kEnd)).value_or(0));   // 50.5
    constexpr int kTen = 10;
    auto evenSquares = std::views::iota(1, kTen + 1) | std::views::filter([](int value) { return value % 2 == 0; })
                       | std::views::transform([](int value) { return value * value; });
    std::println("{}", Maths::mean(evenSquares).value_or(0));   // 44

    // mean(), variance() and minMax() work at compile time.
    constexpr std::array kDice{1, 2, 3, 4, 5, 6};
    constexpr double kDiceMean = 3.5;
    static_assert(Maths::mean(kDice) == kDiceMean && Maths::minMax(kDice) == Maths::MinMax<int>{.min = kDice.front(), .max = kDice.back()});

    return EXIT_SUCCESS;
}
