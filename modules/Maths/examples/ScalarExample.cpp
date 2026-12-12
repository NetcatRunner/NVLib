/// @file
/// @brief Small numeric helpers of NVLib::Maths: sign, rounded division, wrapping, range mapping, smooth steps.

#include <NVLib/Maths/Scalar.hpp>

#include <cstdlib>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // The sign of a velocity, as a number to multiply with.
    constexpr double kVelocity = -3.5;
    std::println("{}", Maths::sign(kVelocity));   // -1

    // How many pages for 23 items, 10 per page: rounded up.
    constexpr int kItems = 23;
    constexpr int kPerPage = 10;
    std::println("{} pages", Maths::ceilDiv(kItems, kPerPage));   // 3 pages

    // The tile of a position on a grid of 16-pixel tiles: rounded down, even left of the origin, where / gives 0.
    constexpr int kPosition = -5;
    constexpr int kTileSize = 16;
    std::println("{} {}", Maths::floorDiv(kPosition, kTileSize), kPosition / kTileSize);   // -1 0

    // A ring buffer of 8 slots: step back from slot 0 to slot 7, where % gives -1.
    constexpr int kSlots = 8;
    std::println("{} {}", Maths::wrap(0 - 1, kSlots), (0 - 1) % kSlots);   // 7 -1

    // An angle kept in [0, 360).
    constexpr double kFullTurn = 360.0;
    constexpr double kAngle = -90.0;
    std::println("{}", Maths::wrap(kAngle, kFullTurn));   // 270

    // A temperature in [-20, 40] °C mapped to a gauge of [0, 100] %.
    constexpr double kTemperature = 25.0;
    constexpr Maths::Interval<double> kCelsius{.min = -20.0, .max = 40.0};
    constexpr Maths::Interval<double> kGauge{.min = 0.0, .max = 100.0};
    std::println("{}%", Maths::remap(kTemperature, kCelsius, kGauge));   // 75%

    // How far a value is through a range, and a smooth fade-in over the same range.
    constexpr double kFadeStart = 10.0;
    constexpr double kFadeEnd = 20.0;
    constexpr double kTime = 12.5;
    std::println("{} {}", Maths::inverseLerp(kFadeStart, kFadeEnd, kTime), Maths::smoothStep(kFadeStart, kFadeEnd, kTime));   // 0.25 0.15625

    // Everything but the floating-point wrap() works at compile time.
    static_assert(Maths::ceilDiv(kItems, kPerPage) == 3);

    return EXIT_SUCCESS;
}
