#include <NVLib/Maths/Quaternion.hpp>

#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Constants.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Random.hpp>
#include <NVLib/Maths/Transform.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <ostream>
#include <type_traits>

namespace Maths = NVLib::Maths;

namespace NVLib::Maths {

    /// Prints a quaternion in a failed expectation, `{w, x, y, z}`, instead of its bytes; found by GoogleTest through ADL.
    template <std::floating_point T>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Quaternion<T>& q, std::ostream* out)
    {
        *out << '{' << q.w << ", " << q.x << ", " << q.y << ", " << q.z << '}';
    }

}

namespace {

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr double kPi = Maths::kPi<double>;
    constexpr double kHalfPi = Maths::kHalfPi<double>;
    constexpr double kSomeAngle = 0.7;
    constexpr double kOtherAngle = -1.9;
    constexpr double kHuge = 1e200;   // its square overflows a double
    constexpr double kTiny = 1e-200;   // its square underflows to 0
    constexpr std::uint64_t kSeed = 42;
    constexpr int kTrials = 100;
    constexpr double kTolerance = 1e-12;

    const Maths::Vector3d kX{1, 0, 0};
    const Maths::Vector3d kY{0, 1, 0};
    const Maths::Vector3d kZ{0, 0, 1};

    /// The rotation by `radians` around `axis`, which must not be zero.
    Maths::Quaterniond turn(const Maths::Vector3d& axis, double radians)
    {
        return Maths::fromAxisAngle(axis, radians).value_or(Maths::Quaterniond{kNaN, kNaN, kNaN, kNaN});
    }

    /// The angle of the rotation from `a` to `b`, unit quaternions, in [0, π].
    double angleBetween(const Maths::Quaterniond& a, const Maths::Quaterniond& b)
    {
        return 2 * std::acos(std::min(1.0, std::abs(Maths::dot(a, b))));
    }

    /// A random axis, never zero, and a random angle in [-π, π).
    struct AxisAngle {
        Maths::Vector3d axis;
        double radians = 0;
    };

    AxisAngle randomAxisAngle(Maths::Random& random)
    {
        Maths::Vector3d axis;
        while (Maths::lengthSquared(axis) == 0)
            axis = Maths::Vector3d{random.uniform(-1.0, 1.0), random.uniform(-1.0, 1.0), random.uniform(-1.0, 1.0)};
        return {.axis = axis, .radians = random.uniform(-kPi, kPi)};
    }

    /// The upper-left 3×3 block of `m`.
    Maths::Matrix3d block(const Maths::Matrix4d& m)
    {
        Maths::Matrix3d result;
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t col = 0; col < 3; ++col)
                result[row, col] = m[row, col];
        return result;
    }

    // ── Compile time ────────────────────────────────────────────────────────────────────────────────────────────────

    constexpr Maths::Quaterniond kI{0, 1, 0, 0};
    constexpr Maths::Quaterniond kJ{0, 0, 1, 0};
    constexpr Maths::Quaterniond kK{0, 0, 0, 1};

    // NOLINTBEGIN(readability-magic-numbers): the expected values of compile-time checks, literal as in EXPECT_EQ
    static_assert(Maths::Quaterniond{} == Maths::Quaterniond{1, 0, 0, 0});
    static_assert(kI * kI == Maths::Quaterniond{-1, 0, 0, 0} && kJ * kJ == -Maths::Quaterniond{} && kK * kK == -Maths::Quaterniond{});
    static_assert(kI * kJ == kK && kJ * kK == kI && kK * kI == kJ);   // ij = k, jk = i, ki = j
    static_assert(kJ * kI == -kK);                                     // not commutative
    static_assert(Maths::Quaterniond{} * kJ == kJ && kJ * Maths::Quaterniond{} == kJ);
    static_assert(Maths::conjugate(Maths::Quaterniond{1, 2, 3, 4}) == Maths::Quaterniond{1, -2, -3, -4});
    static_assert(Maths::lengthSquared(Maths::Quaterniond{1, 2, 3, 4}) == 30);
    static_assert(Maths::inverse(Maths::Quaterniond{2, 0, 0, 0}) == Maths::Quaterniond{0.5, 0, 0, 0});
    static_assert(!Maths::inverse(Maths::Quaterniond{0, 0, 0, 0}));
    static_assert(Maths::toMatrix(Maths::Quaterniond{}) == Maths::Matrix3d::identity());
    static_assert(Maths::rotation(Maths::Quaterniond{}) == Maths::Matrix4d::identity());
    static_assert(Maths::rotate(Maths::Quaterniond{}, Maths::Vector3d{1, 2, 3}) == Maths::Vector3d{1, 2, 3});
    static_assert(Maths::sameRotation(kI, -kI) && !Maths::approxEqual(kI, -kI));
    // NOLINTEND(readability-magic-numbers)

    // The layout: four components, trivially copyable, an aggregate.
    static_assert(sizeof(Maths::Quaterniond) == 4 * sizeof(double));
    static_assert(std::is_trivially_copyable_v<Maths::Quaternionf>);
    static_assert(std::is_aggregate_v<Maths::Quaterniond>);

    template <typename T>
    concept ValidQuaternion = requires { typename Maths::Quaternion<T>; };
    static_assert(ValidQuaternion<float> && ValidQuaternion<long double> && !ValidQuaternion<int>);

    template <typename A, typename B>
    concept Composable = requires(A a, B b) { a * b; };
    static_assert(Composable<Maths::Quaterniond, Maths::Quaterniond> && !Composable<Maths::Quaternionf, Maths::Quaterniond>);

}

