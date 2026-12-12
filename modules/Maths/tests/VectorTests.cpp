#include <NVLib/Maths/Vector.hpp>

#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Constants.hpp>

#include <gtest/gtest.h>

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

    /// Prints a vector in a failed expectation, `(1, 2, 3)`, instead of its bytes; found by GoogleTest through ADL.
    template <Arithmetic T, std::size_t N>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Vector<T, N>& v, std::ostream* out)
    {
        *out << '(';
        for (std::size_t i = 0; i < N; ++i)
            *out << (i == 0 ? "" : ", ") << +v.components[i];   // + prints a char type as a number
        *out << ')';
    }

}

namespace {

#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr double kHuge = 1e200;     // its square overflows a double
    constexpr double kTiny = 1e-200;    // its square underflows to 0
    constexpr double kDenormal = std::numeric_limits<double>::denorm_min();
    constexpr double kEpsilon = std::numeric_limits<double>::epsilon();
    constexpr double kNearlyParallel = 1e-10;
    constexpr int kGrid = 20;           // normalized() is checked on every vector of [-20, 20]³ but zero

    // ── Compile time ────────────────────────────────────────────────────────────────────────────────────────────────

    // NOLINTBEGIN(readability-magic-numbers): the expected values of compile-time checks, literal as in EXPECT_EQ
    constexpr int kDotOfOneTwoThreeAndFourFiveSix = 32;
    static_assert(Maths::dot(Maths::Vector3i{1, 2, 3}, Maths::Vector3i{4, 5, 6}) == kDotOfOneTwoThreeAndFourFiveSix);
    static_assert(Maths::cross(Maths::Vector3i{1, 0, 0}, Maths::Vector3i{0, 1, 0}) == Maths::Vector3i{0, 0, 1});
    static_assert(Maths::cross(Maths::Vector2i{1, 0}, Maths::Vector2i{0, 1}) == 1);
    static_assert(Maths::perpendicular(Maths::Vector2i{1, 0}) == Maths::Vector2i{0, 1});
    static_assert(Maths::Vector2i{1, 2} + Maths::Vector2i{3, 4} == Maths::Vector2i{4, 6});
    static_assert(-Maths::Vector2i{1, -2} * 3 == Maths::Vector2i{-3, 6});
    static_assert(Maths::lengthSquared(Maths::Vector2i{3, 4}) == 25);
    static_assert(Maths::distanceSquared(Maths::Vector2i{1, 1}, Maths::Vector2i{4, 5}) == 25);
    static_assert(Maths::min(Maths::Vector2i{1, 5}, Maths::Vector2i{3, 2}) == Maths::Vector2i{1, 2});
    static_assert(Maths::max(Maths::Vector2i{1, 5}, Maths::Vector2i{3, 2}) == Maths::Vector2i{3, 5});
    static_assert(Maths::reflect(Maths::Vector2i{1, -1}, Maths::Vector2i{0, 1}) == Maths::Vector2i{1, 1});
    static_assert(Maths::vectorCast<int>(Maths::Vector2d{1.9, -1.9}) == Maths::Vector2i{1, -1});
    static_assert(Maths::lerp(Maths::Vector2d{0.0, 2.0}, Maths::Vector2d{2.0, 4.0}, 0.5) == Maths::Vector2d{1.0, 3.0});
    static_assert(Maths::project(Maths::Vector2d{2.0, 3.0}, Maths::Vector2d{4.0, 0.0}) == Maths::Vector2d{2.0, 0.0});
    static_assert(Maths::approxEqual(Maths::Vector2d{0.1 + 0.2, 1.0}, Maths::Vector2d{0.3, 1.0}));
    static_assert(Maths::Vector3i{}.x() == 0 && Maths::Vector4i{1, 2, 3, 4}.w() == 4);

    // The layout: exactly the components, trivially copyable, an aggregate.
    static_assert(sizeof(Maths::Vector3f) == 3 * sizeof(float));
    static_assert(sizeof(Maths::Vector<std::uint8_t, 1>) == 1);
    static_assert(std::is_trivially_copyable_v<Maths::Vector3f>);
    static_assert(std::is_aggregate_v<Maths::Vector3f>);
    static_assert(std::is_standard_layout_v<Maths::Vector4d>);

