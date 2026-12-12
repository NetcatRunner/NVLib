#include <NVLib/Maths/Matrix.hpp>

#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <ostream>
#include <type_traits>

namespace Maths = NVLib::Maths;

namespace NVLib::Maths {

    /// Prints a matrix in a failed expectation, `[[1, 2], [3, 4]]`, instead of its bytes; found by GoogleTest through ADL.
    template <Arithmetic T, std::size_t R, std::size_t C>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Matrix<T, R, C>& m, std::ostream* out)
    {
        *out << '[';
        for (std::size_t row = 0; row < R; ++row) {
            *out << (row == 0 ? "[" : ", [");
            for (std::size_t col = 0; col < C; ++col)
                *out << (col == 0 ? "" : ", ") << +m[row, col];   // + prints a char type as a number
            *out << ']';
        }
        *out << ']';
    }

    /// Prints a vector in a failed expectation, `(1, 2, 3)`.
    template <Arithmetic T, std::size_t N>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Vector<T, N>& v, std::ostream* out)
    {
        *out << '(';
        for (std::size_t i = 0; i < N; ++i)
            *out << (i == 0 ? "" : ", ") << +v.components[i];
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
    constexpr double kLooseTolerance = 1e-12;
    constexpr double kHilbertTolerance = 1e-9;   // its condition number is about 15514
    constexpr double kHalf = 0.5;

    // The 4×4 Hilbert matrix, 1 / (row + col + 1), badly conditioned, and its exact integer inverse.
    constexpr Maths::Matrix4d kHilbert{1.0,       1.0 / 2, 1.0 / 3, 1.0 / 4,   //
                                       1.0 / 2, 1.0 / 3, 1.0 / 4, 1.0 / 5,   //
                                       1.0 / 3, 1.0 / 4, 1.0 / 5, 1.0 / 6,   //
                                       1.0 / 4, 1.0 / 5, 1.0 / 6, 1.0 / 7};
    constexpr Maths::Matrix4d kHilbertInverse{16,   -120,  240,   -140,    //
                                              -120, 1200,  -2700, 1680,    //
                                              240,  -2700, 6480,  -4200,   //
                                              -140, 1680,  -4200, 2800};

    // A few invertible matrices for the round trips.
    constexpr Maths::Matrix3d kRotation{0, -1, 0, 1, 0, 0, 0, 0, 1};
    constexpr Maths::Matrix3d kNeedsPivoting{0, 2, 1, 1, 0, 3, 4, 1, 0};
    constexpr Maths::Matrix3d kGeneral{2, -1, 0, -1, 2, -1, 0, -1, 2};
    constexpr Maths::Matrix4d kDense{4, 3, 2, 1, 3, 4, 3, 2, 2, 3, 4, 3, 1, 2, 3, 4};

    // ── Compile time ────────────────────────────────────────────────────────────────────────────────────────────────

    // NOLINTBEGIN(readability-magic-numbers): the expected values of compile-time checks, literal as in EXPECT_EQ
    static_assert(Maths::Matrix2i{1, 2, 3, 4} * Maths::Matrix2i::identity() == Maths::Matrix2i{1, 2, 3, 4});
    static_assert(Maths::transposed(Maths::Matrix<int, 2, 3>{1, 2, 3, 4, 5, 6}) == Maths::Matrix<int, 3, 2>{1, 4, 2, 5, 3, 6});
    static_assert(Maths::determinant(Maths::Matrix2d{1, 2, 3, 4}) == -2.0);
    static_assert(Maths::determinant(Maths::Matrix3i{2, 0, 1, 1, 3, 2, 1, 1, 2}) == 6);
    static_assert(Maths::trace(Maths::Matrix2i{1, 2, 3, 4}) == 5);
    static_assert(Maths::Matrix2i{0, -1, 1, 0} * Maths::Vector2i{1, 0} == Maths::Vector2i{0, 1});
    static_assert(Maths::inverse(Maths::Matrix2d{2, 0, 0, 4}) == Maths::Matrix2d{0.5, 0, 0, 0.25});
    static_assert(!Maths::inverse(Maths::Matrix2d{1, 2, 2, 4}));
    static_assert(Maths::solve(Maths::Matrix2d{2, 0, 0, 4}, Maths::Vector2d{2, 2}) == Maths::Vector2d{1, 0.5});
    static_assert(Maths::row(Maths::Matrix2i{1, 2, 3, 4}, 1) == Maths::Vector2i{3, 4});
    static_assert(Maths::column(Maths::Matrix2i{1, 2, 3, 4}, 1) == Maths::Vector2i{2, 4});
    static_assert(Maths::Matrix2i{1, 2, 3, 4}[1, 0] == 3);

    // The layout: exactly the values, trivially copyable, an aggregate.
    static_assert(sizeof(Maths::Matrix4f) == 16 * sizeof(float));
    static_assert(sizeof(Maths::Matrix<std::uint8_t, 2, 3>) == 6);
    static_assert(std::is_trivially_copyable_v<Maths::Matrix4f>);
    static_assert(std::is_aggregate_v<Maths::Matrix4f>);
    static_assert(Maths::Matrix3d::rows() == 3 && Maths::Matrix<int, 2, 5>::columns() == 5);
    // NOLINTEND(readability-magic-numbers)

    // The sizes of the products.
    static_assert(std::same_as<decltype(Maths::Matrix<int, 2, 3>{} * Maths::Matrix<int, 3, 4>{}), Maths::Matrix<int, 2, 4>>);
    static_assert(std::same_as<decltype(Maths::Matrix<int, 2, 3>{} * Maths::Vector3i{}), Maths::Vector2i>);

    // What does not compile.
    template <typename T, std::size_t R, std::size_t C>
    concept ValidMatrix = requires { typename Maths::Matrix<T, R, C>; };
    static_assert(ValidMatrix<float, 1, 1>);
    static_assert(!ValidMatrix<bool, 2, 2>);
    static_assert(!ValidMatrix<float, 0, 2>);
    static_assert(!ValidMatrix<float, 2, 0>);

    template <typename A, typename B>
    concept Multipliable = requires(A a, B b) { a * b; };
    static_assert(Multipliable<Maths::Matrix<double, 2, 3>, Maths::Matrix<double, 3, 2>>);
    static_assert(!Multipliable<Maths::Matrix<double, 2, 3>, Maths::Matrix<double, 2, 3>>);
    static_assert(!Multipliable<Maths::Matrix3f, Maths::Matrix3d>);
    static_assert(!Multipliable<Maths::Matrix3d, Maths::Vector2d>);

    template <typename M>
    concept HasIdentity = requires { M::identity(); };
    static_assert(HasIdentity<Maths::Matrix3d> && !HasIdentity<Maths::Matrix<double, 2, 3>>);

    template <typename M>
    concept MultipliableInPlace = requires(M a, M b) { a *= b; };
    static_assert(MultipliableInPlace<Maths::Matrix3d> && !MultipliableInPlace<Maths::Matrix<double, 2, 3>>);

    template <typename M>
    concept HasDeterminant = requires(M m) { Maths::determinant(m); };
    static_assert(HasDeterminant<Maths::Matrix4d> && HasDeterminant<Maths::Matrix3i>);
    static_assert(!HasDeterminant<Maths::Matrix4i> && !HasDeterminant<Maths::Matrix<double, 2, 3>>);

    template <typename M>
    concept HasInverse = requires(M m) { Maths::inverse(m); };
    static_assert(HasInverse<Maths::Matrix4f> && !HasInverse<Maths::Matrix2i> && !HasInverse<Maths::Matrix<double, 2, 3>>);

    template <typename M>
    concept HasTrace = requires(M m) { Maths::trace(m); };
    static_assert(HasTrace<Maths::Matrix2i> && !HasTrace<Maths::Matrix<int, 2, 3>>);

    /// Whether `m * inverse(m)` and `inverse(m) * m` are the identity within `tolerance`.
    template <std::size_t N>
    void expectInverts(const Maths::Matrix<double, N, N>& m, double tolerance)
    {
        const std::optional<Maths::Matrix<double, N, N>> inverse = Maths::inverse(m);
        ASSERT_TRUE(inverse.has_value());
        const Maths::Matrix<double, N, N> mInverse = inverse.value_or(Maths::Matrix<double, N, N>{});
        EXPECT_TRUE(Maths::approxEqual(m * mInverse, Maths::Matrix<double, N, N>::identity(), tolerance));
        EXPECT_TRUE(Maths::approxEqual(mInverse * m, Maths::Matrix<double, N, N>::identity(), tolerance));
    }

}

