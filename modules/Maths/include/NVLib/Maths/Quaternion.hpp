/// @file
/// @brief Maths::Quaternion, for 3D rotations that compose without drift, interpolate smoothly and have no gimbal lock.
///
/// The conventions of Transform.hpp: right-handed, a positive angle turns counterclockwise around an axis pointing at you,
/// radians, and `a * b` applies `b` first.
#pragma once

#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>

namespace NVLib::Maths {

    /// A quaternion `w + xi + yj + zk`, an aggregate in the order w, x, y, z: `Quaterniond{}` is the identity, no rotation.
    /// A rotation is a unit quaternion, as fromAxisAngle() gives; `q` and `-q` are the same rotation (see sameRotation()).
    template <std::floating_point T>
    struct Quaternion {
        T w = 1;   ///< The real part: cos(angle / 2) for a rotation.
        T x = 0;   ///< The i part: sin(angle / 2) × axis x.
        T y = 0;   ///< The j part: sin(angle / 2) × axis y.
        T z = 0;   ///< The k part: sin(angle / 2) × axis z.

        /// The composition, `b` first, then `a` (the Hamilton product): `fromAxisAngle(z, a) * fromAxisAngle(z, b)` turns by a + b.
        [[nodiscard]] friend constexpr Quaternion operator*(const Quaternion& a, const Quaternion& b) noexcept
        {
            return {(a.w * b.w) - (a.x * b.x) - (a.y * b.y) - (a.z * b.z),   //
                    (a.w * b.x) + (a.x * b.w) + (a.y * b.z) - (a.z * b.y),   //
                    (a.w * b.y) - (a.x * b.z) + (a.y * b.w) + (a.z * b.x),   //
                    (a.w * b.z) + (a.x * b.y) - (a.y * b.x) + (a.z * b.w)};
        }

        /// `-q`, every component negated: the same rotation, the other way round the 4D sphere.
        [[nodiscard]] constexpr Quaternion operator-() const noexcept { return {-w, -x, -y, -z}; }

        /// Exact equality of every component; `q` and `-q` differ here, see sameRotation().
        [[nodiscard]] friend constexpr bool operator==(const Quaternion&, const Quaternion&) noexcept = default;
    };

    using Quaternionf = Quaternion<float>;    ///< A quaternion of floats.
    using Quaterniond = Quaternion<double>;   ///< A quaternion of doubles.

    /// @name Construction
    /// @{

    /// The rotation by `radians` around `axis`, of any length: `fromAxisAngle(Vector3d{0, 0, 1}, kHalfPi<double>)` turns x into y.
    /// `std::nullopt` when `axis` is zero or not finite.
    template <std::floating_point T>
    [[nodiscard]] std::optional<Quaternion<T>> fromAxisAngle(const Vector<T, 3>& axis, T radians) noexcept
    {
        const std::optional<Vector<T, 3>> unit = normalized(axis);
        if (!unit)
            return std::nullopt;
        const T half = radians / 2;
        const T s = std::sin(half);
        return Quaternion<T>{std::cos(half), s * unit->x(), s * unit->y(), s * unit->z()};
    }

    /// @}

    /// @name Measures
    /// @{

    /// The conjugate, `{w, -x, -y, -z}`: the opposite rotation of a unit quaternion.
    template <std::floating_point T>
    [[nodiscard]] constexpr Quaternion<T> conjugate(const Quaternion<T>& q) noexcept
    {
        return {q.w, -q.x, -q.y, -q.z};
    }

