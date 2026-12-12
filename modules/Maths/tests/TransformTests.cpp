#include <NVLib/Maths/Transform.hpp>

#include <NVLib/Maths/Angle.hpp>
#include <NVLib/Maths/Box.hpp>
#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Constants.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <ostream>
#include <type_traits>
#include <utility>

namespace Maths = NVLib::Maths;

namespace NVLib::Maths {

    /// Prints a vector in a failed expectation, `(1, 2, 3)`, instead of its bytes; found by GoogleTest through ADL.
    template <Arithmetic T, std::size_t N>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Vector<T, N>& v, std::ostream* out)
    {
        *out << '(';
        for (std::size_t i = 0; i < N; ++i)
            *out << (i == 0 ? "" : ", ") << +v.components[i];
        *out << ')';
    }

    /// Prints a matrix in a failed expectation, `[[1, 0], [0, 1]]`.
    template <Arithmetic T, std::size_t R, std::size_t C>
    void PrintTo(   // NOLINT(readability-identifier-naming,misc-use-internal-linkage): GoogleTest's customization point, found by ADL
        const Matrix<T, R, C>& m, std::ostream* out)
    {
        *out << '[';
        for (std::size_t row = 0; row < R; ++row) {
            *out << (row == 0 ? "[" : ", [");
            for (std::size_t col = 0; col < C; ++col)
                *out << (col == 0 ? "" : ", ") << +m[row, col];
            *out << ']';
        }
        *out << ']';
    }

}

namespace {

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr double kPi = Maths::kPi<double>;
    constexpr double kHalfPi = Maths::kHalfPi<double>;
    constexpr double kQuarterPi = Maths::kQuarterPi<double>;
    constexpr double kNear = 0.5;
    constexpr double kFar = 50.0;
    constexpr double kAspect = 16.0 / 9.0;
    constexpr double kNearlyParallel = 1e-12;
    constexpr double kSomeAngle = 0.7;
    constexpr double kOtherAngle = -1.9;
    constexpr double kHalf = 0.5;
    constexpr int kDoublings = 6;   // from the near plane (0.5) to 32, before the far plane (50)

    const Maths::Vector3d kX{1, 0, 0};
    const Maths::Vector3d kY{0, 1, 0};
    const Maths::Vector3d kZ{0, 0, 1};

    /// Whether `actual` holds a vector approxEqual() to `expected`.
    template <std::size_t N>
    bool holds(const std::optional<Maths::Vector<double, N>>& actual, const Maths::Vector<double, N>& expected)
    {
        return actual.has_value() && Maths::approxEqual(actual.value_or(expected), expected);
    }

