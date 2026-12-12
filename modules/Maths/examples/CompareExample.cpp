/// @file
/// @brief Comparing floating-point numbers within a tolerance with NVLib::Maths.

#include <NVLib/Maths/Compare.hpp>

#include <cstdlib>
#include <limits>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // == fails on rounding errors; approxEqual() does not.
    constexpr double kOneTenth = 0.1;
    constexpr double kTwoTenths = 0.2;
    constexpr double kThreeTenths = 0.3;
    const double sum = kOneTenth + kTwoTenths;
    std::println("{} {}", sum == kThreeTenths, Maths::approxEqual(sum, kThreeTenths));   // false true

    // Relative for large values: 1 apart in a billion is a rounding error.
    constexpr double kBillion = 1e9;
    std::println("{}", Maths::approxEqual(kBillion, kBillion + 1));   // true

    // Absolute near zero, with isApproxZero() for a residue.
    constexpr double kResidue = 1e-12;
    constexpr double kOneThousandth = 1e-3;
    std::println("{} {}", Maths::isApproxZero(kResidue), Maths::isApproxZero(kOneThousandth));   // true false

    // A custom tolerance: 1 %.
    constexpr double kOnePercent = 0.01;
    constexpr double kPrice = 100.0;
    constexpr double kCloseEnough = 100.5;
    constexpr double kTooFar = 102.0;
    std::println("{} {}", Maths::approxEqual(kPrice, kCloseEnough, kOnePercent), Maths::approxEqual(kPrice, kTooFar, kOnePercent));   // true false

    // NaN is never equal, not even to itself.
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    std::println("{}", Maths::approxEqual(kNaN, kNaN));   // false

    // Everything works at compile time.
    static_assert(Maths::approxEqual(1.0, 1.0 + kResidue));

    return EXIT_SUCCESS;
}