    // Deduction from the components, which must share one type.
    static_assert(std::same_as<decltype(Maths::Vector{1.0, 2.0, 3.0}), Maths::Vector3d>);
    static_assert(std::same_as<decltype(Maths::Vector{1}), Maths::Vector<int, 1>>);
    // NOLINTEND(readability-magic-numbers)
    template <typename... T>
    concept Deducible = requires(T... values) { Maths::Vector{values...}; };
    static_assert(Deducible<float, float>);
    static_assert(!Deducible<float, double>);

    // What does not compile.
    template <typename T, std::size_t N>
    concept ValidVector = requires { typename Maths::Vector<T, N>; };
    static_assert(ValidVector<char, 1>);
    static_assert(!ValidVector<bool, 3>);
    static_assert(!ValidVector<float, 0>);

    template <typename A, typename B>
    concept Addable = requires(A a, B b) { a + b; };
    static_assert(Addable<Maths::Vector3f, Maths::Vector3f>);
    static_assert(!Addable<Maths::Vector3f, Maths::Vector3d>);
    static_assert(!Addable<Maths::Vector3f, Maths::Vector2f>);

    template <typename V>
    concept HasLength = requires(V v) { Maths::length(v); };
    static_assert(HasLength<Maths::Vector3d>);
    static_assert(!HasLength<Maths::Vector3i>);

    template <typename V>
    concept HasNormalized = requires(V v) { Maths::normalized(v); };
    static_assert(!HasNormalized<Maths::Vector3i>);

    template <typename V>
    concept HasY = requires(V v) { v.y(); };
    template <typename V>
    concept HasW = requires(V v) { v.w(); };
    static_assert(!HasY<Maths::Vector<int, 1>> && HasY<Maths::Vector2i>);
    static_assert(!HasW<Maths::Vector3i> && HasW<Maths::Vector4i>);

    template <typename V>
    concept HasCross = requires(V v) { Maths::cross(v, v); };
    static_assert(HasCross<Maths::Vector2i> && HasCross<Maths::Vector3i> && !HasCross<Maths::Vector4i>);

    template <typename V>
    concept HasAngle = requires(V v) { Maths::angle(v, v); };
    static_assert(HasAngle<Maths::Vector2d> && HasAngle<Maths::Vector3f> && !HasAngle<Maths::Vector4d> && !HasAngle<Maths::Vector2i>);

    // ── Typed tests: the operators for every kind of component ─────────────────────────────────────────────────────

    template <typename T>
    class MathsVectorTests : public testing::Test {};

    using ComponentTypes = testing::Types<float, double, long double, std::int8_t, std::uint8_t, std::int32_t, std::uint32_t, std::int64_t>;

}

TYPED_TEST_SUITE(MathsVectorTests, ComponentTypes);

TYPED_TEST(MathsVectorTests, ArithmeticWorksComponentByComponent)
{
    using T = TypeParam;
    using V = Maths::Vector<T, 3>;
    const V a{T{6}, T{8}, T{12}};
    const V b{T{3}, T{2}, T{4}};
    EXPECT_EQ(a + b, (V{T{9}, T{10}, T{16}}));
    EXPECT_EQ(a - b, (V{T{3}, T{6}, T{8}}));
    EXPECT_EQ(a * b, (V{T{18}, T{16}, T{48}}));
    EXPECT_EQ(a / b, (V{T{2}, T{4}, T{3}}));
    EXPECT_EQ(+a, a);
}

TYPED_TEST(MathsVectorTests, ArithmeticWithAScalar)
{
    using T = TypeParam;
    using V = Maths::Vector<T, 2>;
    const V v{T{4}, T{6}};
    EXPECT_EQ(v + T{1}, (V{T{5}, T{7}}));
    EXPECT_EQ(v - T{1}, (V{T{3}, T{5}}));
    EXPECT_EQ(v * T{2}, (V{T{8}, T{12}}));
    EXPECT_EQ(T{2} * v, (V{T{8}, T{12}}));
    EXPECT_EQ(v / T{2}, (V{T{2}, T{3}}));
}