    /// The 4D dot product: ±1 for the same rotation, 0 for rotations half a turn apart.
    template <std::floating_point T>
    [[nodiscard]] constexpr T dot(const Quaternion<T>& a, const Quaternion<T>& b) noexcept
    {
        return (a.w * b.w) + (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
    }

    /// The squared length, `dot(q, q)`: 1 for a rotation.
    template <std::floating_point T>
    [[nodiscard]] constexpr T lengthSquared(const Quaternion<T>& q) noexcept
    {
        return dot(q, q);
    }

    /// The length: 1 for a rotation.
    template <std::floating_point T>
    [[nodiscard]] T length(const Quaternion<T>& q) noexcept
    {
        return std::sqrt(lengthSquared(q));
    }

    /// `q` scaled to length 1, a rotation, as Vector's normalized(): to remove the drift of many compositions.
    /// `std::nullopt` for the zero quaternion or a component infinite or NaN.
    template <std::floating_point T>
    [[nodiscard]] std::optional<Quaternion<T>> normalized(const Quaternion<T>& q) noexcept
    {
        return normalized(Vector<T, 4>{q.w, q.x, q.y, q.z}).transform([](const Vector<T, 4>& unit) {
            const auto& [w, x, y, z] = unit.components;
            return Quaternion<T>{w, x, y, z};
        });
    }

    /// The inverse, such that `q * *inverse(q)` is the identity: the conjugate for a rotation.
    /// `std::nullopt` for the zero quaternion, a non-finite component, or a squared length that overflows or underflows.
    template <std::floating_point T>
    [[nodiscard]] constexpr std::optional<Quaternion<T>> inverse(const Quaternion<T>& q) noexcept
    {
        const T squared = lengthSquared(q);
        if (!(squared >= std::numeric_limits<T>::min() && squared <= std::numeric_limits<T>::max()))
            return std::nullopt;
        return Quaternion<T>{q.w / squared, -q.x / squared, -q.y / squared, -q.z / squared};
    }

    /// @}

    /// @name Applying a rotation
    /// `q` must be a unit quaternion: normalize one built by hand.
    /// @{

    /// `v` turned by `q`: `rotate(*fromAxisAngle(Vector3d{0, 0, 1}, kHalfPi<double>), Vector3d{1, 0, 0})` is `{0, 1, 0}`.
    template <std::floating_point T>
    [[nodiscard]] constexpr Vector<T, 3> rotate(const Quaternion<T>& q, const Vector<T, 3>& v) noexcept
    {
        // v + 2w (u × v) + 2 u × (u × v), with u the vector part: two cross products instead of two quaternion products.
        const Vector<T, 3> u{q.x, q.y, q.z};
        const Vector<T, 3> twice = cross(u, v) * T{2};
        return v + (twice * q.w) + cross(u, twice);
    }

    /// The 3×3 rotation matrix of `q`, for `m * v`.
    template <std::floating_point T>
    [[nodiscard]] constexpr Matrix<T, 3, 3> toMatrix(const Quaternion<T>& q) noexcept
    {
        const T xx = q.x * q.x;
        const T yy = q.y * q.y;
        const T zz = q.z * q.z;
        const T xy = q.x * q.y;
        const T xz = q.x * q.z;
        const T yz = q.y * q.z;
        const T wx = q.w * q.x;
        const T wy = q.w * q.y;
        const T wz = q.w * q.z;
        return {1 - (2 * (yy + zz)), 2 * (xy - wz),       2 * (xz + wy),         //
                2 * (xy + wz),       1 - (2 * (xx + zz)), 2 * (yz - wx),         //
                2 * (xz - wy),       2 * (yz + wx),       1 - (2 * (xx + yy))};
    }

    /// The 4×4 homogeneous rotation matrix of `q`, to compose with translation() and the other transforms.
    template <std::floating_point T>
    [[nodiscard]] constexpr Matrix<T, 4, 4> rotation(const Quaternion<T>& q) noexcept
    {
        const Matrix<T, 3, 3> m = toMatrix(q);
        Matrix<T, 4, 4> result = Matrix<T, 4, 4>::identity();
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t col = 0; col < 3; ++col)
                result[row, col] = m[row, col];
        return result;
    }

    /// @}

    /// @name Interpolation and comparison
    /// @{

    /// The rotation a fraction `t` of the way from `a` to `b`, at a constant angular speed, by the shortest path:
    /// `slerp(a, b, 0.5)` is halfway. Exactly `a` at `t = 0` and `b` at `t = 1`; `a` and `b` must be unit quaternions.
    template <std::floating_point T>
    [[nodiscard]] Quaternion<T> slerp(const Quaternion<T>& a, const Quaternion<T>& b, T t) noexcept
    {
        if (t == 0)
            return a;
        if (t == 1)
            return b;
        Quaternion<T> end = b;
        T cosine = dot(a, b);
        if (cosine < 0) {   // -b is the same rotation, and the shorter way
            end = -b;
            cosine = -cosine;
        }
        constexpr T kNearlyParallel = T{9995} / T{10000};
        T weightA = 1 - t;
        T weightB = t;
        if (cosine < kNearlyParallel) {   // else sin(angle) is too small to divide by: a normalized lerp is as good
            const T angle = std::acos(cosine);
            const T sine = std::sin(angle);
            weightA = std::sin((1 - t) * angle) / sine;
            weightB = std::sin(t * angle) / sine;
        }
        const Quaternion<T> mixed{(weightA * a.w) + (weightB * end.w), (weightA * a.x) + (weightB * end.x),
                                  (weightA * a.y) + (weightB * end.y), (weightA * a.z) + (weightB * end.z)};
        return normalized(mixed).value_or(a);
    }

    /// Whether every component of `a` and `b` is approxEqual() within `tolerance`: `q` and `-q` differ.
    template <std::floating_point T>
    [[nodiscard]] constexpr bool approxEqual(const Quaternion<T>& a, const Quaternion<T>& b, T tolerance = kDefaultTolerance<T>) noexcept
    {
        return approxEqual(a.w, b.w, tolerance) && approxEqual(a.x, b.x, tolerance) && approxEqual(a.y, b.y, tolerance)
               && approxEqual(a.z, b.z, tolerance);
    }

    /// Whether `a` and `b` are the same rotation within `tolerance`, `q` and `-q` included.
    template <std::floating_point T>
    [[nodiscard]] constexpr bool sameRotation(const Quaternion<T>& a, const Quaternion<T>& b, T tolerance = kDefaultTolerance<T>) noexcept
    {
        return approxEqual(a, b, tolerance) || approxEqual(a, -b, tolerance);
    }

    /// @}
}
