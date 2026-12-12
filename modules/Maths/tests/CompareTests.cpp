#include <NVLib/Maths/Compare.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace Maths = NVLib::Maths;

namespace {

    constexpr double kTiny = 1e-12;          // far below the default tolerance of double
    constexpr double kSmall = 1e-3;          // far above it
    constexpr double kBillion = 1e9;         // where the tolerance becomes relative
    constexpr float kTinyFloat = 1e-7F;      // below the default tolerance of float, above the one of double
    constexpr double kTolerance = 0.01;      // a custom tolerance
    constexpr double kWithinTolerance = 1.005;
    constexpr double kBeyondTolerance = 1.02;

    // 0.1 + 0.2 is not 0.3 in binary floating point.
    constexpr double kOneTenth = 0.1;
    constexpr double kTwoTenths = 0.2;
    constexpr double kThreeTenths = 0.3;

    // The default tolerances that the issue specifies.
    constexpr float kFloatTolerance = 1e-5F;
    constexpr double kDoubleTolerance = 1e-9;
    constexpr long double kLongDoubleTolerance = 1e-9L;

    template <typename T>
    constexpr T kNaN = std::numeric_limits<T>::quiet_NaN();
    template <typename T>
    constexpr T kInfinity = std::numeric_limits<T>::infinity();
    template <typename T>
    constexpr T kMax = std::numeric_limits<T>::max();

    /// Whether approxEqual() accepts an `A` and a `B`: only two arguments of the same floating-point type.
    template <typename A, typename B>
    concept CanCompare = requires(A a, B b) { Maths::approxEqual(a, b); };

    /// The same edge cases in every floating-point type.
    template <typename T>
    class MathsCompareTests : public testing::Test {};

    using FloatingPointTypes = testing::Types<float, double, long double>;

}

// ── Compile time ────────────────────────────────────────────────────────────────────────────────

static_assert(Maths::approxEqual(1.0, 1.0 + kTiny));
static_assert(Maths::approxEqual(kOneTenth + kTwoTenths, kThreeTenths) && kOneTenth + kTwoTenths != kThreeTenths);
static_assert(!Maths::approxEqual(1.0, 1.0 + kSmall));
static_assert(Maths::isApproxZero(kTiny) && !Maths::isApproxZero(kSmall));
static_assert(!Maths::approxEqual(kNaN<double>, kNaN<double>) && !Maths::isApproxZero(kNaN<double>));

static_assert(Maths::kDefaultTolerance<float> == kFloatTolerance);
static_assert(Maths::kDefaultTolerance<double> == kDoubleTolerance);
static_assert(Maths::kDefaultTolerance<long double> == kLongDoubleTolerance);

// Two arguments of the same floating-point type, nothing else.
static_assert(CanCompare<float, float> && CanCompare<double, double> && CanCompare<long double, long double>);
static_assert(!CanCompare<float, double> && !CanCompare<double, long double> && !CanCompare<int, int> && !CanCompare<double, int>);

// ── approxEqual() ───────────────────────────────────────────────────────────────────────────────

TEST(MathsCompareTests, RoundingErrorsAreEqual)
{
    EXPECT_TRUE(Maths::approxEqual(0.1 + 0.2, 0.3));
    EXPECT_TRUE(Maths::approxEqual(1.0, 1.0 + kTiny));
    EXPECT_TRUE(Maths::approxEqual(0.1F + 0.2F, 0.3F));
}

TEST(MathsCompareTests, RealDifferencesAreNotEqual)
{
    EXPECT_FALSE(Maths::approxEqual(1.0, 1.001));
    EXPECT_FALSE(Maths::approxEqual(1.0, -1.0));
    EXPECT_FALSE(Maths::approxEqual(0.0, kSmall));
}

TEST(MathsCompareTests, ToleranceIsRelativeForLargeValues)
{
    EXPECT_TRUE(Maths::approxEqual(kBillion, kBillion + 1));
    EXPECT_TRUE(Maths::approxEqual(-kBillion, -kBillion - 1));
    EXPECT_FALSE(Maths::approxEqual(kBillion, kBillion + (kBillion * kSmall)));
}

TEST(MathsCompareTests, ToleranceIsAbsoluteNearZero)
{
    EXPECT_TRUE(Maths::approxEqual(0.0, kTiny));
    EXPECT_TRUE(Maths::approxEqual(kTiny, -kTiny));
    EXPECT_TRUE(Maths::approxEqual(std::numeric_limits<double>::denorm_min(), 0.0));
}

