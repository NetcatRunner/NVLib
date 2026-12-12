#include <NVLib/Maths/Scalar.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>

namespace Maths = NVLib::Maths;

namespace {

    constexpr int kOdd = 7;
    constexpr int kModulus = 5;

    constexpr double kHalf = 0.5;
    constexpr double kQuarter = 0.25;
    constexpr double kRangeStart = 10.0;
    constexpr double kRangeEnd = 20.0;
    constexpr double kRangeMiddle = 15.0;
    constexpr double kPercent = 100.0;
    constexpr double kTenth = 0.1;

    // The death tests need assert(): without it, the call they make is undefined behaviour (a division by zero).
#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif

    template <typename T>
    constexpr T kNaN = std::numeric_limits<T>::quiet_NaN();
    template <typename T>
    constexpr T kInfinity = std::numeric_limits<T>::infinity();

    /// The limits of a signed integer type, at compile time: a failure names the check, and its instantiation the type.
    template <std::signed_integral T>
    consteval bool checkSignedLimits()
    {
        constexpr T kMin = std::numeric_limits<T>::min();
        constexpr T kMax = std::numeric_limits<T>::max();

        static_assert(Maths::sign(kMin) == T{-1} && Maths::sign(kMax) == T{1} && Maths::sign(T{0}) == T{0});

        static_assert(Maths::ceilDiv(kMax, T{1}) == kMax && Maths::floorDiv(kMin, T{1}) == kMin);
        static_assert(Maths::floorDiv(kMax, T{-1}) == -kMax && Maths::ceilDiv(kMax, T{-1}) == -kMax);
        static_assert(Maths::ceilDiv(kMax, T{2}) == (kMax / 2) + 1 && Maths::floorDiv(kMax, T{2}) == kMax / 2);
        static_assert(Maths::ceilDiv(kMin, T{2}) == kMin / 2 && Maths::floorDiv(kMin, T{2}) == kMin / 2);
        static_assert(Maths::ceilDiv(kMin, kMax) == -1 && Maths::floorDiv(kMin, kMax) == -2);   // min = -max - 1
        static_assert(Maths::ceilDiv(kMin, kMin) == 1 && Maths::floorDiv(T{-1}, kMax) == -1 && Maths::ceilDiv(T{-1}, kMax) == 0);

        static_assert(Maths::wrap(kMin, kMax) == kMax - 1 && Maths::wrap(kMax, kMax) == 0);
        static_assert(Maths::wrap(T{-1}, kMax) == kMax - 1 && Maths::wrap(kMin, T{1}) == 0);
        return true;
    }

    /// The limits of an unsigned integer type, at compile time.
    template <std::unsigned_integral T>
    consteval bool checkUnsignedLimits()
    {
        constexpr T kMax = std::numeric_limits<T>::max();

        static_assert(Maths::sign(kMax) == T{1} && Maths::sign(T{0}) == T{0});

        static_assert(Maths::ceilDiv(kMax, T{2}) == (kMax / 2) + 1 && Maths::floorDiv(kMax, T{2}) == kMax / 2);
        static_assert(Maths::ceilDiv(kMax, kMax) == 1 && Maths::ceilDiv(T{1}, kMax) == 1 && Maths::ceilDiv(T{0}, kMax) == 0);
        static_assert(Maths::floorDiv(T{1}, kMax) == 0 && Maths::floorDiv(kMax, T{1}) == kMax);

        static_assert(Maths::wrap(kMax, T{2}) == 1 && Maths::wrap(kMax, kMax) == 0 && Maths::wrap(T{0}, kMax) == 0);
        return true;
    }

    /// Whether `wrap(value, modulus)` is in `[0, modulus)`.
    template <std::floating_point T>
    bool isWrapped(T value, T modulus)
    {
        const T result = Maths::wrap(value, modulus);
        return result >= T{0} && result < modulus;
    }

}

// ── Compile time ────────────────────────────────────────────────────────────────────────────────

