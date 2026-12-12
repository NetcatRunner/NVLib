#include <NVLib/Maths/Box.hpp>

#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <gtest/gtest.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <list>
#include <optional>
#include <ostream>
#include <ranges>
#include <type_traits>
#include <vector>

namespace Maths = NVLib::Maths;

namespace NVLib::Maths {

    /// Prints a vector in a failed expectation, `(1, 2)`, instead of its bytes; found by GoogleTest through ADL.
    template <Arithmetic T, std::size_t N>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Vector<T, N>& v, std::ostream* out)
    {
        *out << '(';
        for (std::size_t i = 0; i < N; ++i)
            *out << (i == 0 ? "" : ", ") << +v.components[i];   // + prints a char type as a number
        *out << ')';
    }

    /// Prints a box in a failed expectation, `(0, 0) → (10, 10)`.
    template <Arithmetic T, std::size_t N>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Box<T, N>& box, std::ostream* out)
    {
        PrintTo(box.min, out);
        *out << " → ";
        PrintTo(box.max, out);
    }

}

namespace {

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr int kIntMin = std::numeric_limits<int>::min();
    constexpr int kIntMax = std::numeric_limits<int>::max();

    constexpr Maths::Box2i kSquare{{0, 0}, {10, 10}};
    constexpr Maths::Box2i kInverted{{5, 0}, {0, 10}};   // min > max on x: empty
    constexpr Maths::Box3d kCube{{-1, -1, -1}, {1, 1, 1}};

    // ── Compile time ────────────────────────────────────────────────────────────────────────────────────────────────

    // NOLINTBEGIN(readability-magic-numbers): the expected values of compile-time checks, literal as in EXPECT_EQ
    static_assert(Maths::contains(Maths::Box2i{{0, 0}, {10, 10}}, Maths::Vector2i{10, 5}));
    static_assert(Maths::intersection(Maths::Box2i{{0, 0}, {5, 5}}, Maths::Box2i{{3, 3}, {8, 8}}) == Maths::Box2i{{3, 3}, {5, 5}});
    static_assert(Maths::size(Maths::Box2i{{1, 2}, {4, 6}}) == Maths::Vector2i{3, 4});
    static_assert(Maths::center(Maths::Box2i{{0, 0}, {3, 3}}) == Maths::Vector2i{1, 1});
    static_assert(Maths::merged(Maths::Box2i::empty(), kSquare) == kSquare);
    static_assert(Maths::boundingBox(std::array{Maths::Vector2i{3, -1}, Maths::Vector2i{-2, 4}}) == Maths::Box2i{{-2, -1}, {3, 4}});
    static_assert(Maths::isEmpty(Maths::Box3f::empty()) && !Maths::isEmpty(Maths::Box3f{}));

    // The layout: two vectors, trivially copyable, an aggregate.
    static_assert(sizeof(Maths::Box3f) == 6 * sizeof(float));
    // NOLINTEND(readability-magic-numbers)
    static_assert(std::is_trivially_copyable_v<Maths::Box2d>);
    static_assert(std::is_aggregate_v<Maths::Box2i>);

    // What does not compile.
    template <typename B, typename P>
    concept Containable = requires(B box, P point) { Maths::contains(box, point); };
    static_assert(Containable<Maths::Box2i, Maths::Vector2i> && Containable<Maths::Box2i, Maths::Box2i>);
    static_assert(!Containable<Maths::Box2i, Maths::Vector2d> && !Containable<Maths::Box2i, Maths::Vector3i>);
    static_assert(!Containable<Maths::Box2f, Maths::Box2d>);

    template <typename T, std::size_t N>
    concept ValidBox = requires { typename Maths::Box<T, N>; };
    static_assert(ValidBox<int, 1> && !ValidBox<bool, 2> && !ValidBox<float, 0>);

    static_assert(Maths::PointRange<std::vector<Maths::Vector3f>> && Maths::PointRange<std::list<Maths::Vector2i>>);
    static_assert(!Maths::PointRange<std::vector<float>> && !Maths::PointRange<Maths::Vector3f>);
    static_assert(std::same_as<decltype(Maths::boundingBox(std::vector<Maths::Vector3f>{})), std::optional<Maths::Box3f>>);

}

// ── isEmpty(), size(), center() ─────────────────────────────────────────────────────────────────────────────────────

TEST(MathsBoxTests, AnInvertedAxisMakesTheBoxEmpty)
{
    EXPECT_FALSE(Maths::isEmpty(kSquare));
    EXPECT_TRUE(Maths::isEmpty(kInverted));
    EXPECT_TRUE(Maths::isEmpty(Maths::Box2i::empty()));
    EXPECT_TRUE(Maths::isEmpty(Maths::Box2d{{0, kNaN}, {1, 1}}));   // a NaN bound
}

