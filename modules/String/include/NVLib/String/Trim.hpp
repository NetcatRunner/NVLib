/// @file
/// @brief Trimming characters, whitespace by default, from the ends of a string.
#pragma once

#include <NVLib/String/Export.hpp>

#include <cstddef>
#include <string>
#include <string_view>

namespace NVLib::String {

    /// @name Trimming
    /// These functions remove `chars`, whitespace by default, from both ends of a string, or only from
    /// the left (`l`) or the right (`r`) end; the characters inside are kept: `"  a b  "` gives `"a b"`.
    /// A string made only of `chars` gives `""`, and empty `chars` remove nothing.
    /// - `...View()` returns a view into the string, without copying: the string must outlive it.
    /// - `trim()`, `ltrim()` and `rtrim()` modify the string in place.
    /// - `...Copy()` returns a new string.
    /// @{

    /// The characters trimmed by default: space, tab, line feed, carriage return, form feed and vertical tab.
    inline constexpr std::string_view kWhitespace = " \t\n\r\f\v";

    // ── Views ───────────────────────────────────────────────────────────────────────────────────

    /// `str` without the `chars` at its start: `ltrimView("  a  ")` gives `"a  "`.
    [[nodiscard]] constexpr std::string_view ltrimView(std::string_view str, std::string_view chars = kWhitespace) noexcept
    {
        const std::size_t first = str.find_first_not_of(chars);
        str.remove_prefix(first == std::string_view::npos ? str.size() : first);
        return str;
    }

    /// `str` without the `chars` at its end: `rtrimView("  a  ")` gives `"  a"`.
    [[nodiscard]] constexpr std::string_view rtrimView(std::string_view str, std::string_view chars = kWhitespace) noexcept
    {
        const std::size_t last = str.find_last_not_of(chars);
        str.remove_suffix(last == std::string_view::npos ? str.size() : str.size() - last - 1);
        return str;
    }

    /// `str` without the `chars` at both ends: `trimView("  a  ")` gives `"a"`.
    [[nodiscard]] constexpr std::string_view trimView(std::string_view str, std::string_view chars = kWhitespace) noexcept
    {
        return rtrimView(ltrimView(str, chars), chars);
    }

    // ── In place ────────────────────────────────────────────────────────────────────────────────

    /// Removes the `chars` at both ends of `str`.
    NVLIB_STRING_API void trim(std::string& str, std::string_view chars = kWhitespace);

    /// Removes the `chars` at the start of `str`.
    NVLIB_STRING_API void ltrim(std::string& str, std::string_view chars = kWhitespace);

    /// Removes the `chars` at the end of `str`.
    NVLIB_STRING_API void rtrim(std::string& str, std::string_view chars = kWhitespace);

    // ── Copies ──────────────────────────────────────────────────────────────────────────────────

    /// A copy of `str` without the `chars` at both ends.
    [[nodiscard]] NVLIB_STRING_API std::string trimCopy(std::string_view str, std::string_view chars = kWhitespace);

    /// A copy of `str` without the `chars` at its start.
    [[nodiscard]] NVLIB_STRING_API std::string ltrimCopy(std::string_view str, std::string_view chars = kWhitespace);

    /// A copy of `str` without the `chars` at its end.
    [[nodiscard]] NVLIB_STRING_API std::string rtrimCopy(std::string_view str, std::string_view chars = kWhitespace);

    /// @}
}
