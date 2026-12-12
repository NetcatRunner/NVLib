/// @file
/// @brief Classifying and converting ASCII characters, at compile time.
#pragma once

namespace NVLib::String {

    /// @name Characters
    /// ASCII only, unlike `<cctype>`: the result never depends on the locale, and any `char` is accepted,
    /// even a negative one, where `std::isalpha(c)` is undefined behaviour. Bytes outside ASCII are in no class.
    /// @{

    /// A space, `\t`, `\n`, `\v`, `\f` or `\r`: the characters of kWhitespace.
    [[nodiscard]] constexpr bool isSpace(char c) noexcept { return c == ' ' || (c >= '\t' && c <= '\r'); }

    /// `0` to `9`.
    [[nodiscard]] constexpr bool isDigit(char c) noexcept { return c >= '0' && c <= '9'; }

    /// `A` to `Z`.
    [[nodiscard]] constexpr bool isUpper(char c) noexcept { return c >= 'A' && c <= 'Z'; }

    /// `a` to `z`.
    [[nodiscard]] constexpr bool isLower(char c) noexcept { return c >= 'a' && c <= 'z'; }

    /// A letter: isUpper() or isLower().
    [[nodiscard]] constexpr bool isAlpha(char c) noexcept { return isUpper(c) || isLower(c); }

    /// A letter or a digit.
    [[nodiscard]] constexpr bool isAlnum(char c) noexcept { return isAlpha(c) || isDigit(c); }

    /// `0` to `9`, `a` to `f` or `A` to `F`.
    [[nodiscard]] constexpr bool isHexDigit(char c) noexcept { return isDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

    /// The lowercase of an uppercase letter, any other character unchanged: `toLower('A')` gives `'a'`.
    [[nodiscard]] constexpr char toLower(char c) noexcept { return isUpper(c) ? static_cast<char>(c + ('a' - 'A')) : c; }

    /// The uppercase of a lowercase letter, any other character unchanged: `toUpper('a')` gives `'A'`.
    [[nodiscard]] constexpr char toUpper(char c) noexcept { return isLower(c) ? static_cast<char>(c - ('a' - 'A')) : c; }

    /// @}
}
