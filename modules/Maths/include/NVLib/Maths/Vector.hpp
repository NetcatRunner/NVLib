/// @file
/// @brief Maths::Vector, a fixed-size vector of N components for geometry, physics and graphics: constexpr, never allocates.
#pragma once

#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Concepts.hpp>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace NVLib::Maths {

    /// A vector of `N` components of type `T`, an aggregate: `Vector3d v{1.0, 2.0, 3.0}`, `Vector{1.0, 2.0, 3.0}`, `Vector3d{}` is zero.
    /// Exactly as big as its components, trivially copyable; `auto [x, y, z] = v.components;` works.
    /// The operators work component by component, `a * b` and `a / b` included (use dot() for the dot product);
    /// both sides have the same type, so `Vector3f + Vector3d` does not compile (see vectorCast()).
    /// Integer overflow is that of `T`; an integer division by 0 is an `assert`.
    template <Arithmetic T, std::size_t N>
        requires(N >= 1)
    struct Vector {
        std::array<T, N> components{};   ///< The components, x first.

        /// @name Components
        /// `operator[]` beyond `N - 1` is an `assert`; `y()`, `z()` and `w()` exist from 2, 3 and 4 components.
        /// @{

        /// The component `index`: `v[0]` is x.
        [[nodiscard]] constexpr T& operator[](std::size_t index) noexcept
        {
            assert(index < N && "Vector: index out of range");
            return components[index];
        }

        /// The component `index`: `v[0]` is x.
        [[nodiscard]] constexpr const T& operator[](std::size_t index) const noexcept
        {
            assert(index < N && "Vector: index out of range");
            return components[index];
        }

        /// The first component, writable: `v.x() = 1;`.
        [[nodiscard]] constexpr T& x() noexcept { return components[0]; }
        /// The first component.
        [[nodiscard]] constexpr T x() const noexcept { return components[0]; }
        /// The second component, writable.
        [[nodiscard]] constexpr T& y() noexcept requires(N >= 2) { return components[1]; }
        /// The second component.
        [[nodiscard]] constexpr T y() const noexcept requires(N >= 2) { return components[1]; }
        /// The third component, writable.
        [[nodiscard]] constexpr T& z() noexcept requires(N >= 3) { return components[2]; }
        /// The third component.
        [[nodiscard]] constexpr T z() const noexcept requires(N >= 3) { return components[2]; }
        /// The fourth component, writable.
        [[nodiscard]] constexpr T& w() noexcept requires(N >= 4) { return components[3]; }
        /// The fourth component.
        [[nodiscard]] constexpr T w() const noexcept requires(N >= 4) { return components[3]; }

        /// @}

        /// @name Arithmetic, component by component
        /// @{

        /// `+v`, a copy.
        [[nodiscard]] constexpr Vector operator+() const noexcept { return *this; }

        /// `-v`, every component negated.
        [[nodiscard]] constexpr Vector operator-() const noexcept
        {
            Vector result;
            for (std::size_t i = 0; i < N; ++i)
                result.components[i] = static_cast<T>(-components[i]);
            return result;
        }

        /// Adds `other` component by component.
        constexpr Vector& operator+=(const Vector& other) noexcept
        {
            for (std::size_t i = 0; i < N; ++i)
                components[i] = static_cast<T>(components[i] + other.components[i]);
            return *this;
        }

        /// Subtracts `other` component by component.
        constexpr Vector& operator-=(const Vector& other) noexcept
        {
            for (std::size_t i = 0; i < N; ++i)
                components[i] = static_cast<T>(components[i] - other.components[i]);
            return *this;
        }

        /// Multiplies by `other` component by component (not the dot product).
        constexpr Vector& operator*=(const Vector& other) noexcept
        {
            for (std::size_t i = 0; i < N; ++i)
                components[i] = static_cast<T>(components[i] * other.components[i]);
            return *this;
        }

        /// Divides by `other` component by component; a zero integer component is an `assert`.
        constexpr Vector& operator/=(const Vector& other) noexcept
        {
            for (std::size_t i = 0; i < N; ++i) {
                if constexpr (std::integral<T>)
                    assert(other.components[i] != 0 && "Vector: integer division by zero");
                components[i] = static_cast<T>(components[i] / other.components[i]);
            }
            return *this;
        }

        /// Adds `scalar` to every component.
        constexpr Vector& operator+=(T scalar) noexcept
        {
            for (T& component : components)
                component = static_cast<T>(component + scalar);
            return *this;
        }

        /// Subtracts `scalar` from every component.
        constexpr Vector& operator-=(T scalar) noexcept
        {
            for (T& component : components)
                component = static_cast<T>(component - scalar);
            return *this;
        }

        /// Multiplies every component by `scalar`.
        constexpr Vector& operator*=(T scalar) noexcept
        {
            for (T& component : components)
                component = static_cast<T>(component * scalar);
            return *this;
        }

        /// Divides every component by `scalar`; an integer 0 is an `assert`.
        constexpr Vector& operator/=(T scalar) noexcept
        {
            if constexpr (std::integral<T>)
                assert(scalar != 0 && "Vector: integer division by zero");
            for (T& component : components)
                component = static_cast<T>(component / scalar);
            return *this;
        }

        /// `a + b`, component by component.
        [[nodiscard]] friend constexpr Vector operator+(Vector a, const Vector& b) noexcept { return a += b; }
        /// `a - b`, component by component.
        [[nodiscard]] friend constexpr Vector operator-(Vector a, const Vector& b) noexcept { return a -= b; }
        /// `a * b`, component by component (not the dot product).
        [[nodiscard]] friend constexpr Vector operator*(Vector a, const Vector& b) noexcept { return a *= b; }
        /// `a / b`, component by component.
        [[nodiscard]] friend constexpr Vector operator/(Vector a, const Vector& b) noexcept { return a /= b; }
        /// `v + scalar`, added to every component.
        [[nodiscard]] friend constexpr Vector operator+(Vector v, T scalar) noexcept { return v += scalar; }
        /// `v - scalar`, subtracted from every component.
        [[nodiscard]] friend constexpr Vector operator-(Vector v, T scalar) noexcept { return v -= scalar; }
        /// `v * scalar`, every component scaled.
        [[nodiscard]] friend constexpr Vector operator*(Vector v, T scalar) noexcept { return v *= scalar; }
        /// `scalar * v`, every component scaled.
        [[nodiscard]] friend constexpr Vector operator*(T scalar, Vector v) noexcept { return v *= scalar; }
        /// `v / scalar`, every component divided.
        [[nodiscard]] friend constexpr Vector operator/(Vector v, T scalar) noexcept { return v /= scalar; }

        /// @}

        /// Exact equality of every component; compare floating-point vectors with approxEqual().
        [[nodiscard]] friend constexpr bool operator==(const Vector&, const Vector&) noexcept = default;
    };

    /// `Vector{1.0, 2.0, 3.0}` is a `Vector<double, 3>`; the components must have the same type.
    template <Arithmetic T, std::same_as<T>... U>
    Vector(T, U...) -> Vector<T, 1 + sizeof...(U)>;

    /// @name Common vectors
    /// @{
    using Vector2f = Vector<float, 2>;           ///< 2 floats.
    using Vector3f = Vector<float, 3>;           ///< 3 floats.
    using Vector4f = Vector<float, 4>;           ///< 4 floats.
    using Vector2d = Vector<double, 2>;          ///< 2 doubles.
    using Vector3d = Vector<double, 3>;          ///< 3 doubles.
    using Vector4d = Vector<double, 4>;          ///< 4 doubles.
    using Vector2i = Vector<std::int32_t, 2>;    ///< 2 32-bit signed integers.
    using Vector3i = Vector<std::int32_t, 3>;    ///< 3 32-bit signed integers.
    using Vector4i = Vector<std::int32_t, 4>;    ///< 4 32-bit signed integers.
    using Vector2u = Vector<std::uint32_t, 2>;   ///< 2 32-bit unsigned integers.
    using Vector3u = Vector<std::uint32_t, 3>;   ///< 3 32-bit unsigned integers.
    using Vector4u = Vector<std::uint32_t, 4>;   ///< 4 32-bit unsigned integers.
    /// @}

    /// @name Products and lengths
    /// In `T`, so integer results overflow like `T`; the functions that need a square root exist for floating-point vectors only.
    /// @{

    /// The dot product: `dot(Vector3i{1, 2, 3}, Vector3i{4, 5, 6})` is 32.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr T dot(const Vector<T, N>& a, const Vector<T, N>& b) noexcept
    {
        T result{};
        for (std::size_t i = 0; i < N; ++i)
            result = static_cast<T>(result + (a.components[i] * b.components[i]));
        return result;
    }

    /// The cross product, perpendicular to both: `cross(Vector3i{1, 0, 0}, Vector3i{0, 1, 0})` is `{0, 0, 1}`.
    template <Arithmetic T>
    [[nodiscard]] constexpr Vector<T, 3> cross(const Vector<T, 3>& a, const Vector<T, 3>& b) noexcept
    {
        const auto& [ax, ay, az] = a.components;
        const auto& [bx, by, bz] = b.components;
        return {{static_cast<T>((ay * bz) - (az * by)), static_cast<T>((az * bx) - (ax * bz)), static_cast<T>((ax * by) - (ay * bx))}};
    }

    /// The z of the 3D cross product: positive when `b` turns counterclockwise from `a`, 0 when they are parallel.
    template <Arithmetic T>
    [[nodiscard]] constexpr T cross(const Vector<T, 2>& a, const Vector<T, 2>& b) noexcept
    {
        return static_cast<T>((a.x() * b.y()) - (a.y() * b.x()));
    }

    /// `v` turned by 90° counterclockwise: `perpendicular(Vector2i{1, 0})` is `{0, 1}`.
    template <Arithmetic T>
    [[nodiscard]] constexpr Vector<T, 2> perpendicular(const Vector<T, 2>& v) noexcept
    {
        return {{static_cast<T>(-v.y()), v.x()}};
    }

    /// The squared length, `dot(v, v)`, without a square root: `lengthSquared(Vector2i{3, 4})` is 25.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr T lengthSquared(const Vector<T, N>& v) noexcept
    {
        return dot(v, v);
    }

    /// The squared distance between two points: to compare distances without a square root.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr T distanceSquared(const Vector<T, N>& a, const Vector<T, N>& b) noexcept
    {
        return lengthSquared(a - b);
    }

    /// The length: `length(Vector2d{3.0, 4.0})` is 5. Infinity when the squared length overflows.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] T length(const Vector<T, N>& v) noexcept
    {
        return std::sqrt(lengthSquared(v));
    }

    /// The distance between two points.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] T distance(const Vector<T, N>& a, const Vector<T, N>& b) noexcept
    {
        return length(a - b);
    }

    /// `v` scaled to length 1, within a rounding: `normalized(Vector2d{3.0, 4.0})` is `{0.6, 0.8}`.
    /// `std::nullopt` for the zero vector and for a component infinite or NaN; exact for huge and tiny vectors too.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] std::optional<Vector<T, N>> normalized(const Vector<T, N>& v) noexcept
    {
        const T squared = lengthSquared(v);
        if (squared >= std::numeric_limits<T>::min() && squared <= std::numeric_limits<T>::max())   // the fast path, one pass
            return v / std::sqrt(squared);

        // The squared length overflows, underflows, or is 0, NaN or infinite: scale by the largest component first.
        T largest{};
        for (const T component : v.components) {
            if (!std::isfinite(component))
                return std::nullopt;
            largest = std::max(largest, std::abs(component));
        }
        if (largest == T{0})
            return std::nullopt;
        const Vector<T, N> scaled = v / largest;   // one component is ±1: its squared length is in [1, N]
        return scaled / length(scaled);
    }

    /// The angle between `a` and `b`, in radians in [0, π]: `angle(Vector2d{1, 0}, Vector2d{0, 2})` is π/2. 0 when one is zero.
    /// Precise even for nearly parallel vectors, where `std::acos` of the dot product is not.
    template <std::floating_point T, std::size_t N>
        requires(N == 2 || N == 3)
    [[nodiscard]] T angle(const Vector<T, N>& a, const Vector<T, N>& b) noexcept
    {
        if constexpr (N == 2)
            return std::atan2(std::abs(cross(a, b)), dot(a, b));
        else
            return std::atan2(length(cross(a, b)), dot(a, b));
    }

    /// The part of `v` along `onto`: `project(Vector2d{2, 3}, Vector2d{4, 0})` is `{2, 0}`. `std::nullopt` when `onto` is zero.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] constexpr std::optional<Vector<T, N>> project(const Vector<T, N>& v, const Vector<T, N>& onto) noexcept
    {
        const T squared = lengthSquared(onto);
        if (squared == T{0})
            return std::nullopt;
        return onto * (dot(v, onto) / squared);
    }

    /// `v` bounced off a surface of unit `normal`: `reflect(Vector2i{1, -1}, Vector2i{0, 1})` is `{1, 1}`.
    /// `normal` must have length 1, else the result is scaled wrong.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Vector<T, N> reflect(const Vector<T, N>& v, const Vector<T, N>& normal) noexcept
    {
        return v - (normal * static_cast<T>(2 * dot(v, normal)));
    }

    /// @}

    /// @name Component-wise helpers
    /// @{

    /// The linear interpolation from `a` (t = 0) to `b` (t = 1), exact at both ends: `lerp(a, b, 0.5)` is the middle.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] constexpr Vector<T, N> lerp(const Vector<T, N>& a, const Vector<T, N>& b, T t) noexcept
    {
        Vector<T, N> result;
        for (std::size_t i = 0; i < N; ++i)
            result.components[i] = std::lerp(a.components[i], b.components[i], t);
        return result;
    }

    /// The smallest of each component: `min(Vector2i{1, 5}, Vector2i{3, 2})` is `{1, 2}`.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Vector<T, N> min(const Vector<T, N>& a, const Vector<T, N>& b) noexcept
    {
        Vector<T, N> result;
        for (std::size_t i = 0; i < N; ++i)
            result.components[i] = std::min(a.components[i], b.components[i]);
        return result;
    }

    /// The largest of each component: `max(Vector2i{1, 5}, Vector2i{3, 2})` is `{3, 5}`.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Vector<T, N> max(const Vector<T, N>& a, const Vector<T, N>& b) noexcept
    {
        Vector<T, N> result;
        for (std::size_t i = 0; i < N; ++i)
            result.components[i] = std::max(a.components[i], b.components[i]);
        return result;
    }

    /// `v` converted to `To` by `static_cast`, which truncates from floating point to integer: `vectorCast<int>(Vector2d{1.9, -1.9})` is `{1, -1}`.
    /// A value out of the range of `To` is undefined, as with `static_cast`.
    template <Arithmetic To, Arithmetic From, std::size_t N>
    [[nodiscard]] constexpr Vector<To, N> vectorCast(const Vector<From, N>& v) noexcept
    {
        Vector<To, N> result;
        for (std::size_t i = 0; i < N; ++i)
            result.components[i] = static_cast<To>(v.components[i]);
        return result;
    }

    /// Whether every component of `a` and `b` is approxEqual() within `tolerance`.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] constexpr bool approxEqual(const Vector<T, N>& a, const Vector<T, N>& b, T tolerance = kDefaultTolerance<T>) noexcept
    {
        for (std::size_t i = 0; i < N; ++i)
            if (!approxEqual(a.components[i], b.components[i], tolerance))
                return false;
        return true;
    }

    /// @}
}
