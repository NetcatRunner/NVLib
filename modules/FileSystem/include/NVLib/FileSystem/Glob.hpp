/// @file
/// @brief Glob patterns: FileSystem::matchesGlob() tests a path, FileSystem::glob() finds the entries of a folder that match.
#pragma once

#include <NVLib/FileSystem/Export.hpp>

#include <cstddef>
#include <expected>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <vector>

namespace NVLib::FileSystem {

    namespace detail {

        /// The length of the token that starts `pattern` if it matches `c`, else 0: a `?`, a class, or a literal character.
        [[nodiscard]] constexpr std::size_t matchToken(std::string_view pattern, char c) noexcept
        {
            if (pattern.front() == '?')
                return 1;
            if (pattern.front() == '[') {
                std::size_t i = 1;
                const bool negated = i < pattern.size() && (pattern[i] == '!' || pattern[i] == '^');
                if (negated)
                    ++i;
                const std::size_t first = i;   // a `]` there is a member, not the end
                const auto value = static_cast<unsigned char>(c);
                bool matched = false;
                while (i < pattern.size() && (pattern[i] != ']' || i == first)) {
                    const auto low = static_cast<unsigned char>(pattern[i]);
                    if (i + 2 < pattern.size() && pattern[i + 1] == '-' && pattern[i + 2] != ']') {
                        matched = matched || (low <= value && value <= static_cast<unsigned char>(pattern[i + 2]));
                        i += 3;
                    } else {
                        matched = matched || low == value;
                        ++i;
                    }
                }
                if (i < pattern.size())
                    return matched != negated ? i + 1 : 0;
            }
            return pattern.front() == c ? 1 : 0;
        }

        /// Whether the name `name` matches `pattern`, both without `/`; on a mismatch, only the last `*` takes one more
        /// character, so the time stays proportional to the two lengths multiplied.
        [[nodiscard]] constexpr bool matchesName(std::string_view name, std::string_view pattern) noexcept
        {
            constexpr std::size_t kNone = std::string_view::npos;

            std::size_t n = 0;
            std::size_t p = 0;
            std::size_t star = kNone;   // the pattern after the last `*`, and the name where that `*` stopped
            std::size_t starName = 0;
            while (n < name.size()) {
                if (p < pattern.size() && pattern[p] == '*') {
                    star = ++p;
                    starName = n;
                    continue;
                }
                if (p < pattern.size()) {
                    if (const std::size_t length = matchToken(pattern.substr(p), name[n]); length != 0) {
                        p += length;
                        ++n;
                        continue;
                    }
                }
                if (star == kNone)
                    return false;
                p = star;   // the last `*` takes one more character
                n = ++starName;
            }
            while (p < pattern.size() && pattern[p] == '*')
                ++p;
            return p == pattern.size();
        }

        /// The component of `text` that starts at `start`, up to the next `/`.
        [[nodiscard]] constexpr std::string_view componentAt(std::string_view text, std::size_t start) noexcept
        {
            return text.substr(start, text.find('/', start) - start);
        }

        /// Where the next component starts; `text.size() + 1` after the last one.
        [[nodiscard]] constexpr std::size_t nextComponent(std::string_view text, std::size_t start) noexcept
        {
            const std::size_t slash = text.find('/', start);
            return slash == std::string_view::npos ? text.size() + 1 : slash + 1;
        }

    }

    /// @name Glob patterns
    /// `*` any characters, `?` one character, `[a-z]` one character of a class (`[!a-z]` or `[^a-z]` one outside it), and
    /// `**` any number of folders: `src/**/*.cpp`. None matches a `/`. The rest matches itself, case sensitive (`[*]` for a
    /// `*`); a name that starts with a `.` is not special.
    /// @{

    /// Whether the whole `path` matches `pattern`: `matchesGlob("src/a/b.cpp", "src/**/*.cpp")`.
    [[nodiscard]] constexpr bool matchesGlob(std::string_view path, std::string_view pattern) noexcept
    {
        constexpr std::size_t kNone = std::string_view::npos;

        // Components as characters in matchesName(): each component of the pattern matches one of the path, a `**` any run.
        std::size_t p = 0;
        std::size_t n = 0;
        std::size_t star = kNone;   // the pattern after the last `**`, and the path where that `**` stopped
        std::size_t starPath = 0;
        while (n <= path.size()) {
            if (p <= pattern.size()) {
                const std::string_view token = detail::componentAt(pattern, p);
                if (token == "**") {
                    star = p = detail::nextComponent(pattern, p);
                    starPath = n;
                    continue;
                }
                if (detail::matchesName(detail::componentAt(path, n), token)) {
                    p = detail::nextComponent(pattern, p);
                    n = detail::nextComponent(path, n);
                    continue;
                }
            }
            if (star == kNone)
                return false;
            p = star;   // the last `**` takes one more component
            n = starPath = detail::nextComponent(path, starPath);
        }
        while (p <= pattern.size() && detail::componentAt(pattern, p) == "**")
            p = detail::nextComponent(pattern, p);
        return p > pattern.size();
    }

    /// The entries under `folder` whose path from `folder` matches `pattern`, files and folders, sorted by path:
    /// `glob("assets", "**/*.png")`. Only the folders the pattern can reach are listed; a symbolic link to a folder is never
    /// entered; a sub-folder that cannot be read is skipped. An entry knows its type: `entry.is_regular_file()`.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<std::vector<std::filesystem::directory_entry>, std::error_code> glob(
        const std::filesystem::path& folder, std::string_view pattern);

    /// @}
}
