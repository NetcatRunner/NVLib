/// @file
/// @brief Converting and wrapping angles, and the shortest turn between two of them, with NVLib::Maths.

#include <NVLib/Maths/Angle.hpp>

#include <NVLib/Maths/Constants.hpp>

#include <cstdlib>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // Degrees to radians and back.
    constexpr double kRightAngle = 90.0;
    std::println("{} {}", Maths::toRadians(kRightAngle), Maths::toDegrees(Maths::kPi<double>));   // 1.5707963267948966 180

    // A heading kept in [-180, 180): a turn and a half to the left, then a little more than half a turn to the right.
    constexpr double kTurnAndAHalf = 540.0;
    constexpr double kPastHalfTurn = -190.0;
    std::println("{} {}", Maths::wrapDegrees(kTurnAndAHalf), Maths::wrapDegrees(kPastHalfTurn));   // -180 170

    // The same in radians, in [-π, π): three quarters of a turn is a quarter turn the other way.
    constexpr double kThreeQuarters = 0.75;
    std::println("{}", Maths::wrapAngle(Maths::kTau<double> * kThreeQuarters));   // -1.5707963267948966

    // A compass turning from 350° to 10° turns 20° right, not 340° left; and back, 20° left.
    constexpr double kNorthWest = 350.0;
    constexpr double kNorthEast = 10.0;
    const double turn = Maths::angleDifference(Maths::toRadians(kNorthWest), Maths::toRadians(kNorthEast));
    const double back = Maths::angleDifference(Maths::toRadians(kNorthEast), Maths::toRadians(kNorthWest));
    std::println("{:.1f} {:.1f}", Maths::toDegrees(turn), Maths::toDegrees(back));   // 20.0 -20.0

    // The conversions work at compile time.
    constexpr double kHalfTurn = 180.0;
    static_assert(Maths::toDegrees(Maths::kPi<double>) == kHalfTurn);

    return EXIT_SUCCESS;
}
