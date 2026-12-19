/// @file
/// @brief Utility::StrongType: distinct types over the same value, such as identifiers that cannot be swapped.
#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace NVLib::Utility {

    /// A `T` with a type of its own, at no cost: two strong types over the same `T` never convert or compare, and nothing
    /// converts implicitly from or to `T`. `Tag` is only named, never defined:
    /// ```cpp
    /// using UserId = StrongType<std::uint64_t, struct UserTag>;
    /// using OrderId = StrongType<std::uint64_t, struct OrderTag>;
    ///
    /// void cancel(UserId user, OrderId order);
    /// cancel(UserId{42}, OrderId{7});   // cancel(OrderId{7}, UserId{42}) does not compile
    /// ```
    /// It compares, orders when `T` does, and hashes when `T` does: a key of `std::map` and `std::unordered_map`. It has no
    /// arithmetic, since adding two identifiers means nothing, and no formatter: print `user.raw()`.
    template <std::regular T, typename Tag>
    class StrongType final {
    public:
        /// The type of the value.
        using Raw = T;

        /// The value-initialized `T`: 0 for a number, empty for a string.
        constexpr StrongType() = default;

        /// Holds `raw`, moved in.
        constexpr explicit StrongType(T raw) noexcept(std::is_nothrow_move_constructible_v<T>) : _raw(std::move(raw)) {}

        /// The value, for a database, a C API or a print: `std::println("{}", user.raw())`.
        /// @warning The reference lives as long as the object: `const auto& text = UserName{"alice"}.raw();` dangles.
        [[nodiscard]] constexpr const T& raw() const noexcept { return _raw; }

        /// Equal when the values are equal.
        [[nodiscard]] constexpr bool operator==(const StrongType&) const = default;

        /// Ordered like the values, when `T` is ordered.
        [[nodiscard]] constexpr auto operator<=>(const StrongType&) const
            requires std::three_way_comparable<T>
        = default;

    private:
        T _raw{};
    };
}

/// Hashes a strong type like its value, when `T` has a `std::hash`.
/// @warning Like `std::hash`, it changes with the standard library: never store or send it.
template <std::regular T, typename Tag>
    requires requires(const T& value) { std::hash<T>{}(value); }
struct std::hash<NVLib::Utility::StrongType<T, Tag>> {
    [[nodiscard]] std::size_t operator()(const NVLib::Utility::StrongType<T, Tag>& value) const noexcept { return std::hash<T>{}(value.raw()); }
};
