#include <NVLib/Maths/Format.hpp>

#include <NVLib/Maths/Box.hpp>
#include <NVLib/Maths/Constants.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Quaternion.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <format>
#include <iterator>
#include <limits>
#include <string>

namespace Maths = NVLib::Maths;

namespace {

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr std::int32_t kIntMin = std::numeric_limits<std::int32_t>::min();
    constexpr std::int32_t kIntMax = std::numeric_limits<std::int32_t>::max();

}

// ── Vector ───────────────────────────────────────────────────────────────────

TEST(MathsFormatTests, FormatsAVectorAsItsComponentsInParentheses)
{
    EXPECT_EQ(std::format("{}", Maths::Vector3i{1, 2, 3}), "(1, 2, 3)");
    EXPECT_EQ(std::format("{:.2f}", Maths::Vector2d{1, 2}), "(1.00, 2.00)");
    EXPECT_EQ(std::format("{}", Maths::Vector<int, 1>{5}), "(5)");
    EXPECT_EQ(std::format("{}", Maths::Vector4f{1, 2, 3, 4}), "(1, 2, 3, 4)");
}

TEST(MathsFormatTests, FormatsNegativeAndFractionalComponentsAsStdFormatDoes)
{
    EXPECT_EQ(std::format("{}", Maths::Vector2d{-1.5, 0.25}), "(-1.5, 0.25)");
    EXPECT_EQ(std::format("{}", Maths::Vector2f{0.1F, -1.5F}), "(0.1, -1.5)");   // the shortest text that reads back the float
    EXPECT_EQ(std::format("{}", Maths::Vector2i{kIntMin, kIntMax}), "(-2147483648, 2147483647)");
}

TEST(MathsFormatTests, FormatsSmallIntegersAsNumbersNotCharacters)
{
    EXPECT_EQ(std::format("{}", Maths::Vector<std::uint8_t, 2>{65, 66}), "(65, 66)");
    EXPECT_EQ(std::format("{}", Maths::Vector<std::int8_t, 2>{-1, 127}), "(-1, 127)");
}

TEST(MathsFormatTests, FormatsSpecialFloatingPointValues)
{
    EXPECT_EQ(std::format("{}", Maths::Vector3d{kNaN, kInfinity, -kInfinity}), "(nan, inf, -inf)");
    EXPECT_EQ(std::format("{}", Maths::Vector2d{-0.0, 0.0}), "(-0, 0)");
}

// ── Matrix ───────────────────────────────────────────────────────────────────

TEST(MathsFormatTests, FormatsAMatrixRowByRow)
{
    EXPECT_EQ(std::format("{:.1f}", Maths::Matrix2d::identity()), "[[1.0, 0.0], [0.0, 1.0]]");
    EXPECT_EQ(std::format("{}", Maths::Matrix2i{1, 2, 3, 4}), "[[1, 2], [3, 4]]");
    EXPECT_EQ(std::format("{}", Maths::Matrix3i::identity()), "[[1, 0, 0], [0, 1, 0], [0, 0, 1]]");
}

TEST(MathsFormatTests, FormatsMatricesOfAnyShape)
{
    EXPECT_EQ(std::format("{}", Maths::Matrix<int, 2, 3>{1, 2, 3, 4, 5, 6}), "[[1, 2, 3], [4, 5, 6]]");
    EXPECT_EQ(std::format("{}", Maths::Matrix<int, 3, 1>{1, 2, 3}), "[[1], [2], [3]]");
    EXPECT_EQ(std::format("{}", Maths::Matrix<int, 1, 3>{1, 2, 3}), "[[1, 2, 3]]");
    EXPECT_EQ(std::format("{}", Maths::Matrix<int, 1, 1>{7}), "[[7]]");
}

TEST(MathsFormatTests, AlignsTheColumnsOfAMatrixWithAWidth)
{
    EXPECT_EQ(std::format("{:>5}", Maths::Matrix2i{-1, 10, 100, -1000}), "[[   -1,    10], [  100, -1000]]");
}

// ── Box ──────────────────────────────────────────────────────────────────────

TEST(MathsFormatTests, FormatsABoxAsItsTwoCorners)
{
    EXPECT_EQ(std::format("{}", Maths::Box2i{.min = {0, 0}, .max = {1, 1}}), "[(0, 0), (1, 1)]");
    EXPECT_EQ(std::format("{:.1f}", Maths::Box3d{.min = {-1, -2, -3}, .max = {1, 2, 3}}), "[(-1.0, -2.0, -3.0), (1.0, 2.0, 3.0)]");
}

TEST(MathsFormatTests, FormatsTheEmptyBox)
{
    EXPECT_EQ(std::format("{}", Maths::Box2f::empty()), "[(inf, inf), (-inf, -inf)]");
    EXPECT_EQ(std::format("{}", Maths::Box2i::empty()), "[(2147483647, 2147483647), (-2147483648, -2147483648)]");
}

// ── Quaternion ───────────────────────────────────────────────────────────────