// ── Construction and access ─────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsMatrixTests, InitializationReadsRowByRow)
{
    constexpr Maths::Matrix<int, 2, 3> kM{1, 2, 3, 4, 5, 6};
    EXPECT_EQ((kM[0, 0]), 1);
    EXPECT_EQ((kM[0, 2]), 3);
    EXPECT_EQ((kM[1, 0]), 4);
    EXPECT_EQ((kM[1, 2]), 6);
    EXPECT_EQ(kM.values[4], 5);
}

TEST(MathsMatrixTests, DefaultIsZeroAndMissingValuesAreZero)
{
    EXPECT_EQ(Maths::Matrix2i{}, Maths::Matrix2i::filled(0));
    EXPECT_EQ((Maths::Matrix2i{1, 2}), (Maths::Matrix2i{1, 2, 0, 0}));
}

TEST(MathsMatrixTests, IndexingWrites)
{
    Maths::Matrix2i m;
    m[0, 1] = 3;
    m[1, 0] = -3;
    EXPECT_EQ(m, (Maths::Matrix2i{0, 3, -3, 0}));
}

TEST(MathsMatrixTests, IndexOutOfRangeIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    const Maths::Matrix<int, 2, 3> m{};
    EXPECT_DEATH(static_cast<void>(m[2, 0]), "index out of range");
    EXPECT_DEATH(static_cast<void>(m[0, 3]), "index out of range");
    EXPECT_DEATH(static_cast<void>(Maths::row(m, 2)), "index out of range");
    EXPECT_DEATH(static_cast<void>(Maths::column(m, 3)), "index out of range");
}