static_assert(Maths::ceilDiv(-kOdd, 2) == -3 && Maths::wrap(-1, kModulus) == 4);
static_assert(Maths::ceilDiv(kOdd, 2) == 4 && Maths::floorDiv(-kOdd, 2) == -4 && Maths::floorDiv(kOdd, -2) == -4);
static_assert(Maths::wrap(kOdd, kModulus) == 2 && Maths::wrap(-kModulus, kModulus) == 0);
static_assert(Maths::sign(-kHalf) == -1.0 && Maths::sign(0.0) == 0.0 && Maths::sign(kHalf) == 1.0 && Maths::sign(-kOdd) == -1);
static_assert(Maths::inverseLerp(kRangeStart, kRangeEnd, kRangeMiddle) == kHalf && Maths::inverseLerp(kRangeStart, kRangeStart, kRangeMiddle) == 0.0);
static_assert(Maths::remap(kRangeMiddle, {.min = kRangeStart, .max = kRangeEnd}, {.min = 0.0, .max = kPercent}) == kPercent / 2);
static_assert(Maths::smoothStep(0.0, 1.0, kHalf) == kHalf && Maths::smoothStep(0.0, 1.0, -1.0) == 0.0);

static_assert(checkSignedLimits<std::int8_t>() && checkSignedLimits<std::int16_t>());
static_assert(checkSignedLimits<std::int32_t>() && checkSignedLimits<std::int64_t>());
static_assert(checkUnsignedLimits<std::uint8_t>() && checkUnsignedLimits<std::uint16_t>());
static_assert(checkUnsignedLimits<std::uint32_t>() && checkUnsignedLimits<std::uint64_t>());

// The type of the arguments is the type of the result.
static_assert(std::same_as<decltype(Maths::sign(1.0F)), float> && std::same_as<decltype(Maths::ceilDiv(std::int8_t{1}, std::int8_t{1})), std::int8_t>);
static_assert(std::same_as<decltype(Maths::Interval{.min = 0, .max = 1}), Maths::Interval<int>>);

// ── sign() ──────────────────────────────────────────────────────────────────────────────────────

TEST(MathsScalarTests, SignOfNumbers)
{
    EXPECT_EQ(Maths::sign(-3.5), -1.0);
    EXPECT_EQ(Maths::sign(2.5F), 1.0F);
    EXPECT_EQ(Maths::sign(-42), -1);
    EXPECT_EQ(Maths::sign(42U), 1U);
    EXPECT_EQ(Maths::sign(std::numeric_limits<double>::denorm_min()), 1.0);
}

TEST(MathsScalarTests, SignOfZerosIsZero)
{
    EXPECT_EQ(Maths::sign(0), 0);
    EXPECT_EQ(Maths::sign(0U), 0U);
    EXPECT_EQ(Maths::sign(0.0), 0.0);
    EXPECT_EQ(Maths::sign(-0.0), 0.0);
}

TEST(MathsScalarTests, SignOfSpecialValues)
{
    EXPECT_TRUE(std::isnan(Maths::sign(kNaN<double>)));
    EXPECT_EQ(Maths::sign(kInfinity<double>), 1.0);
    EXPECT_EQ(Maths::sign(-kInfinity<double>), -1.0);
}

// ── ceilDiv() and floorDiv() ────────────────────────────────────────────────────────────────────

TEST(MathsScalarTests, CeilDivRoundsUp)
{
    EXPECT_EQ(Maths::ceilDiv(7, 2), 4);
    EXPECT_EQ(Maths::ceilDiv(-7, 2), -3);
    EXPECT_EQ(Maths::ceilDiv(7, -2), -3);
    EXPECT_EQ(Maths::ceilDiv(-7, -2), 4);
    EXPECT_EQ(Maths::ceilDiv(6, 2), 3);
    EXPECT_EQ(Maths::ceilDiv(0, 5), 0);
    EXPECT_EQ(Maths::ceilDiv(7U, 2U), 4U);
}

TEST(MathsScalarTests, FloorDivRoundsDown)
{
    EXPECT_EQ(Maths::floorDiv(7, 2), 3);
    EXPECT_EQ(Maths::floorDiv(-7, 2), -4);
    EXPECT_EQ(Maths::floorDiv(7, -2), -4);
    EXPECT_EQ(Maths::floorDiv(-7, -2), 3);
    EXPECT_EQ(Maths::floorDiv(-6, 2), -3);
    EXPECT_EQ(Maths::floorDiv(0, -5), 0);
    EXPECT_EQ(Maths::floorDiv(7U, 2U), 3U);
}

