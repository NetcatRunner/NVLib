#include <NVLib/Maths/Angle.hpp>

#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Constants.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <concepts>
#include <limits>

namespace Maths = NVLib::Maths;

namespace {

    constexpr double kHalfTurnDegrees = 180.0;
    constexpr double kRightAngleDegrees = 90.0;

    template <typename T>
    constexpr T kNaN = std::numeric_limits<T>::quiet_NaN();
    template <typename T>
    constexpr T kInfinity = std::numeric_limits<T>::infinity();

    /// Whether toRadians() accepts a `T`: floating-point types only.
    template <typename T>
    concept CanConvert = requires(T angle) { Maths::toRadians(angle); };

    /// The conversions of `T` at the key angles, at compile time.
    template <std::floating_point T>
    consteval bool checkConversions()
    {
        constexpr T kHalfTurn = 180;
        constexpr T kRightAngle = 90;
        static_assert(Maths::toDegrees(Maths::kPi<T>) == kHalfTurn && Maths::toRadians(kHalfTurn) == Maths::kPi<T>);
        static_assert(Maths::toDegrees(Maths::kHalfPi<T>) == kRightAngle && Maths::toRadians(kRightAngle) == Maths::kHalfPi<T>);
        static_assert(Maths::toDegrees(T{0}) == T{0} && Maths::toRadians(-kHalfTurn) == -Maths::kPi<T>);
        return true;
    }

    /// Whether `angle` lies in `[-π, π)`.
    template <std::floating_point T>
    bool isInHalfTurn(T angle)
    {
        return angle >= -Maths::kPi<T> && angle < Maths::kPi<T>;
    }

    /// The same edge cases in every floating-point type.
    template <typename T>
    class MathsAngleTests : public testing::Test {};

    using FloatingPointTypes = testing::Types<float, double, long double>;

}

// ── Compile time ────────────────────────────────────────────────────────────────────────────────

static_assert(Maths::toDegrees(Maths::kPi<double>) == kHalfTurnDegrees);
static_assert(Maths::toRadians(kHalfTurnDegrees) == Maths::kPi<double> && Maths::toDegrees(Maths::kHalfPi<double>) == kRightAngleDegrees);
static_assert(checkConversions<float>() && checkConversions<double>() && checkConversions<long double>());

// No silent integer maths.
static_assert(CanConvert<float> && CanConvert<double> && CanConvert<long double>);
static_assert(!CanConvert<int> && !CanConvert<bool> && !CanConvert<long>);

// ── toRadians() and toDegrees() ─────────────────────────────────────────────────────────────────

TEST(MathsAngleTests, ConvertsBetweenDegreesAndRadians)
{
    EXPECT_EQ(Maths::toRadians(180.0), Maths::kPi<double>);
    EXPECT_EQ(Maths::toRadians(-90.0), -Maths::kHalfPi<double>);
    EXPECT_EQ(Maths::toDegrees(Maths::kHalfPi<double>), 90.0);
    EXPECT_EQ(Maths::toDegrees(Maths::kTau<double>), 360.0);
    EXPECT_TRUE(Maths::approxEqual(Maths::toDegrees(Maths::toRadians(37.5)), 37.5));
}

TEST(MathsAngleTests, ConversionsKeepNaNAndInfinity)
{
    EXPECT_TRUE(std::isnan(Maths::toRadians(kNaN<double>)));
    EXPECT_TRUE(std::isnan(Maths::toDegrees(kNaN<double>)));
    EXPECT_EQ(Maths::toRadians(kInfinity<double>), kInfinity<double>);
    EXPECT_EQ(Maths::toDegrees(-kInfinity<double>), -kInfinity<double>);
}

// ── wrapAngle() ─────────────────────────────────────────────────────────────────────────────────

TEST(MathsAngleTests, WrapAngleRangeIsHalfOpen)
{
    EXPECT_EQ(Maths::wrapAngle(Maths::kPi<double>), -Maths::kPi<double>);
    EXPECT_EQ(Maths::wrapAngle(-Maths::kPi<double>), -Maths::kPi<double>);
    EXPECT_EQ(Maths::wrapAngle(std::nextafter(Maths::kPi<double>, 0.0)), std::nextafter(Maths::kPi<double>, 0.0));
    EXPECT_TRUE(isInHalfTurn(Maths::wrapAngle(std::nextafter(-Maths::kPi<double>, -4.0))));
}

TEST(MathsAngleTests, WrapAngleKeepsAnAngleInRangeExactly)
{
    EXPECT_EQ(Maths::wrapAngle(0.0), 0.0);
    EXPECT_EQ(Maths::wrapAngle(0.1), 0.1);
    EXPECT_EQ(Maths::wrapAngle(1e-20), 1e-20);
    EXPECT_EQ(Maths::wrapAngle(-3.0), -3.0);
}