TYPED_TEST(MathsVectorTests, CompoundAssignmentsReturnTheVector)
{
    using T = TypeParam;
    using V = Maths::Vector<T, 2>;
    V v{T{1}, T{2}};
    ((v += V{T{1}, T{1}}) *= T{3}) -= T{1};   // {5, 8}
    EXPECT_EQ(v, (V{T{5}, T{8}}));
    (v /= v) /= T{1};                         // aliasing: divided by itself
    EXPECT_EQ(v, (V{T{1}, T{1}}));
}

TYPED_TEST(MathsVectorTests, DefaultIsZero)
{
    using V = Maths::Vector<TypeParam, 4>;
    EXPECT_EQ(V{}, (V{TypeParam{0}, TypeParam{0}, TypeParam{0}, TypeParam{0}}));
}

TYPED_TEST(MathsVectorTests, DotAndLengthSquared)
{
    using T = TypeParam;
    using V = Maths::Vector<T, 2>;
    EXPECT_EQ(Maths::dot(V{T{1}, T{2}}, V{T{3}, T{4}}), T{11});
    EXPECT_EQ(Maths::lengthSquared(V{T{3}, T{4}}), T{25});
    EXPECT_EQ(Maths::distanceSquared(V{T{1}, T{1}}, V{T{4}, T{5}}), T{25});
    EXPECT_EQ(Maths::distanceSquared(V{T{4}, T{5}}, V{T{1}, T{1}}), T{25});   // unsigned: the wrapped difference squares right
}

// ── Components ──────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsVectorTests, NamedComponentsReadAndWrite)
{
    Maths::Vector4i v{1, 2, 3, 4};
    EXPECT_EQ(v.x(), 1);
    EXPECT_EQ(v.y(), 2);
    EXPECT_EQ(v.z(), 3);
    EXPECT_EQ(v.w(), 4);
    v.x() = -1;
    v.w() = -4;
    v[1] = -2;
    EXPECT_EQ(v, (Maths::Vector4i{-1, -2, 3, -4}));
    EXPECT_EQ(v[3], -4);
}

TEST(MathsVectorTests, StructuredBindingsOfTheComponents)
{
    const Maths::Vector3d v{1.0, 2.0, 3.0};
    const auto [x, y, z] = v.components;
    EXPECT_EQ(x, 1.0);
    EXPECT_EQ(y, 2.0);
    EXPECT_EQ(z, 3.0);
}

TEST(MathsVectorTests, IndexOutOfRangeIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    const Maths::Vector3i v{1, 2, 3};
    EXPECT_DEATH(static_cast<void>(v[3]), "index out of range");
}

TEST(MathsVectorTests, EqualityIsExact)
{
    EXPECT_NE((Maths::Vector2d{0.1 + 0.2, 1.0}), (Maths::Vector2d{0.3, 1.0}));
    EXPECT_EQ((Maths::Vector2d{0.0, 1.0}), (Maths::Vector2d{-0.0, 1.0}));
    EXPECT_NE((Maths::Vector2d{kNaN, 1.0}), (Maths::Vector2d{kNaN, 1.0}));
}

// ── Arithmetic ──────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsVectorTests, NegationOfUnsignedWraps)
{
    EXPECT_EQ((-Maths::Vector2u{1, 0}), (Maths::Vector2u{std::numeric_limits<std::uint32_t>::max(), 0}));
}

TEST(MathsVectorTests, IntegerDivisionTruncates)
{
    EXPECT_EQ((Maths::Vector2i{7, -7} / 2), (Maths::Vector2i{3, -3}));
}

TEST(MathsVectorTests, FloatingPointDivisionByZeroGivesInfinity)
{
    const Maths::Vector2d v = Maths::Vector2d{1.0, -1.0} / 0.0;
    EXPECT_EQ(v, (Maths::Vector2d{kInfinity, -kInfinity}));
}

TEST(MathsVectorTests, IntegerDivisionByZeroIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    const Maths::Vector2i v{1, 2};
    EXPECT_DEATH(static_cast<void>(v / 0), "division by zero");
    EXPECT_DEATH(static_cast<void>(v / Maths::Vector2i{1, 0}), "division by zero");
}

