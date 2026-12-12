/// @file
/// @brief The transform matrices of 2D and 3D graphics and robotics: translation, scaling, shearing, rotations, view and projections.
///
/// The conventions, the same everywhere:
/// - right-handed: x right, y up, z toward the viewer; a positive angle turns counterclockwise when its axis points at you;
/// - column vectors: `m * v`, so `a * b` applies `b` first: `translation(t) * rotationZ(a)` turns, then moves;
/// - angles in radians (see toRadians());
/// - homogeneous coordinates: 3×3 matrices for 2D, 4×4 for 3D; Matrix is row-major, so upload `transposed(m)` to OpenGL;
/// - the camera of lookAt() looks down -z, and the projections map its view to clip space with the depth range of ClipDepth.
#pragma once

#include <NVLib/Maths/Box.hpp>
#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Constants.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace NVLib::Maths {

    /// The depth range of clip space, where a projection maps the near and the far planes.
    enum class ClipDepth : std::uint8_t {
        MinusOneToOne,   ///< Near at -1, far at 1: OpenGL.
        ZeroToOne,       ///< Near at 0, far at 1: Vulkan, Direct3D, Metal (Vulkan also needs y flipped: `m[1, 1] = -m[1, 1]`).
    };

    /// A perspective projection, for perspective(): `{.fovY = toRadians(60.0), .aspect = 16.0 / 9, .nearPlane = 0.1, .farPlane = 100}`.
    template <std::floating_point T>
    struct Perspective {
        T fovY;                                    ///< The vertical field of view, in radians, in (0, π).
        T aspect;                                  ///< Width / height, above 0.
        T nearPlane;                               ///< The distance of the near plane, above 0 (not `near`: a macro of `<windows.h>`).
        T farPlane;                                ///< The distance of the far plane, finite and beyond the near plane.
        ClipDepth depth = ClipDepth::MinusOneToOne;   ///< Where the near and far planes land.
    };

    /// An orthographic projection, for orthographic(): the visible volume, x from left to right, y from bottom to top,
    /// and z from the near to the far distance in front of the camera, as `glOrtho()`.
    template <std::floating_point T>
    struct Orthographic {
        Box<T, 3> volume;                          ///< `{{left, bottom, near}, {right, top, far}}`.
        ClipDepth depth = ClipDepth::MinusOneToOne;   ///< Where the near and far planes land.
    };

    /// The shear factors of shearing(), each 0 by default: `xy` adds `xy × y` to x, `zx` adds `zx × x` to z, and so on.
    template <Arithmetic T>
    struct Shear {
        T xy{};   ///< x += xy × y.
        T xz{};   ///< x += xz × z.
        T yx{};   ///< y += yx × x.
        T yz{};   ///< y += yz × z.
        T zx{};   ///< z += zx × x.
        T zy{};   ///< z += zy × y.
    };

    /// @name Affine transforms
    /// In N dimensions, as (N + 1)×(N + 1) homogeneous matrices: 3×3 from a `Vector2`, 4×4 from a `Vector3`. `constexpr`.
    /// @{

    /// The translation by `offset`: `translation(Vector3d{1, 2, 3})` moves every point by (1, 2, 3) and leaves directions alone.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> translation(const Vector<T, N>& offset) noexcept
    {
        Matrix<T, N + 1, N + 1> result = Matrix<T, N + 1, N + 1>::identity();
        for (std::size_t i = 0; i < N; ++i)
            result[i, N] = offset.components[i];
        return result;
    }

    /// The scaling by `factors` along each axis: `scaling(Vector2d{2, 2})` doubles every size; a negative factor mirrors.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> scaling(const Vector<T, N>& factors) noexcept
    {
        Matrix<T, N + 1, N + 1> result = Matrix<T, N + 1, N + 1>::identity();
        for (std::size_t i = 0; i < N; ++i)
            result[i, i] = factors.components[i];
        return result;
    }

    /// The 3D shearing by `factors`: `shearing(Shear<double>{.xy = 0.5})` slants x by half of y.
    template <Arithmetic T>
    [[nodiscard]] constexpr Matrix<T, 4, 4> shearing(const Shear<T>& factors) noexcept
    {
        Matrix<T, 4, 4> result = Matrix<T, 4, 4>::identity();
        result[0, 1] = factors.xy;
        result[0, 2] = factors.xz;
        result[1, 0] = factors.yx;
        result[1, 2] = factors.yz;
        result[2, 0] = factors.zx;
        result[2, 1] = factors.zy;
        return result;
    }

    /// @}

    /// @name Rotations
    /// Counterclockwise for a positive angle, seen with the axis pointing at you (right-hand rule).
    /// @{

    /// The 2D rotation by `radians` around the origin: `rotation(kHalfPi<double>)` turns x into y.
    template <std::floating_point T>
    [[nodiscard]] Matrix<T, 3, 3> rotation(T radians) noexcept
    {
        const T c = std::cos(radians);
        const T s = std::sin(radians);
        return {c, -s, 0,   //
                s, c, 0,    //
                0, 0, 1};
    }

    /// The 3D rotation by `radians` around the x axis: y turns into z.
    template <std::floating_point T>
    [[nodiscard]] Matrix<T, 4, 4> rotationX(T radians) noexcept
    {
        const T c = std::cos(radians);
        const T s = std::sin(radians);
        return {1, 0, 0, 0,    //
                0, c, -s, 0,   //
                0, s, c, 0,    //
                0, 0, 0, 1};
    }

    /// The 3D rotation by `radians` around the y axis: z turns into x.
    template <std::floating_point T>
    [[nodiscard]] Matrix<T, 4, 4> rotationY(T radians) noexcept
    {
        const T c = std::cos(radians);
        const T s = std::sin(radians);
        return {c, 0, s, 0,    //
                0, 1, 0, 0,    //
                -s, 0, c, 0,   //
                0, 0, 0, 1};
    }

    /// The 3D rotation by `radians` around the z axis: x turns into y.
    template <std::floating_point T>
    [[nodiscard]] Matrix<T, 4, 4> rotationZ(T radians) noexcept
    {
        const T c = std::cos(radians);
        const T s = std::sin(radians);
        return {c, -s, 0, 0,   //
                s, c, 0, 0,    //
                0, 0, 1, 0,    //
                0, 0, 0, 1};
    }

    /// The 3D rotation by `radians` around `axis`, of any length (Rodrigues' formula).
    /// `std::nullopt` when `axis` is zero or not finite.
    template <std::floating_point T>
    [[nodiscard]] std::optional<Matrix<T, 4, 4>> rotation(const Vector<T, 3>& axis, T radians) noexcept
    {
        const std::optional<Vector<T, 3>> unit = normalized(axis);
        if (!unit)
            return std::nullopt;
        const auto [x, y, z] = unit->components;
        const T c = std::cos(radians);
        const T s = std::sin(radians);
        const T t = 1 - c;
        return Matrix<T, 4, 4>{(t * x * x) + c,       (t * x * y) - (s * z), (t * x * z) + (s * y), 0,   //
                               (t * x * y) + (s * z), (t * y * y) + c,       (t * y * z) - (s * x), 0,   //
                               (t * x * z) - (s * y), (t * y * z) + (s * x), (t * z * z) + c,       0,   //
                               0,                     0,                     0,                     1};
    }

    /// @}

    /// @name Camera and projections
    /// @{

    /// The view matrix of a camera at `eye` looking at `target`, `up` pointing up on screen: the camera looks down -z, y up.
    /// `std::nullopt` when `eye == target`, when `up` is zero, or when `up` is parallel (within kDefaultTolerance) to the view.
    template <std::floating_point T>
    [[nodiscard]] std::optional<Matrix<T, 4, 4>> lookAt(const Vector<T, 3>& eye, const Vector<T, 3>& target, const Vector<T, 3>& up) noexcept
    {
        const std::optional<Vector<T, 3>> forward = normalized(target - eye);
        const std::optional<Vector<T, 3>> upUnit = normalized(up);
        if (!forward || !upUnit)
            return std::nullopt;
        const Vector<T, 3> side = cross(*forward, *upUnit);
        const T sine = length(side);   // of the angle between the view and up
        if (!(sine > kDefaultTolerance<T>))
            return std::nullopt;
        const Vector<T, 3> right = side / sine;
        const Vector<T, 3> trueUp = cross(right, *forward);
        const Vector<T, 3>& f = *forward;
        return Matrix<T, 4, 4>{right.x(),  right.y(),  right.z(),  -dot(right, eye),    //
                               trueUp.x(), trueUp.y(), trueUp.z(), -dot(trueUp, eye),   //
                               -f.x(),     -f.y(),     -f.z(),     dot(f, eye),         //
                               0,          0,          0,          1};
    }

    /// The perspective projection of `p`: things far away look smaller; transformPoint() then gives clip coordinates in
    /// [-1, 1] for x and y, and the depth of `p.depth`. `std::nullopt` when `fovY` is outside (0, π), `aspect <= 0`,
    /// `nearPlane <= 0`, `farPlane <= nearPlane`, or a value is not finite.
    template <std::floating_point T>
    [[nodiscard]] std::optional<Matrix<T, 4, 4>> perspective(const Perspective<T>& p) noexcept
    {
        const bool valid = p.fovY > 0 && p.fovY < kPi<T> && p.aspect > 0 && std::isfinite(p.aspect) && p.nearPlane > 0
                           && p.farPlane > p.nearPlane && std::isfinite(p.farPlane);
        if (!valid)
            return std::nullopt;
        const T focal = 1 / std::tan(p.fovY / 2);
        const T depth = p.nearPlane - p.farPlane;
        Matrix<T, 4, 4> result;
        result[0, 0] = focal / p.aspect;
        result[1, 1] = focal;
        result[3, 2] = -1;
        if (p.depth == ClipDepth::MinusOneToOne) {
            result[2, 2] = (p.farPlane + p.nearPlane) / depth;
            result[2, 3] = 2 * p.farPlane * p.nearPlane / depth;
        } else {
            result[2, 2] = p.farPlane / depth;
            result[2, 3] = p.farPlane * p.nearPlane / depth;
        }
        if (!detail::largestMagnitude(result))   // an overflow
            return std::nullopt;
        return result;
    }

    /// The orthographic projection of `o`: sizes do not change with the distance; the volume maps to clip coordinates in
    /// [-1, 1] for x and y, and the depth of `o.depth`. `std::nullopt` for a flat, empty or non-finite volume.
    template <std::floating_point T>
    [[nodiscard]] constexpr std::optional<Matrix<T, 4, 4>> orthographic(const Orthographic<T>& o) noexcept
    {
        const Vector<T, 3>& low = o.volume.min;
        const Vector<T, 3>& high = o.volume.max;
        for (std::size_t i = 0; i < 3; ++i)
            if (!(low.components[i] < high.components[i] && std::isfinite(low.components[i]) && std::isfinite(high.components[i])))
                return std::nullopt;
        const Vector<T, 3> extent = high - low;
        Matrix<T, 4, 4> result = Matrix<T, 4, 4>::identity();
        result[0, 0] = 2 / extent.x();
        result[1, 1] = 2 / extent.y();
        result[0, 3] = -(high.x() + low.x()) / extent.x();
        result[1, 3] = -(high.y() + low.y()) / extent.y();
        if (o.depth == ClipDepth::MinusOneToOne) {
            result[2, 2] = -2 / extent.z();
            result[2, 3] = -(high.z() + low.z()) / extent.z();
        } else {
            result[2, 2] = -1 / extent.z();
            result[2, 3] = -low.z() / extent.z();
        }
        if (!detail::largestMagnitude(result))   // an overflow
            return std::nullopt;
        return result;
    }

    /// @}

    /// @name Applying a transform
    /// @{

    /// `point` moved by the homogeneous `m` (w = 1), then divided by w, so projections work too:
    /// `transformPoint(translation(Vector3d{1, 2, 3}), Vector3d{})` is `{1, 2, 3}`. `std::nullopt` when w becomes 0.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] constexpr std::optional<Vector<T, N>> transformPoint(const Matrix<T, N + 1, N + 1>& m, const Vector<T, N>& point) noexcept
    {
        Vector<T, N> result;
        T w = m[N, N];
        for (std::size_t col = 0; col < N; ++col)
            w += m[N, col] * point.components[col];
        if (w == 0)
            return std::nullopt;
        for (std::size_t row = 0; row < N; ++row) {
            T sum = m[row, N];
            for (std::size_t col = 0; col < N; ++col)
                sum += m[row, col] * point.components[col];
            result.components[row] = sum / w;
        }
        return result;
    }

    /// `direction` turned and scaled by `m`, without its translation (w = 0): for velocities, normals of a rigid transform, axes.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Vector<T, N> transformDirection(const Matrix<T, N + 1, N + 1>& m, const Vector<T, N>& direction) noexcept
    {
        Vector<T, N> result;
        for (std::size_t row = 0; row < N; ++row) {
            T sum{};
            for (std::size_t col = 0; col < N; ++col)
                sum = static_cast<T>(sum + (m[row, col] * direction.components[col]));
            result.components[row] = sum;
        }
        return result;
    }

    /// @}
}