// ── fromAxisAngle() ─────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsQuaternionTests, AQuarterTurnAroundZTurnsXIntoY)
{
    const std::optional<Maths::Quaterniond> quarter = Maths::fromAxisAngle(Maths::Vector3d{0, 0, 1}, kHalfPi);
    ASSERT_TRUE(quarter.has_value());
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(quarter.value_or(Maths::Quaterniond{}), Maths::Vector3d{1, 0, 0}), Maths::Vector3d{0, 1, 0}));
}

TEST(MathsQuaternionTests, FromAxisAngleFollowsTheRightHandRule)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(turn(kX, kHalfPi), kY), kZ));
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(turn(kY, kHalfPi), kZ), kX));
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(turn(kZ, -kHalfPi), kY), kX));
}

TEST(MathsQuaternionTests, FromAxisAngleIgnoresTheLengthOfTheAxis)
{
    EXPECT_TRUE(Maths::approxEqual(turn(kZ * 1000.0, kSomeAngle), turn(kZ, kSomeAngle)));
    EXPECT_TRUE(Maths::approxEqual(Maths::length(turn(Maths::Vector3d{1, 2, 3}, kSomeAngle)), 1.0));
    EXPECT_EQ(turn(kX, 0.0), Maths::Quaterniond{});
}

TEST(MathsQuaternionTests, FromAxisAngleWithoutAnAxisIsNullopt)
{
    EXPECT_EQ(Maths::fromAxisAngle(Maths::Vector3d{}, kSomeAngle), std::nullopt);
    EXPECT_EQ(Maths::fromAxisAngle(Maths::Vector3d{kNaN, 0, 1}, kSomeAngle), std::nullopt);
    EXPECT_EQ(Maths::fromAxisAngle(Maths::Vector3d{kInfinity, 0, 0}, kSomeAngle), std::nullopt);
}

// ── Composition and matrices ────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsQuaternionTests, CompositionAddsTheAnglesAroundOneAxis)
{
    EXPECT_TRUE(Maths::approxEqual(turn(kZ, kSomeAngle) * turn(kZ, kOtherAngle), turn(kZ, kSomeAngle + kOtherAngle)));
}

TEST(MathsQuaternionTests, CompositionAppliesTheRightOneFirst)
{
    // Turn around x, then around z: y → z → z.  Turn around z, then around x: y → -x → -x.
    const Maths::Quaterniond aroundX = turn(kX, kHalfPi);
    const Maths::Quaterniond aroundZ = turn(kZ, kHalfPi);
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(aroundZ * aroundX, kY), kZ));
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(aroundX * aroundZ, kY), -kX));
}