// ── Products ────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsVectorTests, CrossIsPerpendicularToBoth)
{
    const Maths::Vector3i a{2, -3, 5};
    const Maths::Vector3i b{-1, 4, 7};
    const Maths::Vector3i c = Maths::cross(a, b);
    EXPECT_EQ(Maths::dot(c, a), 0);
    EXPECT_EQ(Maths::dot(c, b), 0);
    EXPECT_EQ(Maths::cross(b, a), -c);
    EXPECT_EQ(Maths::cross(a, a), Maths::Vector3i{});
}

TEST(MathsVectorTests, CrossOfTheAxes)
{
    const Maths::Vector3i x{1, 0, 0};
    const Maths::Vector3i y{0, 1, 0};
    const Maths::Vector3i z{0, 0, 1};
    EXPECT_EQ(Maths::cross(y, z), x);
    EXPECT_EQ(Maths::cross(z, x), y);
}

TEST(MathsVectorTests, Cross2DGivesTheTurn)
{
    EXPECT_GT(Maths::cross(Maths::Vector2d{1.0, 0.0}, Maths::Vector2d{1.0, 1.0}), 0.0);   // counterclockwise
    EXPECT_LT(Maths::cross(Maths::Vector2d{1.0, 0.0}, Maths::Vector2d{1.0, -1.0}), 0.0);  // clockwise
    EXPECT_EQ(Maths::cross(Maths::Vector2d{1.0, 2.0}, Maths::Vector2d{2.0, 4.0}), 0.0);   // parallel
}

TEST(MathsVectorTests, PerpendicularTurnsCounterclockwise)
{
    const Maths::Vector2i v{3, 1};
    EXPECT_EQ(Maths::perpendicular(v), (Maths::Vector2i{-1, 3}));
    EXPECT_EQ(Maths::dot(Maths::perpendicular(v), v), 0);
    EXPECT_EQ(Maths::perpendicular(Maths::perpendicular(v)), -v);
}

// ── Lengths ─────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsVectorTests, LengthAndDistance)
{
    EXPECT_EQ(Maths::length(Maths::Vector2d{3.0, 4.0}), 5.0);
    EXPECT_EQ(Maths::length(Maths::Vector3f{2.0F, 3.0F, 6.0F}), 7.0F);
    EXPECT_EQ(Maths::length(Maths::Vector3d{}), 0.0);
    EXPECT_EQ(Maths::distance(Maths::Vector2d{1.0, 1.0}, Maths::Vector2d{4.0, 5.0}), 5.0);
}

TEST(MathsVectorTests, LengthOverflowsToInfinity)
{
    EXPECT_EQ(Maths::length(Maths::Vector2d{kHuge, kHuge}), kInfinity);
}

TEST(MathsVectorTests, NormalizedHasLengthOne)
{
    const std::optional<Maths::Vector2d> unit = Maths::normalized(Maths::Vector2d{3.0, 4.0});
    ASSERT_TRUE(unit.has_value());
    EXPECT_TRUE(Maths::approxEqual(unit.value_or(Maths::Vector2d{}), Maths::Vector2d{0.6, 0.8}));
    EXPECT_EQ(Maths::normalized(Maths::Vector3d{0.0, -2.0, 0.0}), (Maths::Vector3d{0.0, -1.0, 0.0}));
}

TEST(MathsVectorTests, NormalizedIsWithinARoundingOfLengthOne)
{
    for (int x = -kGrid; x <= kGrid; ++x)
        for (int y = -kGrid; y <= kGrid; ++y)
            for (int z = -kGrid; z <= kGrid; ++z) {
                const Maths::Vector3d v = Maths::vectorCast<double>(Maths::Vector3i{x, y, z});
                const std::optional<Maths::Vector3d> unit = Maths::normalized(v);
                if (x == 0 && y == 0 && z == 0) {
                    ASSERT_FALSE(unit.has_value());
                    continue;
                }
                ASSERT_TRUE(unit.has_value()) << x << ' ' << y << ' ' << z;
                const Maths::Vector3d u = unit.value_or(Maths::Vector3d{});
                ASSERT_LE(std::abs(Maths::length(u) - 1.0), 2 * kEpsilon) << x << ' ' << y << ' ' << z;
                ASSERT_GE(Maths::dot(u, v), 0.0);   // same direction
            }
}