TEST(MathsBoxTests, APointBoxIsNotEmpty)
{
    EXPECT_FALSE(Maths::isEmpty(Maths::Box2i{}));
    EXPECT_FALSE(Maths::isEmpty(Maths::Box2i{{3, 3}, {3, 3}}));
    EXPECT_EQ(Maths::size(Maths::Box2i{{3, 3}, {3, 3}}), (Maths::Vector2i{0, 0}));
}

TEST(MathsBoxTests, EmptyIsInfiniteForFloatingPoint)
{
    EXPECT_EQ(Maths::Box2d::empty(), (Maths::Box2d{{kInfinity, kInfinity}, {-kInfinity, -kInfinity}}));
    EXPECT_EQ(Maths::Box2i::empty(), (Maths::Box2i{{kIntMax, kIntMax}, {kIntMin, kIntMin}}));
}

TEST(MathsBoxTests, SizeIsZeroOnAnEmptyAxis)
{
    EXPECT_EQ(Maths::size(kSquare), (Maths::Vector2i{10, 10}));
    EXPECT_EQ(Maths::size(kInverted), (Maths::Vector2i{0, 10}));
    EXPECT_EQ(Maths::size(Maths::Box<std::uint8_t, 2>{{200, 0}, {100, 255}}), (Maths::Vector<std::uint8_t, 2>{0, 255}));
    EXPECT_EQ(Maths::size(kCube), (Maths::Vector3d{2, 2, 2}));
}

TEST(MathsBoxTests, CenterOfFloatingPointBoxes)
{
    EXPECT_EQ(Maths::center(Maths::Box2d{{0, 0}, {3, 4}}), (Maths::Vector2d{1.5, 2}));
    EXPECT_EQ(Maths::center(kCube), Maths::Vector3d{});
    constexpr double kMax = std::numeric_limits<double>::max();
    EXPECT_EQ(Maths::center(Maths::Box2d{{-kMax, kMax}, {kMax, kMax}}), (Maths::Vector2d{0, kMax}));   // no overflow
}

TEST(MathsBoxTests, CenterOfIntegerBoxesRoundsTowardMin)
{
    EXPECT_EQ(Maths::center(Maths::Box2i{{0, 0}, {3, 4}}), (Maths::Vector2i{1, 2}));
    EXPECT_EQ(Maths::center(Maths::Box2i{{-3, -4}, {0, 0}}), (Maths::Vector2i{-2, -2}));
    EXPECT_EQ(Maths::center(Maths::Box2i{{kIntMin, kIntMax}, {kIntMax, kIntMax}}), (Maths::Vector2i{-1, kIntMax}));   // no overflow
}

// ── contains() ──────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsBoxTests, ContainsAPointInside)
{
    EXPECT_TRUE(Maths::contains(kSquare, Maths::Vector2i{5, 5}));
    EXPECT_TRUE(Maths::contains(kCube, Maths::Vector3d{0.5, -0.5, 0}));
}

TEST(MathsBoxTests, TheBordersAreInside)
{
    EXPECT_TRUE(Maths::contains(kSquare, Maths::Vector2i{0, 0}));
    EXPECT_TRUE(Maths::contains(kSquare, Maths::Vector2i{10, 10}));
    EXPECT_TRUE(Maths::contains(kSquare, Maths::Vector2i{10, 5}));
    EXPECT_TRUE(Maths::contains(kSquare, Maths::Vector2i{0, 7}));
}

TEST(MathsBoxTests, APointOutsideOnOneAxisIsOutside)
{
    EXPECT_FALSE(Maths::contains(kSquare, Maths::Vector2i{11, 5}));
    EXPECT_FALSE(Maths::contains(kSquare, Maths::Vector2i{5, -1}));
    EXPECT_FALSE(Maths::contains(kCube, Maths::Vector3d{0, 0, 1.000001}));
}

TEST(MathsBoxTests, AnEmptyBoxContainsNothing)
{
    EXPECT_FALSE(Maths::contains(kInverted, Maths::Vector2i{2, 5}));
    EXPECT_FALSE(Maths::contains(Maths::Box2i::empty(), Maths::Vector2i{}));
    EXPECT_FALSE(Maths::contains(kInverted, Maths::Box2i{{2, 2}, {3, 3}}));
}

TEST(MathsBoxTests, ANaNPointIsNeverInside)
{
    EXPECT_FALSE(Maths::contains(kCube, Maths::Vector3d{0, kNaN, 0}));
}

