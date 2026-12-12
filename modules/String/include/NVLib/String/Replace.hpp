/// @file
/// @brief Replacing the occurrences of a substring.
#pragma once

#include <NVLib/String/Export.hpp>

#include <cstddef>
#include <string>
#include <string_view>

namespace NVLib::String {

    /// @name Replacing
    /// Matches are found from left to right and never overlap: replacing `"aa"` with `"b"` in `"aaa"` gives `"ba"`.
    /// The inserted `to` is never searched again, so `to` may contain `from`: `"a"` to `"aa"` doubles every `a`.
    /// An empty `from` matches nothing, and an empty `to` removes the matches.
    /// `from` and `to` may point into `str`.
    /// @{

    /// Replaces every `from` in `str` with `to`, and returns the number of replacements.
    /// `replaceAll(str = "a-b-c", "-", "+")` makes `str` `"a+b+c"` and returns 2.
    NVLIB_STRING_API std::size_t replaceAll(std::string& str, std::string_view from, std::string_view to);

    /// A copy of `str` with every `from` replaced by `to`: `replaceAllCopy("a-b-c", "-", "")` gives `"abc"`.
    [[nodiscard]] NVLIB_STRING_API std::string replaceAllCopy(std::string_view str, std::string_view from, std::string_view to);

    /// Replaces the first `from` in `str` with `to`, and returns `false` when there is none.
    NVLIB_STRING_API bool replaceFirst(std::string& str, std::string_view from, std::string_view to);

    /// @}
}
