/// @file
/// @brief `std::format` and `std::print` for the Maths types: vectors, matrices, boxes and quaternions, with the format spec
/// of their elements. The only Maths header that includes `<format>`.
#pragma once
// IWYU pragma: always_keep — std::format finds these formatters by itself: an include that names nothing is still used

#include <NVLib/Maths/Box.hpp>
#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Quaternion.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <format>
#include <span>
#include <string_view>

namespace NVLib::Maths::detail {

    /// The base of the formatters of the Maths types: the format spec is the one of an element (`{:.2f}` for a `double`),
    /// and every element is written with it, as `std::format` writes a `T`.
    template <Arithmetic T>
    class ElementFormatter {
    public:
        /// Reads the format spec of an element; an invalid one is a compile error with `std::format`, a `std::format_error`
        /// with `std::vformat`, as for a `T` alone.
        constexpr auto parse(std::format_parse_context& context) { return _element.parse(context); }

    protected:
        /// Writes `text` as it is.
        template <typename Context>
        static void put(std::string_view text, Context& context)
        {
            context.advance_to(std::ranges::copy(text, context.out()).out);
        }

        /// Writes `elements` with the format spec, separated by ", ": `1, 2, 3`.
        template <typename Context>
        void putElements(std::span<const T> elements, Context& context) const
        {
            for (std::size_t i = 0; i < elements.size(); ++i) {
                if (i > 0)
                    put(", ", context);
                context.advance_to(_element.format(elements[i], context));
            }
        }

        /// Writes `elements` between parentheses: `(1, 2, 3)`.
        template <typename Context>
        void putTuple(std::span<const T> elements, Context& context) const
        {
            put("(", context);
            putElements(elements, context);
            put(")", context);
        }

    private:
        std::formatter<T, char> _element;
    };

}

/// A vector as `(1, 2, 3)`, with the format spec of a component for each one: `std::format("{:.2f}", Vector2d{1, 2})` is
/// `(1.00, 2.00)`, and `{:>3}` pads each component to 3 characters. `char` only, like every Maths formatter.
template <NVLib::Maths::Arithmetic T, std::size_t N>
struct std::formatter<NVLib::Maths::Vector<T, N>, char> : NVLib::Maths::detail::ElementFormatter<T> {
    using Base = NVLib::Maths::detail::ElementFormatter<T>;

    /// Writes `vector`.
    template <typename Context>
    auto format(const NVLib::Maths::Vector<T, N>& vector, Context& context) const
    {
        Base::putTuple(vector.components, context);
        return context.out();
    }
};

/// A matrix as its rows, `[[1, 2], [3, 4]]`, with the format spec of a value for each one:
/// `std::format("{:.1f}", Matrix2d::identity())` is `[[1.0, 0.0], [0.0, 1.0]]`.
template <NVLib::Maths::Arithmetic T, std::size_t Rows, std::size_t Cols>
struct std::formatter<NVLib::Maths::Matrix<T, Rows, Cols>, char> : NVLib::Maths::detail::ElementFormatter<T> {
    using Base = NVLib::Maths::detail::ElementFormatter<T>;

    /// Writes `matrix`.
    template <typename Context>
    auto format(const NVLib::Maths::Matrix<T, Rows, Cols>& matrix, Context& context) const
    {
        const std::span<const T> values{matrix.values};
        Base::put("[", context);
        for (std::size_t row = 0; row < Rows; ++row) {
            Base::put(row == 0 ? "[" : ", [", context);
            Base::putElements(values.subspan(row * Cols, Cols), context);
            Base::put("]", context);
        }
        Base::put("]", context);
        return context.out();
    }
};

/// A box as its two corners, `[(0, 0), (1, 1)]`, with the format spec of a coordinate for each one:
/// `std::format("{}", Box2f::empty())` is `[(inf, inf), (-inf, -inf)]`.
template <NVLib::Maths::Arithmetic T, std::size_t N>
struct std::formatter<NVLib::Maths::Box<T, N>, char> : NVLib::Maths::detail::ElementFormatter<T> {
    using Base = NVLib::Maths::detail::ElementFormatter<T>;

    /// Writes `box`.
    template <typename Context>
    auto format(const NVLib::Maths::Box<T, N>& box, Context& context) const
    {
        Base::put("[", context);
        Base::putTuple(box.min.components, context);
        Base::put(", ", context);
        Base::putTuple(box.max.components, context);
        Base::put("]", context);
        return context.out();
    }
};

/// A quaternion as `(w, x, y, z)`, with the format spec of a part for each one: `std::format("{}", Quaterniond{})` is `(1, 0, 0, 0)`.
template <std::floating_point T>
struct std::formatter<NVLib::Maths::Quaternion<T>, char> : NVLib::Maths::detail::ElementFormatter<T> {
    using Base = NVLib::Maths::detail::ElementFormatter<T>;

    /// Writes `quaternion`.
    template <typename Context>
    auto format(const NVLib::Maths::Quaternion<T>& quaternion, Context& context) const
    {
        const std::array<T, 4> parts{quaternion.w, quaternion.x, quaternion.y, quaternion.z};
        Base::putTuple(parts, context);
        return context.out();
    }
};
