/// @file
/// @brief Converting the case of a string: ASCII letters only.
#pragma once

#include <NVLib/String/Export.hpp>
#include <NVLib/String/Char.hpp>

#include <string>
#include <string_view>

namespace NVLib::String {

    /// @name Case conversion
    /// Only the ASCII letters `A`-`Z` and `a`-`z` change, like toLower(char) and toUpper(char) of Char.hpp:
    /// every other byte, such as a digit, a space or a byte of UTF-8 (`"é"`), is kept as it is. No locale, no allocation in place.
    /// @{

    /// Lowercases the ASCII letters of `str` in place: `"Hello, World!"` becomes `"hello, world!"`.
    NVLIB_STRING_API void toLower(std::string& str) noexcept;

    /// Uppercases the ASCII letters of `str` in place: `"Hello, World!"` becomes `"HELLO, WORLD!"`.
    NVLIB_STRING_API void toUpper(std::string& str) noexcept;

    /// A copy of `str` with its ASCII letters lowercased.
    [[nodiscard]] NVLIB_STRING_API std::string toLowerCopy(std::string_view str);

    /// A copy of `str` with its ASCII letters uppercased.
    [[nodiscard]] NVLIB_STRING_API std::string toUpperCopy(std::string_view str);

    /// @}
}