    /// Whether the upper-left 3×3 block of `m` is a rotation: orthonormal, determinant 1.
    bool isRotation(const Maths::Matrix4d& m)
    {
        Maths::Matrix3d block;
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t col = 0; col < 3; ++col)
                block[row, col] = m[row, col];
        return Maths::approxEqual(block * Maths::transposed(block), Maths::Matrix3d::identity()) && Maths::approxEqual(Maths::determinant(block), 1.0);
    }

    /// The perspective of the tests, with `depth`.
    std::optional<Maths::Matrix4d> projection(Maths::ClipDepth depth)
    {
        return Maths::perspective(Maths::Perspective<double>{.fovY = kHalfPi, .aspect = kAspect, .nearPlane = kNear, .farPlane = kFar, .depth = depth});
    }

    // ── Compile time ────────────────────────────────────────────────────────────────────────────────────────────────

    // NOLINTBEGIN(readability-magic-numbers): the expected values of compile-time checks, literal as in EXPECT_EQ
    static_assert(Maths::transformPoint(Maths::translation(Maths::Vector3d{1, 2, 3}), Maths::Vector3d{}) == Maths::Vector3d{1, 2, 3});
    static_assert(Maths::translation(Maths::Vector2i{4, 5}) == Maths::Matrix3i{1, 0, 4, 0, 1, 5, 0, 0, 1});
    static_assert(Maths::scaling(Maths::Vector3i{2, 3, 4}) == Maths::Matrix4i::diagonal(Maths::Vector4i{2, 3, 4, 1}));
    static_assert(Maths::transformDirection(Maths::translation(Maths::Vector2i{4, 5}), Maths::Vector2i{1, 1}) == Maths::Vector2i{1, 1});
    static_assert(Maths::transformDirection(Maths::scaling(Maths::Vector2i{2, -1}), Maths::Vector2i{3, 3}) == Maths::Vector2i{6, -3});
    static_assert(Maths::shearing(Maths::Shear<int>{.xy = 2}) * Maths::Vector4i{0, 1, 0, 1} == Maths::Vector4i{2, 1, 0, 1});
    static_assert(Maths::orthographic(Maths::Orthographic<double>{.volume = {.min = {-2, -1, 0}, .max = {2, 1, 10}}}).has_value());
    static_assert(Maths::translation(Maths::Vector<int, 1>{7}) == Maths::Matrix2i{1, 7, 0, 1});
    // NOLINTEND(readability-magic-numbers)

    static_assert(std::same_as<std::underlying_type_t<Maths::ClipDepth>, std::uint8_t>);
    static_assert(std::same_as<decltype(Maths::rotation(1.0F)), Maths::Matrix3f>);
    static_assert(std::same_as<decltype(Maths::translation(Maths::Vector3f{})), Maths::Matrix4f>);

    // What does not compile.
    template <typename T>
    concept Rotatable = requires(T angle) { Maths::rotationX(angle); };
    static_assert(Rotatable<double> && Rotatable<float> && !Rotatable<int>);

    template <typename M, typename V>
    concept PointTransformable = requires(M m, V v) { Maths::transformPoint(m, v); };
    static_assert(PointTransformable<Maths::Matrix4d, Maths::Vector3d> && PointTransformable<Maths::Matrix3d, Maths::Vector2d>);
    static_assert(!PointTransformable<Maths::Matrix4d, Maths::Vector2d> && !PointTransformable<Maths::Matrix4f, Maths::Vector3d>);
    static_assert(!PointTransformable<Maths::Matrix4i, Maths::Vector3i>);   // the division by w needs floating point
    static_assert(!PointTransformable<Maths::Matrix<double, 3, 4>, Maths::Vector3d>);

}

// ── Affine transforms ───────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsTransformTests, TranslationMovesPointsNotDirections)
{
    const Maths::Matrix4d move = Maths::translation(Maths::Vector3d{1, -2, 3});
    EXPECT_EQ(Maths::transformPoint(move, Maths::Vector3d{10, 10, 10}), (Maths::Vector3d{11, 8, 13}));
    EXPECT_EQ(Maths::transformDirection(move, Maths::Vector3d{10, 10, 10}), (Maths::Vector3d{10, 10, 10}));
    EXPECT_EQ(Maths::transformPoint(Maths::translation(Maths::Vector2d{1, 2}), Maths::Vector2d{3, 4}), (Maths::Vector2d{4, 6}));
}

TEST(MathsTransformTests, ScalingScalesAndMirrors)
{
    const Maths::Matrix3d scale = Maths::scaling(Maths::Vector2d{2, -1});
    EXPECT_EQ(Maths::transformPoint(scale, Maths::Vector2d{3, 4}), (Maths::Vector2d{6, -4}));
    EXPECT_EQ(Maths::scaling(Maths::Vector3d{1, 1, 1}), Maths::Matrix4d::identity());
}

TEST(MathsTransformTests, ShearingSlantsOneAxisByAnother)
{
    const Maths::Matrix4d shear = Maths::shearing(Maths::Shear<double>{.xy = 0.5, .zx = -1});
    EXPECT_EQ(Maths::transformPoint(shear, Maths::Vector3d{1, 2, 3}), (Maths::Vector3d{2, 2, 2}));
    EXPECT_EQ(Maths::shearing(Maths::Shear<double>{}), Maths::Matrix4d::identity());
}