TEST(MathsMatrixTests, IdentityDiagonalAndFilled)
{
    EXPECT_EQ(Maths::Matrix3i::identity(), (Maths::Matrix3i{1, 0, 0, 0, 1, 0, 0, 0, 1}));
    EXPECT_EQ((Maths::Matrix<float, 1, 1>::identity()), (Maths::Matrix<float, 1, 1>{1.0F}));
    EXPECT_EQ(Maths::Matrix3i::diagonal(Maths::Vector3i{2, 3, 4}), (Maths::Matrix3i{2, 0, 0, 0, 3, 0, 0, 0, 4}));
    EXPECT_EQ((Maths::Matrix<int, 2, 3>::filled(-1)), (Maths::Matrix<int, 2, 3>{-1, -1, -1, -1, -1, -1}));
}

TEST(MathsMatrixTests, EqualityIsExact)
{
    EXPECT_NE((Maths::Matrix2d{0.1 + 0.2, 0, 0, 1}), (Maths::Matrix2d{0.3, 0, 0, 1}));
    EXPECT_NE((Maths::Matrix2d{kNaN, 0, 0, 1}), (Maths::Matrix2d{kNaN, 0, 0, 1}));
}

// ── Arithmetic ──────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsMatrixTests, ArithmeticValueByValue)
{
    constexpr Maths::Matrix2i kA{1, 2, 3, 4};
    constexpr Maths::Matrix2i kB{5, 6, 7, 8};
    EXPECT_EQ(kA + kB, (Maths::Matrix2i{6, 8, 10, 12}));
    EXPECT_EQ(kB - kA, (Maths::Matrix2i{4, 4, 4, 4}));
    EXPECT_EQ(-kA, (Maths::Matrix2i{-1, -2, -3, -4}));
    EXPECT_EQ(+kA, kA);
    EXPECT_EQ(kA * 2, (Maths::Matrix2i{2, 4, 6, 8}));
    EXPECT_EQ(2 * kA, (Maths::Matrix2i{2, 4, 6, 8}));
    EXPECT_EQ(kB / 2, (Maths::Matrix2i{2, 3, 3, 4}));   // integer division truncates
}

