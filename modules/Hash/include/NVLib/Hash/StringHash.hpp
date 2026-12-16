/// @file
/// @brief Hash::StringHash, to look up text in a table of `std::string` keys without building a string.
#pragma once

#include <NVLib/Hash/Wyhash.hpp>

#include <cstddef>
#include <string_view>

namespace NVLib::Hash {

    /// The wyhash() of a key, for a `std::unordered_map` or a `std::unordered_set` of strings. With `std::equal_to<>`, a lookup
    /// takes a `std::string_view` or a literal as it is, and allocates nothing:
    /// ```cpp
    /// std::unordered_map<std::string, Command, StringHash, std::equal_to<>> commands;
    /// const auto command = commands.find(line.substr(0, 4));   // line is a std::string_view
    /// ```
    /// This holds for `find()`, `contains()`, `count()` and `equal_range()`. With GCC 15, the others, such as `operator[]`, `at()`,
    /// `try_emplace()` and `erase()`, still want a `std::string`: to erase, give the iterator of `find()`.
    /// @warning A table filled by an attacker can be slowed down by chosen collisions, as with `std::hash`: limit its size, or
    /// use a `std::map`.
    struct StringHash {                // not final: a table would keep 8 bytes for it
        using is_transparent = void;   ///< The name that the standard asks for, to accept other types than the key.

        /// The hash of `str`, the same for a `std::string`, a `std::string_view` and a literal of the same text.
        /// @warning A null `const char*` is undefined behaviour, as for `std::string_view`.
        [[nodiscard]] constexpr std::size_t operator()(std::string_view str) const noexcept { return static_cast<std::size_t>(wyhash(str)); }
    };
}