TEST(MathsScalarTests, DivisionErrorsAreProgrammingErrors)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(static_cast<void>(Maths::ceilDiv(1, 0)), "division by zero");
    EXPECT_DEATH(static_cast<void>(Maths::floorDiv(1U, 0U)), "division by zero");
    EXPECT_DEATH(static_cast<void>(Maths::ceilDiv(std::numeric_limits<int>::min(), -1)), "overflows");
    EXPECT_DEATH(static_cast<void>(Maths::floorDiv(std::numeric_limits<std::int64_t>::min(), std::int64_t{-1})), "overflows");
}

// ── wrap() ──────────────────────────────────────────────────────────────────────────────────────

TEST(MathsScalarTests, WrapIntegersIsTheEuclideanModulo)
{
    EXPECT_EQ(Maths::wrap(-1, 5), 4);
    EXPECT_EQ(Maths::wrap(7, 5), 2);
    EXPECT_EQ(Maths::wrap(-7, 5), 3);
    EXPECT_EQ(Maths::wrap(5, 5), 0);
    EXPECT_EQ(Maths::wrap(-5, 5), 0);
    EXPECT_EQ(Maths::wrap(0, 5), 0);
    EXPECT_EQ(Maths::wrap(12U, 5U), 2U);
}

TEST(MathsScalarTests, WrapFloatingPointIsTheEuclideanModulo)
{
    EXPECT_EQ(Maths::wrap(-0.5, 1.0), 0.5);
    EXPECT_EQ(Maths::wrap(7.5, 5.0), 2.5);
    EXPECT_EQ(Maths::wrap(-7.5, 5.0), 2.5);
    EXPECT_EQ(Maths::wrap(-1.0, 1.0), 0.0);
    EXPECT_EQ(Maths::wrap(0.25F, 1.0F), 0.25F);
    EXPECT_EQ(Maths::wrap(-0.25L, 1.0L), 0.75L);
}

TEST(MathsScalarTests, WrapFloatingPointNeverReturnsTheModulus)
{
    EXPECT_EQ(Maths::wrap(-1e-20, 1.0), 0.0);   // -1e-20 + 1.0 rounds to 1.0
    EXPECT_EQ(Maths::wrap(-1e-10F, 1.0F), 0.0F);
    EXPECT_TRUE(isWrapped(-std::numeric_limits<double>::denorm_min(), 1.0));
    EXPECT_TRUE(isWrapped(1e300, 7.0));
    EXPECT_TRUE(isWrapped(-1e300, 7.0));
    EXPECT_TRUE(isWrapped(-std::numeric_limits<float>::max(), 3.0F));
}

TEST(MathsScalarTests, WrapOfNaNOrInfinityIsNaN)
{
    EXPECT_TRUE(std::isnan(Maths::wrap(kNaN<double>, 1.0)));
    EXPECT_TRUE(std::isnan(Maths::wrap(kInfinity<double>, 1.0)));
    EXPECT_TRUE(std::isnan(Maths::wrap(-kInfinity<float>, 1.0F)));
}

TEST(MathsScalarTests, NonPositiveModulusIsAProgrammingError)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(static_cast<void>(Maths::wrap(1, 0)), "modulus must be positive");
    EXPECT_DEATH(static_cast<void>(Maths::wrap(1, -5)), "modulus must be positive");
    EXPECT_DEATH(static_cast<void>(Maths::wrap(1.0, 0.0)), "modulus must be positive");
    EXPECT_DEATH(static_cast<void>(Maths::wrap(1.0, -1.0)), "modulus must be positive");
}

// ── inverseLerp() ───────────────────────────────────────────────────────────────────────────────

TEST(MathsScalarTests, InverseLerpGivesThePositionInTheRange)
{
    EXPECT_EQ(Maths::inverseLerp(10.0, 20.0, 15.0), 0.5);
    EXPECT_EQ(Maths::inverseLerp(10.0, 20.0, 10.0), 0.0);
    EXPECT_EQ(Maths::inverseLerp(10.0, 20.0, 20.0), 1.0);
    EXPECT_EQ(Maths::inverseLerp(20.0, 10.0, 15.0), 0.5);   // reversed
}

TEST(MathsScalarTests, InverseLerpExtrapolates)
{
    EXPECT_EQ(Maths::inverseLerp(10.0, 20.0, 30.0), 2.0);
    EXPECT_EQ(Maths::inverseLerp(10.0, 20.0, 5.0), -0.5);
}