TEST(MathsTransformTests, InverseOfATranslationIsTheOppositeTranslation)
{
    const Maths::Vector3d offset{1.5, -2, 8};
    EXPECT_TRUE(Maths::approxEqual(Maths::inverse(Maths::translation(offset)).value_or(Maths::Matrix4d{}), Maths::translation(-offset)));
}

// ── Rotations ───────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsTransformTests, RotationZTurnsXIntoY)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::rotationZ(kHalfPi) * Maths::Vector4d{1, 0, 0, 1}, Maths::Vector4d{0, 1, 0, 1}));
    EXPECT_TRUE(Maths::approxEqual(Maths::rotation(kHalfPi) * Maths::Vector3d{1, 0, 1}, Maths::Vector3d{0, 1, 1}));
}

TEST(MathsTransformTests, RotationsFollowTheRightHandRule)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(Maths::rotationX(kHalfPi), kY), kZ));   // y → z
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(Maths::rotationY(kHalfPi), kZ), kX));   // z → x
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(Maths::rotationZ(kHalfPi), kX), kY));   // x → y
}

TEST(MathsTransformTests, RotationsAreOrthonormal)
{
    EXPECT_TRUE(isRotation(Maths::rotationX(kSomeAngle)));
    EXPECT_TRUE(isRotation(Maths::rotationY(kSomeAngle)));
    EXPECT_TRUE(isRotation(Maths::rotationZ(kOtherAngle)));
    EXPECT_TRUE(isRotation(Maths::rotation(Maths::Vector3d{1, 2, -3}, kSomeAngle).value_or(Maths::Matrix4d{})));
}

TEST(MathsTransformTests, RotationsAddUp)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::rotationZ(kSomeAngle) * Maths::rotationZ(kOtherAngle), Maths::rotationZ(kSomeAngle + kOtherAngle)));
    EXPECT_TRUE(Maths::approxEqual(Maths::rotation(kSomeAngle) * Maths::rotation(-kSomeAngle), Maths::Matrix3d::identity()));
}

TEST(MathsTransformTests, RotationAroundAnAxisMatchesTheAxisRotations)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::rotation(kX, kSomeAngle).value_or(Maths::Matrix4d{}), Maths::rotationX(kSomeAngle)));
    EXPECT_TRUE(Maths::approxEqual(Maths::rotation(kY, kSomeAngle).value_or(Maths::Matrix4d{}), Maths::rotationY(kSomeAngle)));
    EXPECT_TRUE(Maths::approxEqual(Maths::rotation(kZ * 5.0, kSomeAngle).value_or(Maths::Matrix4d{}), Maths::rotationZ(kSomeAngle)));   // any length
}

TEST(MathsTransformTests, RotationLeavesItsAxisAlone)
{
    const Maths::Vector3d axis{1, 1, 1};
    const std::optional<Maths::Matrix4d> turn = Maths::rotation(axis, kOtherAngle);
    ASSERT_TRUE(turn.has_value());
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(turn.value_or(Maths::Matrix4d{}), axis), axis));
    // A third of a turn around (1, 1, 1) cycles the axes.
    const Maths::Matrix4d third = Maths::rotation(axis, 2 * kPi / 3).value_or(Maths::Matrix4d{});
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(third, kX), kY));
}

TEST(MathsTransformTests, RotationAroundNoAxisIsNullopt)
{
    EXPECT_EQ(Maths::rotation(Maths::Vector3d{}, kSomeAngle), std::nullopt);
    EXPECT_EQ(Maths::rotation(Maths::Vector3d{kNaN, 0, 1}, kSomeAngle), std::nullopt);
    EXPECT_EQ(Maths::rotation(Maths::Vector3d{kInfinity, 0, 0}, kSomeAngle), std::nullopt);
}