TEST(MathsFormatTests, FormatsAQuaternionAsWThenXYZ)
{
    EXPECT_EQ(std::format("{}", Maths::Quaterniond{}), "(1, 0, 0, 0)");
    EXPECT_EQ(std::format("{}", Maths::Quaternionf{.w = -1, .x = 0.5F, .y = 0, .z = -0.25F}), "(-1, 0.5, 0, -0.25)");
    const Maths::Quaterniond quarterTurn = Maths::fromAxisAngle(Maths::Vector3d{0, 0, 1}, Maths::kHalfPi<double>).value_or(Maths::Quaterniond{});
    EXPECT_EQ(std::format("{:.3f}", quarterTurn), "(0.707, 0.000, 0.000, 0.707)");
}

// ── The format spec ──────────────────────────────────────────────────────────

TEST(MathsFormatTests, AnEmptySpecIsTheDefaultFormat)
{
    EXPECT_EQ(std::format("{:}", Maths::Vector2d{1.5, 2}), std::format("{}", Maths::Vector2d{1.5, 2}));
}

TEST(MathsFormatTests, AppliesTheWidthAndTheAlignmentToEachElement)
{
    EXPECT_EQ(std::format("{:>4}", Maths::Vector2i{1, -2}), "(   1,   -2)");
    EXPECT_EQ(std::format("{:<4}", Maths::Vector2i{1, -2}), "(1   , -2  )");
    EXPECT_EQ(std::format("{:*^5}", Maths::Vector2i{1, -2}), "(**1**, *-2**)");
    EXPECT_EQ(std::format("{:03}", Maths::Vector2i{1, -2}), "(001, -02)");
}

TEST(MathsFormatTests, AppliesTheSignThePrecisionAndTheTypeToEachElement)
{
    EXPECT_EQ(std::format("{:+}", Maths::Vector2i{1, -2}), "(+1, -2)");
    EXPECT_EQ(std::format("{: }", Maths::Vector2i{1, -2}), "( 1, -2)");
    EXPECT_EQ(std::format("{:#x}", Maths::Vector2u{255, 16}), "(0xff, 0x10)");
    EXPECT_EQ(std::format("{:b}", Maths::Vector2u{5, 2}), "(101, 10)");
    EXPECT_EQ(std::format("{:.2e}", Maths::Vector2d{1234.5, -0.001}), "(1.23e+03, -1.00e-03)");
    EXPECT_EQ(std::format("{:.3}", Maths::Vector2d{3.14159, 2.71828}), "(3.14, 2.72)");
}

TEST(MathsFormatTests, AcceptsADynamicWidthAndPrecision)
{
    EXPECT_EQ(std::format("{:{}}", Maths::Vector2i{1, 2}, 3), "(  1,   2)");
    EXPECT_EQ(std::format("{:.{}f}", Maths::Vector2d{1, 2}, 1), "(1.0, 2.0)");
}

TEST(MathsFormatTests, WorksWithOtherArgumentsAndPositions)
{
    EXPECT_EQ(std::format("{} at {}", "player", Maths::Vector2i{3, 4}), "player at (3, 4)");
    EXPECT_EQ(std::format("{0} {0:.1f}", Maths::Vector2d{1, 2}), "(1, 2) (1.0, 2.0)");
}

// ── Outputs ──────────────────────────────────────────────────────────────────

TEST(MathsFormatTests, WritesToEveryOutputOfStdFormat)
{
    std::string text = "v = ";
    std::format_to(std::back_inserter(text), "{}", Maths::Vector2i{1, 2});
    EXPECT_EQ(text, "v = (1, 2)");

    std::string truncated(3, '.');
    const auto result = std::format_to_n(truncated.begin(), 3, "{}", Maths::Vector2i{10, 20});
    EXPECT_EQ(truncated, "(10");
    EXPECT_EQ(result.size, 8);   // the full text, "(10, 20)"

    EXPECT_EQ(std::formatted_size("{}", Maths::Matrix2i{1, 2, 3, 4}), 16U);
}

// ── Errors and types ─────────────────────────────────────────────────────────

TEST(MathsFormatTests, AnInvalidSpecForTheElementsThrowsWithVformat)
{
    // With std::format, the same strings do not compile.
    const Maths::Vector3i integers{1, 2, 3};
    EXPECT_THROW(static_cast<void>(std::vformat("{:.2f}", std::make_format_args(integers))), std::format_error);
    const Maths::Matrix2d reals = Maths::Matrix2d::identity();
    EXPECT_THROW(static_cast<void>(std::vformat("{:d}", std::make_format_args(reals))), std::format_error);
    EXPECT_THROW(static_cast<void>(std::vformat("{:z}", std::make_format_args(reals))), std::format_error);
}

TEST(MathsFormatTests, FormatsInCharOnly)
{
    static_assert(std::formattable<Maths::Vector3d, char>);
    static_assert(std::formattable<Maths::Matrix4f, char>);
    static_assert(std::formattable<Maths::Box2i, char>);
    static_assert(std::formattable<Maths::Quaterniond, char>);
    static_assert(!std::formattable<Maths::Vector3d, wchar_t>);
    static_assert(!std::formattable<Maths::Quaterniond, wchar_t>);
    SUCCEED();
}