TEST(MathsVectorTests, NormalizedOfZeroIsNullopt)
{
    EXPECT_EQ(Maths::normalized(Maths::Vector3d{}), std::nullopt);
    EXPECT_EQ(Maths::normalized(Maths::Vector2d{-0.0, 0.0}), std::nullopt);
}

TEST(MathsVectorTests, NormalizedOfANonFiniteVectorIsNullopt)
{
    EXPECT_EQ(Maths::normalized(Maths::Vector2d{kInfinity, 0.0}), std::nullopt);
    EXPECT_EQ(Maths::normalized(Maths::Vector2d{1.0, kNaN}), std::nullopt);
    EXPECT_EQ(Maths::normalized(Maths::Vector2d{kNaN, kInfinity}), std::nullopt);
}

TEST(MathsVectorTests, NormalizedOfHugeAndTinyVectors)
{
    // Their squared length overflows or underflows, but their direction is well defined.
    const double kHalfSqrt2 = Maths::kSqrt2<double> / 2;
    EXPECT_TRUE(Maths::approxEqual(Maths::normalized(Maths::Vector2d{kHuge, kHuge}).value_or(Maths::Vector2d{}),
                                   Maths::Vector2d{kHalfSqrt2, kHalfSqrt2}));
    EXPECT_TRUE(Maths::approxEqual(Maths::normalized(Maths::Vector2d{-kTiny, kTiny}).value_or(Maths::Vector2d{}),
                                   Maths::Vector2d{-kHalfSqrt2, kHalfSqrt2}));
    EXPECT_EQ(Maths::normalized(Maths::Vector2d{0.0, kDenormal}), (Maths::Vector2d{0.0, 1.0}));
    EXPECT_EQ(Maths::normalized(Maths::Vector2d{std::numeric_limits<double>::max(), 0.0}), (Maths::Vector2d{1.0, 0.0}));
}

TEST(MathsVectorTests, NormalizedOfFloats)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::normalized(Maths::Vector2f{3.0F, 4.0F}).value_or(Maths::Vector2f{}), Maths::Vector2f{0.6F, 0.8F}));
}

// ── Angle, projection, reflection ───────────────────────────────────────────────────────────────────────────────────

TEST(MathsVectorTests, AngleBetweenVectors)
{
    constexpr double kPi = Maths::kPi<double>;
    EXPECT_DOUBLE_EQ(Maths::angle(Maths::Vector2d{1.0, 0.0}, Maths::Vector2d{0.0, 2.0}), kPi / 2);
    EXPECT_DOUBLE_EQ(Maths::angle(Maths::Vector2d{1.0, 0.0}, Maths::Vector2d{0.0, -2.0}), kPi / 2);   // unsigned
    EXPECT_DOUBLE_EQ(Maths::angle(Maths::Vector2d{1.0, 0.0}, Maths::Vector2d{-3.0, 0.0}), kPi);
    EXPECT_EQ(Maths::angle(Maths::Vector2d{1.0, 1.0}, Maths::Vector2d{2.0, 2.0}), 0.0);
    EXPECT_DOUBLE_EQ(Maths::angle(Maths::Vector3d{1.0, 0.0, 0.0}, Maths::Vector3d{1.0, 1.0, 0.0}), kPi / 4);
    EXPECT_DOUBLE_EQ(Maths::angle(Maths::Vector3d{0.0, 0.0, 1.0}, Maths::Vector3d{0.0, 0.0, -1.0}), kPi);
}

TEST(MathsVectorTests, AngleWithTheZeroVectorIsZero)
{
    EXPECT_EQ(Maths::angle(Maths::Vector3d{}, Maths::Vector3d{1.0, 2.0, 3.0}), 0.0);
}

TEST(MathsVectorTests, AngleOfNearlyParallelVectorsIsPrecise)
{
    // std::acos(dot / (|a| |b|)) gives 0 here: the cosine rounds to 1.
    EXPECT_DOUBLE_EQ(Maths::angle(Maths::Vector2d{1.0, 0.0}, Maths::Vector2d{1.0, kNearlyParallel}), kNearlyParallel);
    EXPECT_DOUBLE_EQ(Maths::angle(Maths::Vector3d{1.0, 0.0, 0.0}, Maths::Vector3d{1.0, 0.0, kNearlyParallel}), kNearlyParallel);
}

