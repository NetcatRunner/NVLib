/// @file
/// @brief Parsing numbers and booleans from text, without exceptions and without the locale.
#pragma once

#include <NVLib/String/Compare.hpp>
#include <NVLib/String/Trim.hpp>

#include <charconv>
#include <concepts>
#include <memory>
#include <optional>
#include <string_view>
#include <system_error>
#include <type_traits>

namespace NVLib::String {

    /// A type that parseNumber() parses: an integer or a floating-point type, but not `bool` (see parseBool()).
    template <typename T>
    concept Number = std::is_arithmetic_v<T> && !std::same_as<std::remove_cv_t<T>, bool>;

    /// @name Parsing
    /// The whole text must be the value, apart from whitespace at both ends: `" 42 "` is 42, `"42abc"` is `std::nullopt`.
    /// They never throw, and never depend on the locale.
    /// @{

    /// Parses `text` as a `T`, or gives `std::nullopt` when it is not a `T` or does not fit in it.
    ///
    /// - A leading `+` or `-` is allowed; a `-` makes an unsigned type fail.
    /// - Integers accept any `base` from 2 to 36, and an optional `0x` or `0X` in base 16: `parseNumber<int>("0xFF", 16)` is 255.
    /// - Floating-point numbers are base 10 only, with an optional exponent (`1e-3`), and also accept `inf` and `nan`.
    /// - `constexpr` for integers: `static_assert(parseNumber<int>("42") == 42)`.
    template <Number T>
    // NOLINTNEXTLINE(readability-magic-numbers): base 10 is the usual base, and a default argument cannot name a local constant
    [[nodiscard]] constexpr std::optional<T> parseNumber(std::string_view text, int base = 10) noexcept
    {
        constexpr int kMinBase = 2;
        constexpr int kMaxBase = 36;   // the 10 digits and the 26 letters
        constexpr int kDecimal = 10;
        constexpr int kHexadecimal = 16;

        if (base < kMinBase || base > kMaxBase || (std::floating_point<T> && base != kDecimal))
            return std::nullopt;

        text = trimView(text);
        if (text.starts_with('+') && !text.substr(1).starts_with('-') && !text.substr(1).starts_with('+'))
            text.remove_prefix(1);   // std::from_chars() refuses a '+': only one sign is allowed
        if (base == kHexadecimal && (text.starts_with("0x") || text.starts_with("0X")) && text.size() > 2 && text[2] != '-' && text[2] != '+')
            text.remove_prefix(2);

        const char* const first = std::to_address(text.begin());
        const char* const last = std::to_address(text.end());
        T value{};
        std::from_chars_result result{};
        if constexpr (std::integral<T>)
            result = std::from_chars(first, last, value, base);
        else
            result = std::from_chars(first, last, value);

        if (result.ec != std::errc() || result.ptr != last)   // not a number, out of range, or something after it
            return std::nullopt;
        return value;
    }

    /// Parses `true`, `yes`, `on`, `1` or `false`, `no`, `off`, `0`, ignoring case, or gives `std::nullopt`.
    [[nodiscard]] constexpr std::optional<bool> parseBool(std::string_view text) noexcept
    {
        text = trimView(text);
        for (const std::string_view yes : {"true", "yes", "on", "1"})
            if (equalsIgnoreCase(text, yes))
                return true;
        for (const std::string_view no : {"false", "no", "off", "0"})
            if (equalsIgnoreCase(text, no))
                return false;
        return std::nullopt;
    }

    /// @}
}