TEST(MathsMatrixTests, CompoundAssignmentsReturnTheMatrix)
{
    Maths::Matrix2d m{1, 2, 3, 4};
    ((m += Maths::Matrix2d::identity()) *= 2) -= Maths::Matrix2d::filled(1.0);
    EXPECT_EQ(m, (Maths::Matrix2d{3, 3, 5, 9}));
    m /= kHalf;
    EXPECT_EQ(m, (Maths::Matrix2d{6, 6, 10, 18}));
    m -= m;   // aliasing
    EXPECT_EQ(m, Maths::Matrix2d{});
}

TEST(MathsMatrixTests, SmallIntegerTypes)
{
    using M = Maths::Matrix<std::int8_t, 2, 2>;
    constexpr M kA{1, 2, 3, 4};
    EXPECT_EQ(kA + kA, (M{2, 4, 6, 8}));
    EXPECT_EQ(kA * kA, (M{7, 10, 15, 22}));
    EXPECT_EQ(Maths::determinant(kA), -2);
}

TEST(MathsMatrixTests, IntegerDivisionByZeroIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    const Maths::Matrix2i m{1, 2, 3, 4};
    EXPECT_DEATH(static_cast<void>(m / 0), "division by zero");
}

// ── Products ────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsMatrixTests, ProductOfSquareMatrices)
{
    constexpr Maths::Matrix2i kA{1, 2, 3, 4};
    constexpr Maths::Matrix2i kB{0, 1, 1, 0};
    EXPECT_EQ(kA * kB, (Maths::Matrix2i{2, 1, 4, 3}));   // swaps the columns
    EXPECT_EQ(kB * kA, (Maths::Matrix2i{3, 4, 1, 2}));   // swaps the rows: not commutative
    EXPECT_EQ(Maths::Matrix2i::identity() * kA, kA);
}

TEST(MathsMatrixTests, ProductOfRectangularMatrices)
{
    constexpr Maths::Matrix<int, 2, 3> kA{1, 2, 3, 4, 5, 6};
    constexpr Maths::Matrix<int, 3, 2> kB{7, 8, 9, 10, 11, 12};
    EXPECT_EQ(kA * kB, (Maths::Matrix2i{58, 64, 139, 154}));
    EXPECT_EQ(kB * kA, (Maths::Matrix3i{39, 54, 69, 49, 68, 87, 59, 82, 105}));
}

TEST(MathsMatrixTests, ProductIsAssociative)
{
    constexpr Maths::Matrix3i kA{1, 2, 0, -1, 3, 2, 4, 0, 1};
    constexpr Maths::Matrix3i kB{2, 0, 1, 1, 1, 0, 0, 3, -2};
    constexpr Maths::Matrix3i kC{1, -1, 2, 0, 2, 1, 3, 0, 1};
    EXPECT_EQ((kA * kB) * kC, kA * (kB * kC));
}

TEST(MathsMatrixTests, ProductInPlace)
{
    Maths::Matrix2i m{1, 2, 3, 4};
    m *= Maths::Matrix2i{0, 1, 1, 0};
    EXPECT_EQ(m, (Maths::Matrix2i{2, 1, 4, 3}));
    m *= m;   // aliasing
    EXPECT_EQ(m, (Maths::Matrix2i{8, 5, 20, 13}));
}