TEST(MathsQuaternionTests, ToMatrixMatchesTheAxisAngleRotation)
{
    Maths::Random random{kSeed};
    for (int trial = 0; trial < kTrials; ++trial) {
        const AxisAngle a = randomAxisAngle(random);
        const Maths::Matrix4d expected = Maths::rotation(a.axis, a.radians).value_or(Maths::Matrix4d{});
        const Maths::Quaterniond q = turn(a.axis, a.radians);
        ASSERT_TRUE(Maths::approxEqual(Maths::toMatrix(q), block(expected), kTolerance)) << trial;
        ASSERT_TRUE(Maths::approxEqual(Maths::rotation(q), expected, kTolerance)) << trial;
    }
}

TEST(MathsQuaternionTests, RotateMatchesTheMatrixAndComposes)
{
    Maths::Random random{kSeed};
    for (int trial = 0; trial < kTrials; ++trial) {
        const AxisAngle first = randomAxisAngle(random);
        const AxisAngle second = randomAxisAngle(random);
        const Maths::Quaterniond a = turn(first.axis, first.radians);
        const Maths::Quaterniond b = turn(second.axis, second.radians);
        const Maths::Vector3d v{random.uniform(-1.0, 1.0), random.uniform(-1.0, 1.0), random.uniform(-1.0, 1.0)};
        ASSERT_TRUE(Maths::approxEqual(Maths::rotate(a, v), Maths::toMatrix(a) * v, kTolerance)) << trial;
        ASSERT_TRUE(Maths::approxEqual(Maths::rotate(a * b, v), Maths::rotate(a, Maths::rotate(b, v)), kTolerance)) << trial;
        ASSERT_TRUE(Maths::approxEqual(Maths::toMatrix(a * b), Maths::toMatrix(a) * Maths::toMatrix(b), kTolerance)) << trial;
    }
}

TEST(MathsQuaternionTests, RotationComposesWithTheOtherTransforms)
{
    const Maths::Matrix4d pose = Maths::translation(Maths::Vector3d{10, 0, 0}) * Maths::rotation(turn(kZ, kHalfPi));
    EXPECT_TRUE(Maths::approxEqual(Maths::transformPoint(pose, kX).value_or(Maths::Vector3d{}), Maths::Vector3d{10, 1, 0}));
}

TEST(MathsQuaternionTests, ManyCompositionsStayARotationOnceNormalized)
{
    const Maths::Quaterniond step = turn(Maths::Vector3d{1, 2, 3}, kSomeAngle);
    Maths::Quaterniond q;
    constexpr int kSteps = 10000;
    for (int i = 0; i < kSteps; ++i)
        q = step * q;
    const Maths::Quaterniond unit = Maths::normalized(q).value_or(Maths::Quaterniond{});
    EXPECT_TRUE(Maths::approxEqual(Maths::length(unit), 1.0));
    EXPECT_TRUE(Maths::approxEqual(Maths::determinant(Maths::toMatrix(unit)), 1.0));
}

// ── conjugate(), inverse(), normalized() ────────────────────────────────────────────────────────────────────────────

TEST(MathsQuaternionTests, TheConjugateUndoesARotation)
{
    const Maths::Quaterniond q = turn(Maths::Vector3d{-1, 4, 2}, kOtherAngle);
    const Maths::Vector3d v{3, -1, 2};
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(Maths::conjugate(q), Maths::rotate(q, v)), v));
    EXPECT_TRUE(Maths::approxEqual(q * Maths::conjugate(q), Maths::Quaterniond{}));
}

TEST(MathsQuaternionTests, InverseOfAnyNonZeroQuaternion)
{
    constexpr Maths::Quaterniond kQ{1, 2, 3, 4};
    const Maths::Quaterniond inverse = Maths::inverse(kQ).value_or(Maths::Quaterniond{});
    EXPECT_TRUE(Maths::approxEqual(kQ * inverse, Maths::Quaterniond{}));
    EXPECT_TRUE(Maths::approxEqual(inverse * kQ, Maths::Quaterniond{}));
    const Maths::Quaterniond unit = turn(kY, kSomeAngle);
    EXPECT_TRUE(Maths::approxEqual(Maths::inverse(unit).value_or(Maths::Quaterniond{}), Maths::conjugate(unit)));
}