TEST(MathsCompareTests, IsSymmetric)
{
    EXPECT_EQ(Maths::approxEqual(kBillion, kBillion + 1), Maths::approxEqual(kBillion + 1, kBillion));
    EXPECT_EQ(Maths::approxEqual(1.0, 1.001), Maths::approxEqual(1.001, 1.0));
}

TEST(MathsCompareTests, CustomTolerance)
{
    EXPECT_TRUE(Maths::approxEqual(1.0, kWithinTolerance, kTolerance));
    EXPECT_FALSE(Maths::approxEqual(1.0, kBeyondTolerance, kTolerance));
}

TEST(MathsCompareTests, FloatHasALargerDefaultTolerance)
{
    EXPECT_TRUE(Maths::approxEqual(1.0F, 1.0F + kTinyFloat));
    EXPECT_FALSE(Maths::approxEqual(1.0, 1.0 + double{kTinyFloat}));
}

TEST(MathsCompareTests, ZeroToleranceIsExactEquality)
{
    EXPECT_TRUE(Maths::approxEqual(0.3, 0.3, 0.0));
    EXPECT_FALSE(Maths::approxEqual(0.1 + 0.2, 0.3, 0.0));
    EXPECT_TRUE(Maths::isApproxZero(0.0, 0.0));
    EXPECT_FALSE(Maths::isApproxZero(kTiny, 0.0));
}

TEST(MathsCompareTests, NegativeToleranceIsAProgrammingError)
{
    EXPECT_DEBUG_DEATH(static_cast<void>(Maths::approxEqual(1.0, 1.0, -kTolerance)), "tolerance must not be negative");
    EXPECT_DEBUG_DEATH(static_cast<void>(Maths::isApproxZero(0.0, -kTolerance)), "tolerance must not be negative");
}

// ── isApproxZero() ──────────────────────────────────────────────────────────────────────────────

TEST(MathsCompareTests, IsApproxZeroIsAbsolute)
{
    EXPECT_TRUE(Maths::isApproxZero(kTiny));
    EXPECT_TRUE(Maths::isApproxZero(-kTiny));
    EXPECT_FALSE(Maths::isApproxZero(kSmall));
    EXPECT_TRUE(Maths::isApproxZero(kSmall, kTolerance));
    EXPECT_TRUE(Maths::isApproxZero(kTinyFloat));
}

// ── Special values, in every type ───────────────────────────────────────────────────────────────

TYPED_TEST_SUITE(MathsCompareTests, FloatingPointTypes);

TYPED_TEST(MathsCompareTests, EqualValuesAreAlwaysApproxEqual)
{
    using T = TypeParam;
    EXPECT_TRUE(Maths::approxEqual(T{0}, -T{0}));
    EXPECT_TRUE(Maths::approxEqual(kInfinity<T>, kInfinity<T>));
    EXPECT_TRUE(Maths::approxEqual(-kInfinity<T>, -kInfinity<T>));
    EXPECT_TRUE(Maths::approxEqual(kMax<T>, kMax<T>, T{0}));
    EXPECT_TRUE(Maths::isApproxZero(-T{0}));
}

TYPED_TEST(MathsCompareTests, NaNIsNeverApproxEqual)
{
    using T = TypeParam;
    EXPECT_FALSE(Maths::approxEqual(kNaN<T>, kNaN<T>));
    EXPECT_FALSE(Maths::approxEqual(kNaN<T>, T{0}));
    EXPECT_FALSE(Maths::approxEqual(T{0}, kNaN<T>));
    EXPECT_FALSE(Maths::approxEqual(kNaN<T>, kInfinity<T>));
    EXPECT_FALSE(Maths::isApproxZero(kNaN<T>));
}

TYPED_TEST(MathsCompareTests, InfinityIsOnlyApproxEqualToItself)
{
    using T = TypeParam;
    EXPECT_FALSE(Maths::approxEqual(kInfinity<T>, T{1}));
    EXPECT_FALSE(Maths::approxEqual(T{1}, kInfinity<T>));
    EXPECT_FALSE(Maths::approxEqual(kInfinity<T>, kMax<T>));
    EXPECT_FALSE(Maths::approxEqual(kInfinity<T>, -kInfinity<T>));
    EXPECT_FALSE(Maths::isApproxZero(kInfinity<T>));
}

TYPED_TEST(MathsCompareTests, OppositeExtremesDoNotOverflowIntoEquality)
{
    using T = TypeParam;
    EXPECT_FALSE(Maths::approxEqual(kMax<T>, -kMax<T>));   // the difference overflows to infinity
    EXPECT_FALSE(Maths::approxEqual(std::numeric_limits<T>::lowest(), kMax<T>));
}
