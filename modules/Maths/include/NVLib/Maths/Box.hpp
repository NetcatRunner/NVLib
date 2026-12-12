/// @file
/// @brief Maths::Box, an axis-aligned box (a rectangle in 2D) for hit tests, culling, layouts and collisions.
#pragma once

#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <ranges>

namespace NVLib::Maths {

    /// An axis-aligned box from `min` to `max`, both corners included: `Box2i{{0, 0}, {10, 10}}` contains `{10, 5}`.
    /// A box with `min > max` on some axis (or a NaN bound) is empty: it contains nothing and intersects nothing.
    /// `Box2i{}` is the point at the origin, not an empty box: start from `Box2i::empty()` to grow a box point by point.
    template <Arithmetic T, std::size_t N>
        requires(N >= 1)
    struct Box {
        Vector<T, N> min;   ///< The smallest corner.
        Vector<T, N> max;   ///< The largest corner.

        /// The empty box, from +∞ to -∞ (or the limits of an integer type): merged() and expanded() treat it as nothing.
        [[nodiscard]] static constexpr Box empty() noexcept
        {
            constexpr T kHighest = std::numeric_limits<T>::has_infinity ? std::numeric_limits<T>::infinity() : std::numeric_limits<T>::max();
            constexpr T kLowest = std::numeric_limits<T>::has_infinity ? -std::numeric_limits<T>::infinity() : std::numeric_limits<T>::lowest();
            Box result;
            result.min.components.fill(kHighest);
            result.max.components.fill(kLowest);
            return result;
        }

        /// Exact equality of both corners.
        [[nodiscard]] friend constexpr bool operator==(const Box&, const Box&) noexcept = default;
    };

    /// @name Common boxes
    /// @{
    using Box2f = Box<float, 2>;          ///< A rectangle of floats.
    using Box3f = Box<float, 3>;          ///< A box of floats.
    using Box2d = Box<double, 2>;         ///< A rectangle of doubles.
    using Box3d = Box<double, 3>;         ///< A box of doubles.
    using Box2i = Box<std::int32_t, 2>;   ///< A rectangle of 32-bit signed integers, such as pixels.
    using Box3i = Box<std::int32_t, 3>;   ///< A box of 32-bit signed integers, such as voxels.
    /// @}

    /// @name Measures
    /// @{

    /// Whether `box` is empty: `min > max`, or a NaN bound, on some axis. A box of zero size is not empty.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr bool isEmpty(const Box<T, N>& box) noexcept
    {
        for (std::size_t i = 0; i < N; ++i)
            if (!(box.min.components[i] <= box.max.components[i]))
                return true;
        return false;
    }

    /// The size on each axis, `max - min`, and 0 on an empty axis: `size(Box2i{{1, 2}, {4, 6}})` is `{3, 4}`.
    /// A size that does not fit in `T` overflows like `T`.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Vector<T, N> size(const Box<T, N>& box) noexcept
    {
        Vector<T, N> result;
        for (std::size_t i = 0; i < N; ++i)
            if (box.min.components[i] <= box.max.components[i])
                result.components[i] = static_cast<T>(box.max.components[i] - box.min.components[i]);
        return result;
    }

    /// The center, without overflow (`std::midpoint`): `center(Box2d{{0, 0}, {3, 4}})` is `{1.5, 2}`.
    /// An integer center is rounded toward `min`: `center(Box2i{{0, 0}, {3, 3}})` is `{1, 1}`.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Vector<T, N> center(const Box<T, N>& box) noexcept
    {
        Vector<T, N> result;
        for (std::size_t i = 0; i < N; ++i)
            result.components[i] = std::midpoint(box.min.components[i], box.max.components[i]);
        return result;
    }

    /// @}

    /// @name Tests
    /// The bounds are closed: a point on the border is inside, and boxes that touch intersect.
    /// @{

    /// Whether `point` is inside `box`, borders included; never for an empty box or a NaN component.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr bool contains(const Box<T, N>& box, const Vector<T, N>& point) noexcept
    {
        for (std::size_t i = 0; i < N; ++i)
            if (!(box.min.components[i] <= point.components[i] && point.components[i] <= box.max.components[i]))
                return false;
        return true;
    }

    /// Whether `other` is entirely inside `box`, borders included; false when either is empty.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr bool contains(const Box<T, N>& box, const Box<T, N>& other) noexcept
    {
        return !isEmpty(other) && contains(box, other.min) && contains(box, other.max);
    }

    /// Whether `a` and `b` share at least one point: boxes that only touch intersect. False when either is empty.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr bool intersects(const Box<T, N>& a, const Box<T, N>& b) noexcept
    {
        if (isEmpty(a) || isEmpty(b))
            return false;
        for (std::size_t i = 0; i < N; ++i)
            if (b.max.components[i] < a.min.components[i] || a.max.components[i] < b.min.components[i])
                return false;
        return true;
    }

    /// @}

    /// @name Combinations
    /// @{

    /// The box that `a` and `b` share, of zero size where they touch: `std::nullopt` when they do not intersect.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr std::optional<Box<T, N>> intersection(const Box<T, N>& a, const Box<T, N>& b) noexcept
    {
        if (!intersects(a, b))
            return std::nullopt;
        return Box<T, N>{.min = Maths::max(a.min, b.min), .max = Maths::min(a.max, b.max)};
    }

    /// The smallest box around `a` and `b`; an empty box adds nothing: `merged(Box2i::empty(), b)` is `b`.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Box<T, N> merged(const Box<T, N>& a, const Box<T, N>& b) noexcept
    {
        if (isEmpty(a))
            return b;
        if (isEmpty(b))
            return a;
        return {.min = Maths::min(a.min, b.min), .max = Maths::max(a.max, b.max)};
    }

    /// The smallest box around `box` and `point`; the box of the point alone when `box` is empty.
    /// A NaN component adds nothing on its axis.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr Box<T, N> expanded(const Box<T, N>& box, const Vector<T, N>& point) noexcept
    {
        if (isEmpty(box))
            return {.min = point, .max = point};
        return {.min = Maths::min(box.min, point), .max = Maths::max(box.max, point)};
    }

    namespace detail {

        template <typename V>
        struct BoxOf {};

        /// The box type of the points `Vector<T, N>`.
        template <Arithmetic T, std::size_t N>
        struct BoxOf<Vector<T, N>> {
            using Type = Box<T, N>;
        };

    }

    /// A range of points, `Vector<T, N>`s: `std::vector<Vector2f>`, `std::array<Vector3i, 8>`, a view…
    template <typename R>
    concept PointRange = std::ranges::input_range<R> && requires { typename detail::BoxOf<std::ranges::range_value_t<R>>::Type; };

    /// The smallest box around every point of `points`, in one pass, views included.
    /// `std::nullopt` for an empty range, or when a point has a NaN component.
    template <PointRange R>
    [[nodiscard]] constexpr std::optional<typename detail::BoxOf<std::ranges::range_value_t<R>>::Type> boundingBox(
        R&& points)   // NOLINT(cppcoreguidelines-missing-std-forward): the range is only iterated, like the std::ranges algorithms
    {
        using Result = detail::BoxOf<std::ranges::range_value_t<R>>::Type;
        Result result = Result::empty();
        for (const auto& point : points) {
            for (const auto component : point.components)
                if constexpr (std::floating_point<decltype(component)>)
                    if (std::isnan(component))
                        return std::nullopt;
            result = expanded(result, point);
        }
        if (isEmpty(result))
            return std::nullopt;
        return result;
    }

    /// @}
}