TEST(MathsQuaternionTests, InverseOfADegenerateQuaternionIsNullopt)
{
    EXPECT_EQ(Maths::inverse(Maths::Quaterniond{0, 0, 0, 0}), std::nullopt);
    EXPECT_EQ(Maths::inverse(Maths::Quaterniond{kNaN, 0, 0, 0}), std::nullopt);
    EXPECT_EQ(Maths::inverse(Maths::Quaterniond{kInfinity, 0, 0, 0}), std::nullopt);
    EXPECT_EQ(Maths::inverse(Maths::Quaterniond{kHuge, 0, 0, 0}), std::nullopt);   // the squared length overflows
    EXPECT_EQ(Maths::inverse(Maths::Quaterniond{kTiny, 0, 0, 0}), std::nullopt);   // the squared length underflows
}

TEST(MathsQuaternionTests, NormalizedGivesARotation)
{
    EXPECT_EQ(Maths::normalized(Maths::Quaterniond{2, 0, 0, 0}), Maths::Quaterniond{});
    EXPECT_EQ(Maths::normalized(Maths::Quaterniond{0, 0, -3, 0}), (Maths::Quaterniond{0, 0, -1, 0}));
    EXPECT_TRUE(Maths::approxEqual(Maths::normalized(Maths::Quaterniond{1, 1, 1, 1}).value_or(Maths::Quaterniond{}), Maths::Quaterniond{0.5, 0.5, 0.5, 0.5}));
    EXPECT_EQ(Maths::length(Maths::Quaterniond{1, 2, 2, 4}), 5.0);
}

TEST(MathsQuaternionTests, NormalizedOfHugeAndTinyQuaternions)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::normalized(Maths::Quaterniond{kHuge, kHuge, kHuge, kHuge}).value_or(Maths::Quaterniond{}),
                                   Maths::Quaterniond{0.5, 0.5, 0.5, 0.5}));
    EXPECT_EQ(Maths::normalized(Maths::Quaterniond{0, kTiny, 0, 0}), kI);
}

TEST(MathsQuaternionTests, NormalizedOfADegenerateQuaternionIsNullopt)
{
    EXPECT_EQ(Maths::normalized(Maths::Quaterniond{0, 0, 0, 0}), std::nullopt);
    EXPECT_EQ(Maths::normalized(Maths::Quaterniond{kNaN, 0, 0, 1}), std::nullopt);
    EXPECT_EQ(Maths::normalized(Maths::Quaterniond{1, 0, kInfinity, 0}), std::nullopt);
}

// ── slerp() ─────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsQuaternionTests, SlerpIsExactAtBothEnds)
{
    const Maths::Quaterniond a = turn(kX, kSomeAngle);
    const Maths::Quaterniond b = -turn(kY, kOtherAngle);   // the far sign: slerp flips it, but t = 1 still gives b itself
    EXPECT_EQ(Maths::slerp(a, b, 0.0), a);
    EXPECT_EQ(Maths::slerp(a, b, 1.0), b);
}

TEST(MathsQuaternionTests, SlerpHalfwayIsHalfTheAngle)
{
    const Maths::Quaterniond a = turn(kZ, 0.0);
    const Maths::Quaterniond b = turn(Maths::Vector3d{1, 1, 0}, 2.0);
    const Maths::Quaterniond middle = Maths::slerp(a, b, 0.5);
    EXPECT_NEAR(angleBetween(a, middle), 1.0, kTolerance);
    EXPECT_NEAR(angleBetween(middle, b), 1.0, kTolerance);
    EXPECT_TRUE(Maths::approxEqual(middle, turn(Maths::Vector3d{1, 1, 0}, 1.0)));
}

