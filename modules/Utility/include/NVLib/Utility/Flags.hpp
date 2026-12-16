/// @file
/// @brief Utility::Flags, a typed set of the values of an `enum class`, and NVLIB_ENABLE_FLAGS, which gives the enum its `|`.
#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <type_traits>
#include <utility>

namespace NVLib::Utility {

    /// An `enum class` with an unsigned underlying type, whose values are bit masks, 1, 2, 4…, not bit numbers:
    /// `enum class Permission : std::uint8_t { Read = 1, Write = 2, Execute = 4 };`.
    template <typename E>
    concept FlagEnum = std::is_scoped_enum_v<E> && std::unsigned_integral<std::underlying_type_t<E>>;

    /// A set of the values of `E`, as small and as fast as the integer it replaces. Two enums never mix, and neither do flags
    /// and integers:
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
        /// The integer behind the enum.
        using Raw = std::underlying_type_t<E>;

        /// The empty set.
        constexpr Flags() noexcept = default;

        /// The set of one flag, implicitly: a function that takes Flags accepts a single flag.
        constexpr Flags(E flag) noexcept : _bits(std::to_underlying(flag)) {}   // NOLINT(google-explicit-constructor): a flag is a set of one

        /// The set of several flags, without NVLIB_ENABLE_FLAGS: `Flags{Permission::Read, Permission::Write}`.
        constexpr Flags(std::initializer_list<E> flags) noexcept
        {
            for (const E flag : flags)
                set(flag);
        }

        /// The set of the bits of `bits`, such as the result of a C API. Those that name no value are kept.
        [[nodiscard]] static constexpr Flags fromRaw(Raw bits) noexcept
        {
            Flags flags;
            flags._bits = bits;
            return flags;
        }

        /// The bits of the set, for a C API or a file.
        [[nodiscard]] constexpr Raw raw() const noexcept { return _bits; }

        /// Whether the set has all of `flags`: always true for the empty set.
        [[nodiscard]] constexpr bool has(Flags flags) const noexcept { return (_bits & flags._bits) == flags._bits; }

        /// Whether the set has at least one of `flags`: always false for the empty set.
        [[nodiscard]] constexpr bool hasAny(Flags flags) const noexcept { return (_bits & flags._bits) != 0; }

        /// Whether the set has no flag.
        [[nodiscard]] constexpr bool empty() const noexcept { return _bits == 0; }

        /// Whether the set has a flag: `if (flags & Permission::Write)`.
        [[nodiscard]] constexpr explicit operator bool() const noexcept { return !empty(); }

        /// Adds `flags`. Returns `*this`, to chain the calls.
        constexpr Flags& set(Flags flags) noexcept { return *this |= flags; }

        /// Removes `flags`; those that are absent change nothing. Returns `*this`, to chain the calls.
        constexpr Flags& clear(Flags flags) noexcept { return *this &= ~flags; }

        /// Adds those of `flags` that are absent, and removes the others. Returns `*this`, to chain the calls.
        constexpr Flags& toggle(Flags flags) noexcept { return *this ^= flags; }

        /// @name Operators
        /// `|` joins two sets, `&` keeps what they share, `^` what only one has. `~` inverts every bit, those that name no value
        /// included: use it to remove, `flags & ~Permission::Write`.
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

/// Lets a set be the key of a `std::unordered_map`: the hash of its bits.
template <NVLib::Utility::FlagEnum E>
struct std::hash<NVLib::Utility::Flags<E>> {
    [[nodiscard]] std::size_t operator()(NVLib::Utility::Flags<E> flags) const noexcept
    {
        return std::hash<typename NVLib::Utility::Flags<E>::Raw>{}(flags.raw());
    }
};

// NOLINTBEGIN(bugprone-macro-parentheses): the macro is two functions, not an expression

/// Gives `|` and `~` to the values of `Enum`: `Permission::Read | Permission::Write` is a `Flags<Permission>`. Written after the
/// enum, in its namespace and without a semicolon; for an enum nested in a class, after the class: `NVLIB_ENABLE_FLAGS(Window::Style)`.
#define NVLIB_ENABLE_FLAGS(Enum)                                                                                                                            \
    [[nodiscard]] constexpr ::NVLib::Utility::Flags<Enum> operator|(Enum left, Enum right) noexcept { return ::NVLib::Utility::Flags<Enum>(left) | right; } \
    [[nodiscard]] constexpr ::NVLib::Utility::Flags<Enum> operator~(Enum flag) noexcept { return ~::NVLib::Utility::Flags<Enum>(flag); }

// NOLINTEND(bugprone-macro-parentheses)