TEST(MathsAngleTests, WrapAngleBringsBackSeveralTurns)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::wrapAngle(Maths::kPi<double> * 1.5), -Maths::kHalfPi<double>));
    EXPECT_EQ(Maths::wrapAngle(Maths::kTau<double>), 0.0);
    EXPECT_EQ(Maths::wrapAngle(-Maths::kTau<double>), 0.0);
    EXPECT_EQ(Maths::wrapAngle(7.0), 7.0 - Maths::kTau<double>);
    EXPECT_EQ(Maths::wrapAngle(-7.0), Maths::kTau<double> - 7.0);
    EXPECT_TRUE(Maths::approxEqual(Maths::wrapAngle(Maths::kHalfPi<double> + (10 * Maths::kTau<double>)), Maths::kHalfPi<double>));
    EXPECT_TRUE(Maths::approxEqual(Maths::wrapAngle(-Maths::kHalfPi<double> - (10 * Maths::kTau<double>)), -Maths::kHalfPi<double>));
    EXPECT_TRUE(isInHalfTurn(Maths::wrapAngle(1e300)));
    EXPECT_TRUE(isInHalfTurn(Maths::wrapAngle(-1e300)));
}

// ── wrapDegrees() ───────────────────────────────────────────────────────────────────────────────

TEST(MathsAngleTests, WrapDegreesRangeIsHalfOpen)
{
    EXPECT_EQ(Maths::wrapDegrees(540.0), -180.0);
    EXPECT_EQ(Maths::wrapDegrees(360.0), 0.0);
    EXPECT_EQ(Maths::wrapDegrees(180.0), -180.0);
    EXPECT_EQ(Maths::wrapDegrees(-180.0), -180.0);
    EXPECT_EQ(Maths::wrapDegrees(179.5), 179.5);
}

TEST(MathsAngleTests, WrapDegreesBringsBackSeveralTurns)
{
    EXPECT_EQ(Maths::wrapDegrees(-190.0), 170.0);
    EXPECT_EQ(Maths::wrapDegrees(720.5), 0.5);
    EXPECT_EQ(Maths::wrapDegrees(-540.0), -180.0);
    EXPECT_EQ(Maths::wrapDegrees(-721.0), -1.0);
    EXPECT_EQ(Maths::wrapDegrees(3600.0 + 45.0), 45.0);
    const double huge = Maths::wrapDegrees(1e300);
    EXPECT_GE(huge, -180.0);
    EXPECT_LT(huge, 180.0);
}

// ── angleDifference() ───────────────────────────────────────────────────────────────────────────

TEST(MathsAngleTests, AngleDifferenceTakesTheShortestTurn)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::angleDifference(Maths::toRadians(350.0), Maths::toRadians(10.0)), Maths::toRadians(20.0)));
    EXPECT_TRUE(Maths::approxEqual(Maths::angleDifference(Maths::toRadians(10.0), Maths::toRadians(350.0)), Maths::toRadians(-20.0)));
    EXPECT_TRUE(Maths::approxEqual(Maths::angleDifference(Maths::toRadians(-170.0), Maths::toRadians(170.0)), Maths::toRadians(-20.0)));
    EXPECT_TRUE(Maths::approxEqual(Maths::angleDifference(0.0, Maths::kHalfPi<double>), Maths::kHalfPi<double>));
}

TEST(MathsAngleTests, AngleDifferenceIgnoresWholeTurns)
{
    EXPECT_EQ(Maths::angleDifference(1.0, 1.0), 0.0);
    EXPECT_TRUE(Maths::approxEqual(Maths::angleDifference(0.0, (3 * Maths::kTau<double>) + 0.5), 0.5));
    EXPECT_TRUE(Maths::approxEqual(Maths::angleDifference(5 * Maths::kTau<double>, -0.5), -0.5));
}

TEST(MathsAngleTests, AngleDifferenceOfAHalfTurnIsMinusPi)
{
    EXPECT_EQ(Maths::angleDifference(0.0, Maths::kPi<double>), -Maths::kPi<double>);
    EXPECT_EQ(Maths::angleDifference(Maths::kPi<double>, 0.0), -Maths::kPi<double>);
}

// ── Special values and range ends, in every type ────────────────────────────────────────────────

TYPED_TEST_SUITE(MathsAngleTests, FloatingPointTypes);

TYPED_TEST(MathsAngleTests, RangeEndsInEveryType)
{
    using T = TypeParam;
    EXPECT_EQ(Maths::wrapAngle(Maths::kPi<T>), -Maths::kPi<T>);
    EXPECT_EQ(Maths::wrapAngle(-Maths::kPi<T>), -Maths::kPi<T>);
    EXPECT_EQ(Maths::wrapAngle(Maths::kTau<T>), T{0});
    EXPECT_EQ(Maths::wrapDegrees(T{540}), T{-180});
    EXPECT_EQ(Maths::wrapDegrees(T{360}), T{0});
    EXPECT_EQ(Maths::angleDifference(T{0}, Maths::kPi<T>), -Maths::kPi<T>);
}

TYPED_TEST(MathsAngleTests, NaNOrInfinityGivesNaN)
{
    using T = TypeParam;
    EXPECT_TRUE(std::isnan(Maths::wrapAngle(kNaN<T>)));
    EXPECT_TRUE(std::isnan(Maths::wrapAngle(kInfinity<T>)));
    EXPECT_TRUE(std::isnan(Maths::wrapDegrees(-kInfinity<T>)));
    EXPECT_TRUE(std::isnan(Maths::wrapDegrees(kNaN<T>)));
    EXPECT_TRUE(std::isnan(Maths::angleDifference(T{0}, kNaN<T>)));
    EXPECT_TRUE(std::isnan(Maths::angleDifference(kInfinity<T>, T{0})));
    EXPECT_TRUE(std::isnan(Maths::angleDifference(kInfinity<T>, kInfinity<T>)));
}
