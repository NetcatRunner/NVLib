/// @file
/// @brief Splitting a string on a set of delimiter characters.
#pragma once

#include <NVLib/String/Export.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace NVLib::String {

    /// @name Splitting
    /// Every character of `delimiters` separates two parts, and empty parts are skipped:
    /// `split(" a,,b ", " ,")` gives `{"a", "b"}`. An empty string gives no part, and empty `delimiters` give `str` whole.
    /// @{

    /// Splits `str` into views, without copying.
    /// @warning The views point into `str`: the string must outlive them. `split(std::string("a b"), " ")` dangles.
    [[nodiscard]] NVLIB_STRING_API std::vector<std::string_view> split(std::string_view str, std::string_view delimiters);

    /// Splits `str` into strings: the copying version of split(), safe to keep after `str` is gone.
    [[nodiscard]] NVLIB_STRING_API std::vector<std::string> splitString(std::string_view str, std::string_view delimiters);

    /// Splits `str` like splitString(), but a part between two `quote` characters keeps its delimiters, and the quotes are removed:
    /// `splitQuoted("run \"my file\" now", " ")` gives `{"run", "my file", "now"}`.
    /// A pair of quotes with nothing inside gives an empty part, and a quote that is never closed runs to the end of `str`.
    [[nodiscard]] NVLIB_STRING_API std::vector<std::string> splitQuoted(std::string_view str, std::string_view delimiters, char quote = '"');

    /// @}
}