TEST(MathsBoxTests, ContainsABox)
{
    EXPECT_TRUE(Maths::contains(kSquare, Maths::Box2i{{2, 2}, {8, 8}}));
    EXPECT_TRUE(Maths::contains(kSquare, kSquare));
    EXPECT_TRUE(Maths::contains(kSquare, Maths::Box2i{{0, 5}, {10, 5}}));   // on the borders
    EXPECT_FALSE(Maths::contains(kSquare, Maths::Box2i{{5, 5}, {11, 8}}));   // half outside
    EXPECT_FALSE(Maths::contains(Maths::Box2i{{2, 2}, {8, 8}}, kSquare));
}

TEST(MathsBoxTests, AnEmptyBoxIsNotContained)
{
    EXPECT_FALSE(Maths::contains(kSquare, kInverted));
    EXPECT_FALSE(Maths::contains(kSquare, Maths::Box2i::empty()));
}

// ── intersects(), intersection() ────────────────────────────────────────────────────────────────────────────────────

TEST(MathsBoxTests, OverlappingBoxesIntersect)
{
    constexpr Maths::Box2i kA{{0, 0}, {5, 5}};
    constexpr Maths::Box2i kB{{3, 3}, {8, 8}};
    EXPECT_TRUE(Maths::intersects(kA, kB));
    EXPECT_TRUE(Maths::intersects(kB, kA));
    EXPECT_EQ(Maths::intersection(kA, kB), (Maths::Box2i{{3, 3}, {5, 5}}));
    EXPECT_EQ(Maths::intersection(kB, kA), (Maths::Box2i{{3, 3}, {5, 5}}));
}

TEST(MathsBoxTests, TouchingBoxesIntersectWithAZeroSize)
{
    constexpr Maths::Box2i kRight{{10, 2}, {20, 8}};   // shares the edge x = 10
    EXPECT_TRUE(Maths::intersects(kSquare, kRight));
    EXPECT_EQ(Maths::intersection(kSquare, kRight), (Maths::Box2i{{10, 2}, {10, 8}}));
    constexpr Maths::Box2i kCorner{{10, 10}, {12, 12}};   // shares the corner (10, 10)
    EXPECT_EQ(Maths::intersection(kSquare, kCorner), (Maths::Box2i{{10, 10}, {10, 10}}));
}

TEST(MathsBoxTests, DisjointBoxesDoNotIntersect)
{
    constexpr Maths::Box2i kFarRight{{11, 0}, {20, 10}};
    constexpr Maths::Box2i kBelowOnly{{0, -5}, {10, -1}};   // overlaps on x, not on y
    EXPECT_FALSE(Maths::intersects(kSquare, kFarRight));
    EXPECT_FALSE(Maths::intersects(kSquare, kBelowOnly));
    EXPECT_EQ(Maths::intersection(kSquare, kFarRight), std::nullopt);
    EXPECT_EQ(Maths::intersection(kSquare, kBelowOnly), std::nullopt);
}

TEST(MathsBoxTests, AnEmptyBoxIntersectsNothing)
{
    EXPECT_FALSE(Maths::intersects(kSquare, kInverted));   // its bounds overlap kSquare, but it is empty
    EXPECT_FALSE(Maths::intersects(kInverted, kInverted));
    EXPECT_EQ(Maths::intersection(kSquare, Maths::Box2i::empty()), std::nullopt);
}

TEST(MathsBoxTests, IntersectionWithANestedBoxIsTheNestedBox)
{
    constexpr Maths::Box3d kInner{{-0.5, 0, 0}, {0.5, 0.25, 1}};
    EXPECT_EQ(Maths::intersection(kCube, kInner), kInner);
}

// ── merged(), expanded() ────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsBoxTests, MergedEnclosesBoth)
{
    constexpr Maths::Box2i kFar{{20, -5}, {30, 5}};
    EXPECT_EQ(Maths::merged(kSquare, kFar), (Maths::Box2i{{0, -5}, {30, 10}}));
    EXPECT_EQ(Maths::merged(kFar, kSquare), Maths::merged(kSquare, kFar));
    EXPECT_EQ(Maths::merged(kSquare, Maths::Box2i{{2, 2}, {3, 3}}), kSquare);
}

TEST(MathsBoxTests, MergedWithAnEmptyBoxIsTheOther)
{
    EXPECT_EQ(Maths::merged(kInverted, kSquare), kSquare);
    EXPECT_EQ(Maths::merged(kSquare, kInverted), kSquare);
    EXPECT_EQ(Maths::merged(Maths::Box2i::empty(), kSquare), kSquare);
    EXPECT_TRUE(Maths::isEmpty(Maths::merged(kInverted, Maths::Box2i::empty())));
}

