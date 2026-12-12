/// @file
/// @brief The mathematical constants of NVLib::Maths, for every floating-point type.

#include <NVLib/Maths/Constants.hpp>

#include <concepts>
#include <cstdlib>
#include <numbers>
#include <print>

namespace {

    /// The area of a circle: generic code takes the constant of its own type, without any conversion.
    template <std::floating_point T>
    constexpr T circleArea(T radius)
    {
        return NVLib::Maths::kPi<T> * radius * radius;
    }

}

int main()
{
    namespace Maths = NVLib::Maths;

    // One constant, rounded to each floating-point type.
    std::println("{}", Maths::kPi<float>);         // 3.1415927
    std::println("{}", Maths::kPi<double>);        // 3.141592653589793
    std::println("{}", Maths::kPi<long double>);   // 3.1415926535897932385

    // Generic code: the area of a circle of radius 2, in float and in double.
    constexpr float kRadiusFloat = 2.0F;
    constexpr double kRadiusDouble = 2.0;
    std::println("{} {}", circleArea(kRadiusFloat), circleArea(kRadiusDouble));   // 12.566371 12.566370614359172

    // The constants std::numbers lacks: a full turn, a right angle.
    std::println("{} {}", Maths::kTau<double>, Maths::kHalfPi<double>);   // 6.283185307179586 1.5707963267948966

    // Degrees to radians, and back.
    constexpr double kRightAngleDegrees = 90.0;
    const double radians = kRightAngleDegrees * Maths::kRadiansPerDegree<double>;
    std::println("{} rad = {} deg", radians, radians * Maths::kDegreesPerRadian<double>);   // 1.5707963267948966 rad = 90 deg

    // Everything is known at compile time.
    static_assert(Maths::kHalfPi<double> == std::numbers::pi / 2);

    return EXIT_SUCCESS;
}