TEST(MathsMatrixTests, ProductWithAColumnVector)
{
    constexpr Maths::Matrix<int, 2, 3> kM{1, 2, 3, 4, 5, 6};
    EXPECT_EQ((kM * Maths::Vector3i{1, 0, -1}), (Maths::Vector2i{-2, -2}));
    constexpr Maths::Matrix2i kQuarterTurn{0, -1, 1, 0};
    EXPECT_EQ(kQuarterTurn * (kQuarterTurn * Maths::Vector2i{3, 1}), (Maths::Vector2i{-3, -1}));
    EXPECT_EQ(((kQuarterTurn * kQuarterTurn) * Maths::Vector2i{3, 1}), (Maths::Vector2i{-3, -1}));
}

// ── Structure ───────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsMatrixTests, TransposedSwapsRowsAndColumns)
{
    constexpr Maths::Matrix<int, 2, 3> kA{1, 2, 3, 4, 5, 6};
    constexpr Maths::Matrix<int, 3, 2> kB{7, 8, 9, 10, 11, 12};
    EXPECT_EQ(Maths::transposed(Maths::transposed(kA)), kA);
    EXPECT_EQ(Maths::transposed(kA * kB), Maths::transposed(kB) * Maths::transposed(kA));
    EXPECT_EQ(Maths::transposed(Maths::Matrix<int, 1, 3>{1, 2, 3}), (Maths::Matrix<int, 3, 1>{1, 2, 3}));
}

TEST(MathsMatrixTests, TraceSumsTheDiagonal)
{
    EXPECT_EQ(Maths::trace(Maths::Matrix3i{1, 9, 9, 9, 2, 9, 9, 9, 3}), 6);
    EXPECT_EQ(Maths::trace(Maths::Matrix4d::identity()), 4.0);
}

TEST(MathsMatrixTests, RowsAndColumns)
{
    constexpr Maths::Matrix<int, 2, 3> kM{1, 2, 3, 4, 5, 6};
    EXPECT_EQ(Maths::row(kM, 0), (Maths::Vector3i{1, 2, 3}));
    EXPECT_EQ(Maths::row(kM, 1), (Maths::Vector3i{4, 5, 6}));
    EXPECT_EQ(Maths::column(kM, 0), (Maths::Vector2i{1, 4}));
    EXPECT_EQ(Maths::column(kM, 2), (Maths::Vector2i{3, 6}));
}

TEST(MathsMatrixTests, MatrixCastConvertsEveryValue)
{
    EXPECT_EQ(Maths::matrixCast<int>(Maths::Matrix2d{1.9, -1.9, 0.5, 3}), (Maths::Matrix2i{1, -1, 0, 3}));
    EXPECT_EQ(Maths::matrixCast<double>(Maths::Matrix2i{1, 2, 3, 4}), (Maths::Matrix2d{1, 2, 3, 4}));
}

TEST(MathsMatrixTests, ApproxEqualComparesEveryValue)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::Matrix2d{0.1 + 0.2, 0, 0, 1}, Maths::Matrix2d{0.3, 0, 0, 1}));
    EXPECT_FALSE(Maths::approxEqual(Maths::Matrix2d{1, 0, 0, 1}, Maths::Matrix2d{1, 0, 0, 1.1}));
    EXPECT_TRUE(Maths::approxEqual(Maths::Matrix2d{1, 0, 0, 1}, Maths::Matrix2d{1, 0, 0, 1.1}, 0.1));
    EXPECT_FALSE(Maths::approxEqual(Maths::Matrix2d{kNaN, 0, 0, 1}, Maths::Matrix2d{kNaN, 0, 0, 1}));
}

// ── determinant() ───────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsMatrixTests, DeterminantByTheClosedFormulas)
{
    EXPECT_EQ(Maths::determinant(Maths::Matrix<double, 1, 1>{-3}), -3.0);
    EXPECT_EQ(Maths::determinant(Maths::Matrix2d{1, 2, 3, 4}), -2.0);
    EXPECT_EQ(Maths::determinant(kGeneral), 4.0);
    EXPECT_EQ(Maths::determinant(Maths::Matrix3i{6, 1, 1, 4, -2, 5, 2, 8, 7}), -306);
}