TEST(MathsTransformTests, CompositionAppliesTheRightMatrixFirst)
{
    // Turn a quarter around the origin, then move by (10, 0): (1, 0) → (0, 1) → (10, 1).
    const Maths::Matrix3d turnThenMove = Maths::translation(Maths::Vector2d{10, 0}) * Maths::rotation(kHalfPi);
    EXPECT_TRUE(holds(Maths::transformPoint(turnThenMove, Maths::Vector2d{1, 0}), Maths::Vector2d{10, 1}));
    const Maths::Matrix3d moveThenTurn = Maths::rotation(kHalfPi) * Maths::translation(Maths::Vector2d{10, 0});
    EXPECT_TRUE(holds(Maths::transformPoint(moveThenTurn, Maths::Vector2d{1, 0}), Maths::Vector2d{0, 11}));
}

TEST(MathsTransformTests, RotationsOfFloats)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::rotationZ(Maths::kHalfPi<float>) * Maths::Vector4f{1, 0, 0, 1}, Maths::Vector4f{0, 1, 0, 1}));
}

// ── lookAt() ────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsTransformTests, LookAtPutsTheCameraAtTheOriginLookingDownMinusZ)
{
    const Maths::Vector3d eye{3, 4, 5};
    const Maths::Vector3d target{3, 4, -5};   // 10 units ahead
    const std::optional<Maths::Matrix4d> view = Maths::lookAt(eye, target, kY);
    ASSERT_TRUE(view.has_value());
    const Maths::Matrix4d v = view.value_or(Maths::Matrix4d{});
    EXPECT_TRUE(holds(Maths::transformPoint(v, eye), Maths::Vector3d{}));
    EXPECT_TRUE(holds(Maths::transformPoint(v, target), Maths::Vector3d{0, 0, -10}));
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(v, kY), kY));   // up stays up
    EXPECT_TRUE(isRotation(v));
}

TEST(MathsTransformTests, LookAtFromTheSide)
{
    // At (5, 0, 0) looking at the origin: -x is ahead, so the world -z is on the right of the screen.
    const Maths::Matrix4d view = Maths::lookAt(Maths::Vector3d{5, 0, 0}, Maths::Vector3d{}, kY).value_or(Maths::Matrix4d{});
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(view, -kZ), kX));
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(view, -kX), -kZ));
}

TEST(MathsTransformTests, LookAtAcceptsAnUpThatIsNotPerpendicular)
{
    // Only the part of up perpendicular to the view counts.
    const Maths::Matrix4d tilted = Maths::lookAt(Maths::Vector3d{}, -kZ, Maths::Vector3d{0, 1, 1}).value_or(Maths::Matrix4d{});
    const Maths::Matrix4d straight = Maths::lookAt(Maths::Vector3d{}, -kZ, kY).value_or(Maths::Matrix4d{});
    EXPECT_TRUE(Maths::approxEqual(tilted, straight));
}

TEST(MathsTransformTests, LookAtWithoutADirectionIsNullopt)
{
    const Maths::Vector3d eye{1, 2, 3};
    EXPECT_EQ(Maths::lookAt(eye, eye, kY), std::nullopt);                             // eye == target
    EXPECT_EQ(Maths::lookAt(eye, Maths::Vector3d{}, Maths::Vector3d{}), std::nullopt);   // no up
    EXPECT_EQ(Maths::lookAt(Maths::Vector3d{}, kY * 3.0, kY), std::nullopt);           // up along the view
    EXPECT_EQ(Maths::lookAt(Maths::Vector3d{}, kY * 3.0, -kY), std::nullopt);          // up against the view
    EXPECT_EQ(Maths::lookAt(Maths::Vector3d{}, Maths::Vector3d{kNearlyParallel, 1, 0}, kY), std::nullopt);   // within the tolerance
    EXPECT_EQ(Maths::lookAt(Maths::Vector3d{kNaN, 0, 0}, Maths::Vector3d{}, kY), std::nullopt);
}