TEST(MathsQuaternionTests, SlerpTurnsAtAConstantSpeed)
{
    const Maths::Quaterniond a = turn(Maths::Vector3d{0, 1, 2}, kSomeAngle);
    const Maths::Quaterniond b = turn(Maths::Vector3d{3, -1, 0}, kOtherAngle);
    const double total = angleBetween(a, b);
    constexpr int kSteps = 10;
    for (int step = 1; step < kSteps; ++step) {
        const double t = static_cast<double>(step) / kSteps;
        const Maths::Quaterniond q = Maths::slerp(a, b, t);
        EXPECT_NEAR(Maths::length(q), 1.0, kTolerance) << t;
        EXPECT_NEAR(angleBetween(a, q), t * total, 1e-9) << t;
    }
}

TEST(MathsQuaternionTests, SlerpTakesTheShortestPath)
{
    const Maths::Quaterniond a = turn(kZ, 0.0);
    const Maths::Quaterniond b = turn(kZ, kHalfPi);
    // -b is the same rotation: the halfway point is the same eighth of a turn, not the long way round.
    EXPECT_TRUE(Maths::sameRotation(Maths::slerp(a, -b, 0.5), turn(kZ, kHalfPi / 2)));
    EXPECT_TRUE(Maths::approxEqual(Maths::slerp(a, b, 0.5), turn(kZ, kHalfPi / 2)));
}

TEST(MathsQuaternionTests, SlerpOfNearlyParallelRotations)
{
    const Maths::Quaterniond a = turn(kX, 1.0);
    const Maths::Quaterniond b = turn(kX, 1.0 + 1e-6);
    const Maths::Quaterniond middle = Maths::slerp(a, b, 0.5);
    EXPECT_NEAR(Maths::length(middle), 1.0, kTolerance);
    EXPECT_TRUE(Maths::approxEqual(middle, turn(kX, 1.0 + 5e-7)));
    EXPECT_TRUE(Maths::approxEqual(Maths::slerp(a, a, 0.3), a));
}

// ── approxEqual(), sameRotation() ───────────────────────────────────────────────────────────────────────────────────

TEST(MathsQuaternionTests, QAndMinusQAreTheSameRotation)
{
    const Maths::Quaterniond q = turn(Maths::Vector3d{2, -1, 1}, kOtherAngle);
    EXPECT_FALSE(Maths::approxEqual(q, -q));
    EXPECT_TRUE(Maths::sameRotation(q, -q));
    EXPECT_TRUE(Maths::approxEqual(Maths::toMatrix(q), Maths::toMatrix(-q)));
    EXPECT_FALSE(Maths::sameRotation(q, turn(Maths::Vector3d{2, -1, 1}, kSomeAngle)));
    // A full turn is the same rotation as none, but the quaternion is -1.
    EXPECT_TRUE(Maths::sameRotation(turn(kZ, 2 * kPi), Maths::Quaterniond{}));
}

TEST(MathsQuaternionTests, ApproxEqualWithATolerance)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::Quaterniond{1, 0, 0, 1e-12}, Maths::Quaterniond{}));
    EXPECT_FALSE(Maths::approxEqual(Maths::Quaterniond{1, 0, 0, 1e-3}, Maths::Quaterniond{}));
    EXPECT_TRUE(Maths::approxEqual(Maths::Quaterniond{1, 0, 0, 1e-3}, Maths::Quaterniond{}, 1e-2));
    EXPECT_FALSE(Maths::approxEqual(Maths::Quaterniond{kNaN, 0, 0, 0}, Maths::Quaterniond{kNaN, 0, 0, 0}));
}

TEST(MathsQuaternionTests, QuaternionsOfFloats)
{
    const Maths::Quaternionf quarter = Maths::fromAxisAngle(Maths::Vector3f{0, 0, 1}, Maths::kHalfPi<float>).value_or(Maths::Quaternionf{});
    EXPECT_TRUE(Maths::approxEqual(Maths::rotate(quarter, Maths::Vector3f{1, 0, 0}), Maths::Vector3f{0, 1, 0}));
    EXPECT_TRUE(Maths::approxEqual(Maths::slerp(Maths::Quaternionf{}, quarter, 0.5F),
                                   Maths::fromAxisAngle(Maths::Vector3f{0, 0, 1}, Maths::kQuarterPi<float>).value_or(Maths::Quaternionf{})));
}