TEST(MathsMatrixTests, DeterminantByElimination)
{
    EXPECT_EQ(Maths::determinant(Maths::Matrix4d::identity()), 1.0);
    EXPECT_EQ(Maths::determinant(Maths::Matrix4d::diagonal(Maths::Vector4d{2, 3, 4, 5})), 120.0);
    EXPECT_EQ(Maths::determinant(Maths::Matrix4d{0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}), -1.0);   // one row swap
    EXPECT_DOUBLE_EQ(Maths::determinant(kDense), 20.0);
    EXPECT_NEAR(Maths::determinant(kHilbert), 1.0 / 6048000, kLooseTolerance);
}

TEST(MathsMatrixTests, DeterminantOfASingularMatrixIsZero)
{
    EXPECT_EQ(Maths::determinant(Maths::Matrix2d{1, 2, 2, 4}), 0.0);
    EXPECT_EQ(Maths::determinant(Maths::Matrix4d{}), 0.0);
    EXPECT_EQ(Maths::determinant(Maths::Matrix4d{1, 2, 3, 4, 1, 2, 3, 4, 5, 6, 7, 8, 9, 1, 2, 3}), 0.0);   // two equal rows
}

TEST(MathsMatrixTests, DeterminantOfAProductIsTheProductOfTheDeterminants)
{
    // Equal within the rounding of an elimination: a relative 1e-12.
    EXPECT_TRUE(Maths::approxEqual(Maths::determinant(kDense * kHilbertInverse), Maths::determinant(kDense) * Maths::determinant(kHilbertInverse),
                                   kLooseTolerance));
    EXPECT_TRUE(Maths::approxEqual(Maths::determinant(kGeneral * kNeedsPivoting), Maths::determinant(kGeneral) * Maths::determinant(kNeedsPivoting),
                                   kLooseTolerance));
}

// ── inverse() ───────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsMatrixTests, InverseOfAKnownMatrix)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::inverse(Maths::Matrix2d{4, 7, 2, 6}).value_or(Maths::Matrix2d{}), Maths::Matrix2d{0.6, -0.7, -0.2, 0.4}));
    EXPECT_EQ(Maths::inverse(Maths::Matrix3d::identity()), Maths::Matrix3d::identity());
    EXPECT_EQ(Maths::inverse(Maths::Matrix<double, 1, 1>{4}), (Maths::Matrix<double, 1, 1>{0.25}));
}

TEST(MathsMatrixTests, InverseOfTheHilbertMatrix)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::inverse(kHilbert).value_or(Maths::Matrix4d{}), kHilbertInverse));
}

TEST(MathsMatrixTests, InverseRoundTrips)
{
    expectInverts(kRotation, kLooseTolerance);
    expectInverts(kNeedsPivoting, kLooseTolerance);   // a zero first pivot: needs a row swap
    expectInverts(kGeneral, kLooseTolerance);
    expectInverts(kDense, kLooseTolerance);
    expectInverts(kHilbert, kHilbertTolerance);
}

TEST(MathsMatrixTests, InverseOfAPermutationIsItsTranspose)
{
    constexpr Maths::Matrix3d kPermutation{0, 0, 1, 1, 0, 0, 0, 1, 0};
    EXPECT_EQ(Maths::inverse(kPermutation), Maths::transposed(kPermutation));
}

TEST(MathsMatrixTests, InverseOfASingularMatrixIsNullopt)
{
    EXPECT_EQ(Maths::inverse(Maths::Matrix2d{1, 2, 2, 4}), std::nullopt);
    EXPECT_EQ(Maths::inverse(Maths::Matrix3d{}), std::nullopt);
    EXPECT_EQ(Maths::inverse(Maths::Matrix3d{1, 2, 3, 4, 5, 6, 1, 2, 3}), std::nullopt);   // two equal rows
    EXPECT_EQ(Maths::inverse(Maths::Matrix3d{1, 2, 3, 4, 5, 6, 7, 8, 9}), std::nullopt);   // rows in arithmetic progression
}