// ── perspective() ───────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsTransformTests, PerspectiveMapsTheNearAndFarPlanesToTheClipDepth)
{
    const Maths::Matrix4d gl = projection(Maths::ClipDepth::MinusOneToOne).value_or(Maths::Matrix4d{});
    EXPECT_TRUE(holds(Maths::transformPoint(gl, Maths::Vector3d{0, 0, -kNear}), Maths::Vector3d{0, 0, -1}));
    EXPECT_TRUE(holds(Maths::transformPoint(gl, Maths::Vector3d{0, 0, -kFar}), Maths::Vector3d{0, 0, 1}));
    const Maths::Matrix4d vulkan = projection(Maths::ClipDepth::ZeroToOne).value_or(Maths::Matrix4d{});
    EXPECT_TRUE(holds(Maths::transformPoint(vulkan, Maths::Vector3d{0, 0, -kNear}), Maths::Vector3d{0, 0, 0}));
    EXPECT_TRUE(holds(Maths::transformPoint(vulkan, Maths::Vector3d{0, 0, -kFar}), Maths::Vector3d{0, 0, 1}));
}

TEST(MathsTransformTests, PerspectiveMapsTheFrustumEdgesToOne)
{
    // A 90° vertical field of view: at the distance d, the top edge is at y = d, the right edge at x = d × aspect.
    for (const Maths::ClipDepth depth : {Maths::ClipDepth::MinusOneToOne, Maths::ClipDepth::ZeroToOne}) {
        const Maths::Matrix4d p = projection(depth).value_or(Maths::Matrix4d{});
        const std::optional<Maths::Vector3d> corner = Maths::transformPoint(p, Maths::Vector3d{kFar * kAspect, kFar, -kFar});
        EXPECT_TRUE(holds(corner, Maths::Vector3d{1, 1, 1}));
        const std::optional<Maths::Vector3d> nearCorner = Maths::transformPoint(p, Maths::Vector3d{-kNear * kAspect, -kNear, -kNear});
        EXPECT_TRUE(nearCorner && Maths::approxEqual(nearCorner->x(), -1.0) && Maths::approxEqual(nearCorner->y(), -1.0));
    }
}

TEST(MathsTransformTests, PerspectiveDepthGrowsWithTheDistance)
{
    const Maths::Matrix4d p = projection(Maths::ClipDepth::ZeroToOne).value_or(Maths::Matrix4d{});
    double previous = -1;
    double distance = kNear;
    for (int i = 0; i < kDoublings; ++i) {
        distance *= 2;   // beyond the near plane, where rounding can give -1e-17
        const double depth = Maths::transformPoint(p, Maths::Vector3d{0, 0, -distance}).value_or(Maths::Vector3d{}).z();
        EXPECT_GT(depth, previous) << distance;
        EXPECT_GE(depth, 0.0);
        EXPECT_LE(depth, 1.0);
        previous = depth;
    }
}

