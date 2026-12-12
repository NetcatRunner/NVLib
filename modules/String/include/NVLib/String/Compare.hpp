/// @file
/// @brief Searching and comparing strings, with or without the case of ASCII letters.
#pragma once

#include <NVLib/String/Char.hpp>

#include <algorithm>
#include <compare>
#include <cstddef>
#include <string_view>

namespace NVLib::String {

    /// @name Searching and comparing
    /// The `IgnoreCase` functions ignore the case of ASCII letters only, like toLower(): `"É"` and `"é"` differ.
    /// Everything is `constexpr` and `noexcept`.
    /// @{

    /// Whether `str` contains `needle`; an empty `needle` is always found.
    [[nodiscard]] constexpr bool contains(std::string_view str, std::string_view needle) noexcept { return str.contains(needle); }

    /// Whether `str` contains the character `c`.
    [[nodiscard]] constexpr bool contains(std::string_view str, char c) noexcept { return str.contains(c); }

    /// Whether `lhs` and `rhs` are equal, ignoring case: `equalsIgnoreCase("NVLib", "nvlib")` is `true`.
    [[nodiscard]] constexpr bool equalsIgnoreCase(std::string_view lhs, std::string_view rhs) noexcept
    {
        return std::ranges::equal(lhs, rhs, [](char a, char b) { return toLower(a) == toLower(b); });
    }

    /// Whether `str` starts with `prefix`, ignoring case: `startsWithIgnoreCase("HTTP://x", "http://")` is `true`.
    [[nodiscard]] constexpr bool startsWithIgnoreCase(std::string_view str, std::string_view prefix) noexcept
    {
        return str.size() >= prefix.size() && equalsIgnoreCase(str.substr(0, prefix.size()), prefix);
    }

    /// Whether `str` ends with `suffix`, ignoring case: `endsWithIgnoreCase("photo.JPG", ".jpg")` is `true`.
    [[nodiscard]] constexpr bool endsWithIgnoreCase(std::string_view str, std::string_view suffix) noexcept
    {
        return str.size() >= suffix.size() && equalsIgnoreCase(str.substr(str.size() - suffix.size()), suffix);
    }

    /// The position of the first `needle` in `str` at or after `from`, ignoring case, or `std::string_view::npos`.
    /// Like `std::string_view::find()`: an empty `needle` is found at `from`, unless `from` is past the end.
    [[nodiscard]] constexpr std::size_t findIgnoreCase(std::string_view str, std::string_view needle, std::size_t from = 0) noexcept
    {
        if (from > str.size() || needle.size() > str.size() - from)
            return std::string_view::npos;
        for (std::size_t i = from; i <= str.size() - needle.size(); ++i)
            if (equalsIgnoreCase(str.substr(i, needle.size()), needle))
                return i;
        return std::string_view::npos;
    }

    /// Whether `str` contains `needle`, ignoring case.
    [[nodiscard]] constexpr bool containsIgnoreCase(std::string_view str, std::string_view needle) noexcept
    {
        return findIgnoreCase(str, needle) != std::string_view::npos;
    }

    /// Orders `lhs` and `rhs` like `std::string_view`'s `<=>`, ignoring case: `"apple" < "Banana" < "cherry"`.
    /// A `std::weak_ordering`, since `"A"` and `"a"` are equivalent but not equal; compare it with 0 like `strcmp`:
    /// `compareIgnoreCase(a, b) < 0`.
    [[nodiscard]] constexpr std::weak_ordering compareIgnoreCase(std::string_view lhs, std::string_view rhs) noexcept
    {
        return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), [](char a, char b) -> std::weak_ordering {
            return static_cast<unsigned char>(toLower(a)) <=> static_cast<unsigned char>(toLower(b));
        });
    }

    /// @}
}