TEST(MathsMatrixTests, InverseOfANonFiniteMatrixIsNullopt)
{
    EXPECT_EQ(Maths::inverse(Maths::Matrix2d{kNaN, 0, 0, 1}), std::nullopt);
    EXPECT_EQ(Maths::inverse(Maths::Matrix2d{kInfinity, 0, 0, 1}), std::nullopt);
}

TEST(MathsMatrixTests, InverseToleranceIsRelativeToTheLargestValue)
{
    constexpr Maths::Matrix2d kNearlySingular{1, 0, 0, 1e-12};
    EXPECT_EQ(Maths::inverse(kNearlySingular), std::nullopt);
    EXPECT_EQ(Maths::inverse(kNearlySingular, 0.0), (Maths::Matrix2d{1, 0, 0, 1e12}));
    // Scaled down as a whole, a well-conditioned matrix stays invertible.
    constexpr Maths::Matrix2d kTiny{1e-12, 0, 0, 2e-12};
    EXPECT_TRUE(Maths::inverse(kTiny).has_value());
}

TEST(MathsMatrixTests, InverseOfFloats)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::inverse(Maths::Matrix2f{4, 7, 2, 6}).value_or(Maths::Matrix2f{}), Maths::Matrix2f{0.6F, -0.7F, -0.2F, 0.4F}));
}

// ── solve() ─────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsMatrixTests, SolveALinearSystem)
{
    // 2x + y - z = 8, -3x - y + 2z = -11, -2x + y + 2z = -3.
    constexpr Maths::Matrix3d kA{2, 1, -1, -3, -1, 2, -2, 1, 2};
    constexpr Maths::Vector3d kB{8, -11, -3};
    EXPECT_TRUE(Maths::approxEqual(Maths::solve(kA, kB).value_or(Maths::Vector3d{}), Maths::Vector3d{2, 3, -1}));
}

TEST(MathsMatrixTests, SolveAgreesWithTheInverse)
{
    constexpr Maths::Vector4d kB{1, -2, 3, -4};
    const Maths::Vector4d x = Maths::solve(kDense, kB).value_or(Maths::Vector4d{});
    EXPECT_TRUE(Maths::approxEqual(kDense * x, kB));
    EXPECT_TRUE(Maths::approxEqual(x, Maths::inverse(kDense).value_or(Maths::Matrix4d{}) * kB));
}

TEST(MathsMatrixTests, SolveOfASingularSystemIsNullopt)
{
    EXPECT_EQ(Maths::solve(Maths::Matrix2d{1, 2, 2, 4}, Maths::Vector2d{1, 2}), std::nullopt);
    EXPECT_EQ(Maths::solve(Maths::Matrix2d{}, Maths::Vector2d{}), std::nullopt);
}

TEST(MathsMatrixTests, SolveWithANonFiniteValueIsNullopt)
{
    EXPECT_EQ(Maths::solve(Maths::Matrix2d::identity(), Maths::Vector2d{kInfinity, 0}), std::nullopt);
    EXPECT_EQ(Maths::solve(Maths::Matrix2d::identity(), Maths::Vector2d{kNaN, 0}), std::nullopt);
    EXPECT_EQ(Maths::solve(Maths::Matrix2d{kNaN, 0, 0, 1}, Maths::Vector2d{1, 1}), std::nullopt);
}

TEST(MathsMatrixTests, SolveThatOverflowsIsNullopt)
{
    constexpr Maths::Matrix2d kSmallPivot{1e-5, 0, 0, 1};
    EXPECT_EQ(Maths::solve(kSmallPivot, Maths::Vector2d{1e305, 0}), std::nullopt);
}