TEST(MathsTransformTests, PerspectiveWithInvalidParametersIsNullopt)
{
    const auto make = [](double fovY, double aspect, std::pair<double, double> planes) {
        return Maths::perspective(Maths::Perspective<double>{.fovY = fovY, .aspect = aspect, .nearPlane = planes.first, .farPlane = planes.second});
    };
    EXPECT_TRUE(make(kHalfPi, kAspect, {kNear, kFar}).has_value());
    EXPECT_EQ(make(0, kAspect, {kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(kPi, kAspect, {kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(-kHalfPi, kAspect, {kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(kNaN, kAspect, {kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, 0, {kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, -1, {kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, kInfinity, {kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, kAspect, {0, kFar}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, kAspect, {-kNear, kFar}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, kAspect, {kNear, kNear}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, kAspect, {kFar, kNear}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, kAspect, {kNear, kInfinity}), std::nullopt);
    EXPECT_EQ(make(kHalfPi, kAspect, {kNear, kNaN}), std::nullopt);
}

TEST(MathsTransformTests, APointInTheCameraPlaneHasNoProjection)
{
    const Maths::Matrix4d p = projection(Maths::ClipDepth::MinusOneToOne).value_or(Maths::Matrix4d{});
    EXPECT_EQ(Maths::transformPoint(p, Maths::Vector3d{1, 1, 0}), std::nullopt);   // w = -z = 0
}

// ── orthographic() ──────────────────────────────────────────────────────────────────────────────────────────────────

TEST(MathsTransformTests, OrthographicMapsTheVolumeToClipSpace)
{
    constexpr Maths::Box3d kVolume{{-4, -2, 1}, {6, 3, 11}};
    const Maths::Matrix4d gl = Maths::orthographic(Maths::Orthographic<double>{.volume = kVolume}).value_or(Maths::Matrix4d{});
    EXPECT_TRUE(holds(Maths::transformPoint(gl, Maths::Vector3d{-4, -2, -1}), Maths::Vector3d{-1, -1, -1}));   // near: z = -1
    EXPECT_TRUE(holds(Maths::transformPoint(gl, Maths::Vector3d{6, 3, -11}), Maths::Vector3d{1, 1, 1}));       // far: z = -11
    EXPECT_TRUE(holds(Maths::transformPoint(gl, Maths::Vector3d{1, 0.5, -6}), Maths::Vector3d{0, 0, 0}));      // the center
    const Maths::Matrix4d vulkan = Maths::orthographic(Maths::Orthographic<double>{.volume = kVolume, .depth = Maths::ClipDepth::ZeroToOne})
                                       .value_or(Maths::Matrix4d{});
    EXPECT_TRUE(holds(Maths::transformPoint(vulkan, Maths::Vector3d{-4, -2, -1}), Maths::Vector3d{-1, -1, 0}));
    EXPECT_TRUE(holds(Maths::transformPoint(vulkan, Maths::Vector3d{6, 3, -11}), Maths::Vector3d{1, 1, 1}));
}

TEST(MathsTransformTests, OrthographicOfAFlatOrEmptyVolumeIsNullopt)
{
    const auto make = [](const Maths::Box3d& volume) { return Maths::orthographic(Maths::Orthographic<double>{.volume = volume}); };
    EXPECT_EQ(make(Maths::Box3d{{0, 0, 0}, {0, 1, 1}}), std::nullopt);   // flat on x
    EXPECT_EQ(make(Maths::Box3d{{0, 0, 1}, {1, 1, 1}}), std::nullopt);   // flat on z
    EXPECT_EQ(make(Maths::Box3d{{0, 2, 0}, {1, 1, 1}}), std::nullopt);   // empty
    EXPECT_EQ(make(Maths::Box3d::empty()), std::nullopt);
    EXPECT_EQ(make(Maths::Box3d{{-kInfinity, 0, 0}, {1, 1, 1}}), std::nullopt);
    EXPECT_EQ(make(Maths::Box3d{{0, 0, 0}, {1, kNaN, 1}}), std::nullopt);
}

// ── transformPoint(), transformDirection() ──────────────────────────────────────────────────────────────────────────

TEST(MathsTransformTests, TransformPointDividesByW)
{
    // A matrix that halves w: every coordinate doubles.
    Maths::Matrix4d halveW = Maths::Matrix4d::identity();
    halveW[3, 3] = kHalf;
    EXPECT_EQ(Maths::transformPoint(halveW, Maths::Vector3d{1, 2, 3}), (Maths::Vector3d{2, 4, 6}));
    halveW[3, 3] = 0;
    EXPECT_EQ(Maths::transformPoint(halveW, Maths::Vector3d{1, 2, 3}), std::nullopt);
}

TEST(MathsTransformTests, TransformDirectionTurnsWithoutMoving)
{
    const Maths::Matrix4d pose = Maths::translation(Maths::Vector3d{100, 0, 0}) * Maths::rotationZ(kQuarterPi * 2);
    EXPECT_TRUE(Maths::approxEqual(Maths::transformDirection(pose, kX), kY));
    EXPECT_TRUE(holds(Maths::transformPoint(pose, kX), Maths::Vector3d{100, 1, 0}));
}

TEST(MathsTransformTests, AnglesInDegreesGoThroughToRadians)
{
    EXPECT_TRUE(Maths::approxEqual(Maths::rotationZ(Maths::toRadians(90.0)), Maths::rotationZ(kHalfPi)));
}
