#include <NVLib/Maths/Constants.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <limits>
#include <numbers>

namespace Maths = NVLib::Maths;

namespace {

    /// Whether `kPi<T>` names a constant: false for a type that is not floating-point.
    template <typename T>
    concept HasPi = requires { Maths::kPi<T>; };

    // The degree factors with more digits than any type holds: the compiler rounds each literal correctly to its type.
    constexpr float kRadiansPerDegreeFloat = 0.017453292519943295769236907684886127134F;
    constexpr double kRadiansPerDegreeDouble = 0.017453292519943295769236907684886127134;
    constexpr long double kRadiansPerDegreeLongDouble = 0.017453292519943295769236907684886127134L;
    constexpr float kDegreesPerRadianFloat = 57.295779513082320876798154814105170332F;
    constexpr double kDegreesPerRadianDouble = 57.295779513082320876798154814105170332;
    constexpr long double kDegreesPerRadianLongDouble = 57.295779513082320876798154814105170332L;

    constexpr int kHalfTurnDegrees = 180;
    constexpr int kDecimalBase = 10;

    /// Every constant of `T`, checked at compile time: a failure names the constant, and its instantiation the type.
    template <std::floating_point T>
    consteval bool checkConstants()
    {
        static_assert(std::same_as<decltype(Maths::kPi<T>), const T>);

        // The values of <numbers>.
        static_assert(Maths::kPi<T> == std::numbers::pi_v<T>);
        static_assert(Maths::kInvPi<T> == std::numbers::inv_pi_v<T>);
        static_assert(Maths::kE<T> == std::numbers::e_v<T>);
        static_assert(Maths::kSqrt2<T> == std::numbers::sqrt2_v<T>);
        static_assert(Maths::kSqrt3<T> == std::numbers::sqrt3_v<T>);
        static_assert(Maths::kLn2<T> == std::numbers::ln2_v<T>);
        static_assert(Maths::kLn10<T> == std::numbers::ln10_v<T>);
        static_assert(Maths::kGoldenRatio<T> == std::numbers::phi_v<T>);

        // A power of 2 times π: exact.
        static_assert(Maths::kTau<T> == std::numbers::pi_v<T> * 2);
        static_assert(Maths::kHalfPi<T> == std::numbers::pi_v<T> / 2);
        static_assert(Maths::kQuarterPi<T> == std::numbers::pi_v<T> / 4);
        return true;
    }

    /// Whether `actual` is within a few units in the last place of `expected`: the math library may round differently.
    template <std::floating_point T>
    bool isClose(T actual, T expected)
    {
        constexpr T kUlps = 4;
        return std::abs(actual - expected) <= kUlps * std::numeric_limits<T>::epsilon() * std::max(T{1}, std::abs(expected));
    }

}

// ── Compile time ────────────────────────────────────────────────────────────────────────────────

static_assert(Maths::kTau<double> == 2 * std::numbers::pi);
static_assert(Maths::kHalfPi<float> == std::numbers::pi_v<float> / 2);

static_assert(checkConstants<float>());
static_assert(checkConstants<double>());
static_assert(checkConstants<long double>());

// Correctly rounded, in every type.
static_assert(Maths::kRadiansPerDegree<float> == kRadiansPerDegreeFloat);
static_assert(Maths::kRadiansPerDegree<double> == kRadiansPerDegreeDouble);
static_assert(Maths::kRadiansPerDegree<long double> == kRadiansPerDegreeLongDouble);
static_assert(Maths::kDegreesPerRadian<float> == kDegreesPerRadianFloat);
static_assert(Maths::kDegreesPerRadian<double> == kDegreesPerRadianDouble);
static_assert(Maths::kDegreesPerRadian<long double> == kDegreesPerRadianLongDouble);

// Floating-point types only.
static_assert(HasPi<float> && HasPi<double> && HasPi<long double>);
static_assert(!HasPi<int> && !HasPi<bool> && !HasPi<char>);

// ── Run time, for float, double and long double ─────────────────────────────────────────────────

template <typename T>
class MathsConstantsTests : public testing::Test {};

using FloatingPointTypes = testing::Types<float, double, long double>;
TYPED_TEST_SUITE(MathsConstantsTests, FloatingPointTypes);

TYPED_TEST(MathsConstantsTests, RootsEqualTheCorrectlyRoundedSquareRoot)
{
    using T = TypeParam;
    EXPECT_EQ(Maths::kSqrt2<T>, std::sqrt(T{2}));   // IEEE 754 rounds sqrt() correctly
    EXPECT_EQ(Maths::kSqrt3<T>, std::sqrt(T{3}));
}

TYPED_TEST(MathsConstantsTests, AgreeWithTheMathLibrary)
{
    using T = TypeParam;
    EXPECT_PRED2(isClose<T>, Maths::kPi<T>, std::acos(T{-1}));
    EXPECT_PRED2(isClose<T>, Maths::kInvPi<T>, T{1} / std::acos(T{-1}));
    EXPECT_PRED2(isClose<T>, Maths::kE<T>, std::exp(T{1}));
    EXPECT_PRED2(isClose<T>, Maths::kLn2<T>, std::log(T{2}));
    EXPECT_PRED2(isClose<T>, Maths::kLn10<T>, std::log(T{kDecimalBase}));
}

TYPED_TEST(MathsConstantsTests, GoldenRatioSquaredIsItselfPlusOne)
{
    using T = TypeParam;
    EXPECT_PRED2(isClose<T>, Maths::kGoldenRatio<T> * Maths::kGoldenRatio<T>, Maths::kGoldenRatio<T> + 1);
}

TYPED_TEST(MathsConstantsTests, AnglesAgreeWithTrigonometry)
{
    using T = TypeParam;
    EXPECT_PRED2(isClose<T>, std::sin(Maths::kHalfPi<T>), T{1});
    EXPECT_PRED2(isClose<T>, std::cos(Maths::kPi<T>), T{-1});
    EXPECT_PRED2(isClose<T>, std::cos(Maths::kTau<T>), T{1});
    EXPECT_PRED2(isClose<T>, std::tan(Maths::kQuarterPi<T>), T{1});
}

TYPED_TEST(MathsConstantsTests, DegreeFactorsConvertBothWays)
{
    using T = TypeParam;
    EXPECT_PRED2(isClose<T>, kHalfTurnDegrees * Maths::kRadiansPerDegree<T>, Maths::kPi<T>);
    EXPECT_PRED2(isClose<T>, Maths::kPi<T> * Maths::kDegreesPerRadian<T>, T{kHalfTurnDegrees});
    EXPECT_PRED2(isClose<T>, Maths::kRadiansPerDegree<T> * Maths::kDegreesPerRadian<T>, T{1});
}