TEST(MathsVectorTests, ProjectOntoAVector)
{
    EXPECT_EQ(Maths::project(Maths::Vector2d{2.0, 3.0}, Maths::Vector2d{4.0, 0.0}), (Maths::Vector2d{2.0, 0.0}));
    EXPECT_EQ(Maths::project(Maths::Vector2d{2.0, 3.0}, Maths::Vector2d{-1.0, 0.0}), (Maths::Vector2d{2.0, 0.0}));
    EXPECT_EQ(Maths::project(Maths::Vector2d{0.0, 3.0}, Maths::Vector2d{1.0, 0.0}), (Maths::Vector2d{0.0, 0.0}));
    EXPECT_EQ(Maths::project(Maths::Vector3d{1.0, 2.0, 3.0}, Maths::Vector3d{}), std::nullopt);
}

TEST(MathsVectorTests, ReflectBouncesOffASurface)
{
    const Maths::Vector2d normal{0.0, 1.0};
    EXPECT_EQ(Maths::reflect(Maths::Vector2d{3.0, -2.0}, normal), (Maths::Vector2d{3.0, 2.0}));
    EXPECT_EQ(Maths::reflect(Maths::Vector2d{3.0, 0.0}, normal), (Maths::Vector2d{3.0, 0.0}));   // grazing
    EXPECT_EQ(Maths::reflect(Maths::Vector3i{1, 2, -3}, Maths::Vector3i{0, 0, 1}), (Maths::Vector3i{1, 2, 3}));
}

// ── Component-wise helpers ──────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsVectorTests, LerpIsExactAtBothEnds)
{
    const Maths::Vector3d a{0.1, -7.3, 1e9};
    const Maths::Vector3d b{0.7, 2.9, -1e-9};
    EXPECT_EQ(Maths::lerp(a, b, 0.0), a);
    EXPECT_EQ(Maths::lerp(a, b, 1.0), b);
    EXPECT_EQ(Maths::lerp(Maths::Vector2f{0.0F, 4.0F}, Maths::Vector2f{2.0F, 8.0F}, 0.25F), (Maths::Vector2f{0.5F, 5.0F}));
}

TEST(MathsVectorTests, MinAndMaxPerComponent)
{
    const Maths::Vector3i a{1, -5, 7};
    const Maths::Vector3i b{3, -8, 7};
    EXPECT_EQ(Maths::min(a, b), (Maths::Vector3i{1, -8, 7}));
    EXPECT_EQ(Maths::max(a, b), (Maths::Vector3i{3, -5, 7}));
}

TEST(MathsVectorTests, VectorCastConvertsEveryComponent)
{
    EXPECT_EQ(Maths::vectorCast<int>(Maths::Vector3d{2.9, -2.9, 0.5}), (Maths::Vector3i{2, -2, 0}));
    EXPECT_EQ(Maths::vectorCast<float>(Maths::Vector2i{1, -2}), (Maths::Vector2f{1.0F, -2.0F}));
    EXPECT_EQ(Maths::vectorCast<std::int64_t>(Maths::Vector2u{std::numeric_limits<std::uint32_t>::max(), 0}),
              (Maths::Vector<std::int64_t, 2>{std::numeric_limits<std::uint32_t>::max(), 0}));
    EXPECT_EQ(Maths::vectorCast<int>(Maths::Vector2i{4, 5}), (Maths::Vector2i{4, 5}));
}

TEST(MathsVectorTests, ApproxEqualComparesEveryComponent)
{
    const Maths::Vector3d a{0.1 + 0.2, 1.0, -2.0};
    EXPECT_TRUE(Maths::approxEqual(a, Maths::Vector3d{0.3, 1.0, -2.0}));
    EXPECT_FALSE(Maths::approxEqual(a, Maths::Vector3d{0.3, 1.0, -2.1}));
    EXPECT_TRUE(Maths::approxEqual(a, Maths::Vector3d{0.3, 1.0, -2.1}, 0.1));
    EXPECT_FALSE(Maths::approxEqual(Maths::Vector2d{kNaN, 0.0}, Maths::Vector2d{kNaN, 0.0}));
    EXPECT_TRUE(Maths::approxEqual(Maths::Vector2f{0.1F + 0.2F, 0.0F}, Maths::Vector2f{0.3F, 0.0F}));
}