TEST(MathsBoxTests, ExpandedGrowsToThePoint)
{
    EXPECT_EQ(Maths::expanded(kSquare, Maths::Vector2i{15, -3}), (Maths::Box2i{{0, -3}, {15, 10}}));
    EXPECT_EQ(Maths::expanded(kSquare, Maths::Vector2i{5, 5}), kSquare);
    EXPECT_EQ(Maths::expanded(kSquare, Maths::Vector2i{10, 0}), kSquare);
}

TEST(MathsBoxTests, ExpandedFromAnEmptyBoxIsThePoint)
{
    EXPECT_EQ(Maths::expanded(Maths::Box2i::empty(), Maths::Vector2i{7, -7}), (Maths::Box2i{{7, -7}, {7, -7}}));
    EXPECT_EQ(Maths::expanded(kInverted, Maths::Vector2i{7, -7}), (Maths::Box2i{{7, -7}, {7, -7}}));
}

TEST(MathsBoxTests, ExpandedIgnoresANaNComponent)
{
    EXPECT_EQ(Maths::expanded(kCube, Maths::Vector3d{kNaN, 5, 0}), (Maths::Box3d{{-1, -1, -1}, {1, 5, 1}}));
}

// ── boundingBox() ───────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsBoxTests, BoundingBoxOfPoints)
{
    const std::vector<Maths::Vector2d> points{{3, 1}, {-2, 4}, {0, -6}, {1, 1}};
    EXPECT_EQ(Maths::boundingBox(points), (Maths::Box2d{{-2, -6}, {3, 4}}));
}

TEST(MathsBoxTests, BoundingBoxOfOnePointIsThePoint)
{
    EXPECT_EQ(Maths::boundingBox(std::list{Maths::Vector3i{1, 2, 3}}), (Maths::Box3i{{1, 2, 3}, {1, 2, 3}}));
}

TEST(MathsBoxTests, BoundingBoxOfNothingIsNullopt)
{
    EXPECT_EQ(Maths::boundingBox(std::vector<Maths::Vector2f>{}), std::nullopt);
}

TEST(MathsBoxTests, BoundingBoxWithANaNIsNullopt)
{
    EXPECT_EQ(Maths::boundingBox(std::vector<Maths::Vector2d>{{0, 0}, {kNaN, 1}}), std::nullopt);
}

TEST(MathsBoxTests, BoundingBoxOfInfinitePoints)
{
    EXPECT_EQ(Maths::boundingBox(std::vector<Maths::Vector2d>{{kInfinity, 0}, {-kInfinity, 1}}), (Maths::Box2d{{-kInfinity, 0}, {kInfinity, 1}}));
    EXPECT_EQ(Maths::boundingBox(std::vector<Maths::Vector2d>{{kInfinity, kInfinity}}), (Maths::Box2d{{kInfinity, kInfinity}, {kInfinity, kInfinity}}));
}

TEST(MathsBoxTests, BoundingBoxOfIntegerLimits)
{
    EXPECT_EQ(Maths::boundingBox(std::vector<Maths::Vector2i>{{kIntMax, kIntMin}}), (Maths::Box2i{{kIntMax, kIntMin}, {kIntMax, kIntMin}}));
}

TEST(MathsBoxTests, BoundingBoxTakesViews)
{
    // The corners of a 4 × 3 grid, generated on the fly.
    auto corners = std::views::iota(0, 4) | std::views::transform([](int i) { return Maths::Vector2i{(i % 2) * 4, (i / 2) * 3}; });
    EXPECT_EQ(Maths::boundingBox(corners), (Maths::Box2i{{0, 0}, {4, 3}}));
    auto positive = std::views::iota(-3, 4) | std::views::filter([](int i) { return i > 0; })
                    | std::views::transform([](int i) { return Maths::Vector<int, 1>{i}; });
    EXPECT_EQ(Maths::boundingBox(positive), (Maths::Box<int, 1>{{1}, {3}}));
}

TEST(MathsBoxTests, EveryPointOfTheBoundingBoxInputIsInside)
{
    const std::vector<Maths::Vector3i> points{{4, -2, 9}, {0, 0, 0}, {-7, 3, 1}, {2, 8, -5}};
    const Maths::Box3i box = Maths::boundingBox(points).value_or(Maths::Box3i::empty());
    for (const Maths::Vector3i& point : points)
        EXPECT_TRUE(Maths::contains(box, point));
}
