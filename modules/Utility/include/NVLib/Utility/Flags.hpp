/// @file
/// @brief Type-safe flags over an `enum class`: Utility::Flags, and NVLIB_ENABLE_FLAGS for `|` and `~`.
#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <type_traits>
#include <utility>

namespace NVLib::Utility {

    /// A scoped enum with an unsigned underlying type, whose values are masks (1, 2, 4…), not bit indexes.
    template <typename E>
    concept FlagEnum = std::is_scoped_enum_v<E> && std::unsigned_integral<std::underlying_type_t<E>>;

    /// A set of flags of `E`, as small and fast as its integer. Flags of two enums never mix, nor do flags and integers:
    /// ```cpp
    /// enum class Permission : std::uint8_t { Read = 1, Write = 2, Execute = 4 };
    /// NVLIB_ENABLE_FLAGS(Permission)
    ///
    /// void open(std::string_view path, Flags<Permission> permissions);
    /// open("save.dat", Permission::Read | Permission::Write);
    /// ```
    template <FlagEnum E>
    class Flags final {
    public:
        /// The underlying integer type.
        using Raw = std::underlying_type_t<E>;

        /// The empty set.
        constexpr Flags() noexcept = default;

        /// A set of one flag. Implicit, so a function that takes Flags accepts a single flag.
        constexpr Flags(E flag) noexcept : _bits(std::to_underlying(flag)) {}   // NOLINT(google-explicit-constructor): a flag is a set of one

        /// A set of several flags, without NVLIB_ENABLE_FLAGS: `Flags{Permission::Read, Permission::Write}`.
        constexpr Flags(std::initializer_list<E> flags) noexcept
        {
            for (const E flag : flags)
                set(flag);
        }

        /// The set of `bits`, such as the result of a C API. Bits that name no flag are kept.
        [[nodiscard]] static constexpr Flags fromRaw(Raw bits) noexcept
        {
            Flags flags;
            flags._bits = bits;
            return flags;
        }

        /// The bits of the set, for a C API or a file.
        [[nodiscard]] constexpr Raw raw() const noexcept { return _bits; }

        /// Whether the set has every flag of `flags`; true when `flags` is empty.
        [[nodiscard]] constexpr bool has(Flags flags) const noexcept { return (_bits & flags._bits) == flags._bits; }

        /// Whether the set has at least one flag of `flags`; false when `flags` is empty.
        [[nodiscard]] constexpr bool hasAny(Flags flags) const noexcept { return (_bits & flags._bits) != 0; }

        /// Whether the set has no flag.
        [[nodiscard]] constexpr bool empty() const noexcept { return _bits == 0; }

        /// Whether the set is not empty: `if (flags & Permission::Write)`.
        [[nodiscard]] constexpr explicit operator bool() const noexcept { return !empty(); }

        /// Adds `flags`, and returns `*this` for chaining.
        constexpr Flags& set(Flags flags) noexcept { return *this |= flags; }

        /// Removes `flags`, ignoring absent ones, and returns `*this` for chaining.
        constexpr Flags& clear(Flags flags) noexcept { return *this &= ~flags; }

        /// Flips each flag of `flags`, and returns `*this` for chaining.
        constexpr Flags& toggle(Flags flags) noexcept { return *this ^= flags; }

        /// @name Operators
        /// Union `|`, intersection `&` and symmetric difference `^`. `~` flips every bit, unnamed ones included: use it to
        /// remove, `flags & ~Permission::Write`.
        /// @{

        constexpr Flags& operator|=(Flags flags) noexcept
        {
            _bits = static_cast<Raw>(_bits | flags._bits);
            return *this;
        }

        constexpr Flags& operator&=(Flags flags) noexcept
        {
            _bits = static_cast<Raw>(_bits & flags._bits);
            return *this;
        }

        constexpr Flags& operator^=(Flags flags) noexcept
        {
            _bits = static_cast<Raw>(_bits ^ flags._bits);
            return *this;
        }

        [[nodiscard]] friend constexpr Flags operator|(Flags left, Flags right) noexcept { return left |= right; }
        [[nodiscard]] friend constexpr Flags operator&(Flags left, Flags right) noexcept { return left &= right; }
        [[nodiscard]] friend constexpr Flags operator^(Flags left, Flags right) noexcept { return left ^= right; }
        [[nodiscard]] friend constexpr Flags operator~(Flags flags) noexcept { return fromRaw(static_cast<Raw>(~flags._bits)); }

        [[nodiscard]] friend constexpr bool operator==(Flags left, Flags right) noexcept = default;

        /// @}

    private:
        Raw _bits = 0;
    };
}

/// Hashes a set by its bits, so that it can be the key of a `std::unordered_map`.
template <NVLib::Utility::FlagEnum E>
struct std::hash<NVLib::Utility::Flags<E>> {
    [[nodiscard]] std::size_t operator()(NVLib::Utility::Flags<E> flags) const noexcept
    {
        return std::hash<typename NVLib::Utility::Flags<E>::Raw>{}(flags.raw());
    }
};

// NOLINTBEGIN(bugprone-macro-parentheses): the macro is two functions, not an expression

/// Defines `|` and `~` on `Enum`, returning a `Flags<Enum>`: `Permission::Read | Permission::Write`. Write it after the enum, in
/// its namespace, without a semicolon; for an enum nested in a class, after the class: `NVLIB_ENABLE_FLAGS(Window::Style)`.
#define NVLIB_ENABLE_FLAGS(Enum)                                                                                                                            \
    [[nodiscard]] constexpr ::NVLib::Utility::Flags<Enum> operator|(Enum left, Enum right) noexcept { return ::NVLib::Utility::Flags<Enum>(left) | right; } \
    [[nodiscard]] constexpr ::NVLib::Utility::Flags<Enum> operator~(Enum flag) noexcept { return ~::NVLib::Utility::Flags<Enum>(flag); }

// NOLINTEND(bugprone-macro-parentheses)