TEST(MathsScalarTests, InverseLerpOfAnEmptyRangeIsZero)
{
    EXPECT_EQ(Maths::inverseLerp(10.0, 10.0, 15.0), 0.0);
    EXPECT_EQ(Maths::inverseLerp(10.0, 10.0, 10.0), 0.0);
    EXPECT_TRUE(std::isnan(Maths::inverseLerp(10.0, 20.0, kNaN<double>)));
}

// ── remap() ─────────────────────────────────────────────────────────────────────────────────────

TEST(MathsScalarTests, RemapMapsBetweenRanges)
{
    EXPECT_EQ(Maths::remap(5.0, {0.0, 10.0}, {0.0, 100.0}), 50.0);
    EXPECT_EQ(Maths::remap(2.0, {0.0, 10.0}, {100.0, 0.0}), 80.0);   // reversed
    EXPECT_EQ(Maths::remap(0.5F, {0.0F, 1.0F}, {-1.0F, 1.0F}), 0.0F);
}

TEST(MathsScalarTests, RemapMapsTheEndsExactly)
{
    EXPECT_EQ(Maths::remap(3.0, {0.0, 3.0}, {0.0, kTenth}), kTenth);
    EXPECT_EQ(Maths::remap(0.7, {kTenth, 0.7}, {-3.0, 0.3}), 0.3);
    EXPECT_EQ(Maths::remap(kTenth, {kTenth, 0.7}, {-3.0, 0.3}), -3.0);
}

TEST(MathsScalarTests, RemapExtrapolates)
{
    EXPECT_EQ(Maths::remap(20.0, {0.0, 10.0}, {0.0, 100.0}), 200.0);
    EXPECT_EQ(Maths::remap(-5.0, {0.0, 10.0}, {0.0, 100.0}), -50.0);
}

TEST(MathsScalarTests, RemapOfAnEmptyRangeIsTheStartOfTheTarget)
{
    EXPECT_EQ(Maths::remap(7.0, {5.0, 5.0}, {1.0, 2.0}), 1.0);
    EXPECT_TRUE(std::isnan(Maths::remap(kNaN<double>, {0.0, 1.0}, {0.0, 1.0})));
}

// ── smoothStep() ────────────────────────────────────────────────────────────────────────────────

TEST(MathsScalarTests, SmoothStepIsSmoothBetweenTheEdges)
{
    EXPECT_EQ(Maths::smoothStep(0.0, 1.0, 0.5), 0.5);
    EXPECT_EQ(Maths::smoothStep(0.0, 1.0, kQuarter), 0.15625);   // 3t² - 2t³
    EXPECT_EQ(Maths::smoothStep(10.0, 20.0, 15.0), 0.5);
}

TEST(MathsScalarTests, SmoothStepIsClampedOutsideTheEdges)
{
    EXPECT_EQ(Maths::smoothStep(0.0, 1.0, 0.0), 0.0);
    EXPECT_EQ(Maths::smoothStep(0.0, 1.0, -5.0), 0.0);
    EXPECT_EQ(Maths::smoothStep(0.0, 1.0, 1.0), 1.0);
    EXPECT_EQ(Maths::smoothStep(0.0, 1.0, 5.0), 1.0);
    EXPECT_EQ(Maths::smoothStep(0.0, 1.0, kInfinity<double>), 1.0);
}

TEST(MathsScalarTests, SmoothStepWithEqualEdgesIsAStep)
{
    EXPECT_EQ(Maths::smoothStep(1.0, 1.0, 0.5), 0.0);
    EXPECT_EQ(Maths::smoothStep(1.0, 1.0, 1.0), 1.0);
    EXPECT_EQ(Maths::smoothStep(1.0, 1.0, 1.5), 1.0);
}

TEST(MathsScalarTests, SmoothStepWithReversedEdgesIsMirrored)
{
    EXPECT_EQ(Maths::smoothStep(1.0, 0.0, kQuarter), Maths::smoothStep(0.0, 1.0, 1.0 - kQuarter));
    EXPECT_EQ(Maths::smoothStep(1.0, 0.0, 2.0), 0.0);
    EXPECT_EQ(Maths::smoothStep(1.0, 0.0, -1.0), 1.0);
}

TEST(MathsScalarTests, SmoothStepOfNaNIsNaN)
{
    EXPECT_TRUE(std::isnan(Maths::smoothStep(0.0, 1.0, kNaN<double>)));
}
