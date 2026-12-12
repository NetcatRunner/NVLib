/// @file
/// @brief Hash::fnv1a(), the 64-bit FNV-1a hash of a string, at compile time or at run time, and the `_hash` literal.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace NVLib::Hash {

    /// @name Hashing
    /// The 64-bit [FNV-1a](http://www.isthe.com/chongo/tech/comp/fnv/) hash: fast, well spread, and the same value
    /// on every platform and compiler, at compile time and at run time. Every byte counts, UTF-8 included.
    /// @warning Not a cryptographic hash, and not resistant to chosen collisions: never use it for passwords,
    /// signatures, or a hash table fed by untrusted input.
    /// @{

    /// The FNV-1a hash of `str`: `fnv1a("")` is the FNV offset basis, `0xcbf29ce484222325`.
    [[nodiscard]] constexpr std::uint64_t fnv1a(std::string_view str) noexcept
    {
        constexpr std::uint64_t kOffsetBasis = 0xcbf29ce484222325;
        constexpr std::uint64_t kPrime = 0x100000001b3;

        std::uint64_t result = kOffsetBasis;
        for (const char c : str) {
            result ^= static_cast<unsigned char>(c);   // the byte, never a negative char: the same hash everywhere
            result *= kPrime;
        }
        return result;
    }

    /// @}

    /// The `_hash` literal, to switch on strings:
    /// ```cpp
    /// using NVLib::Hash::Literals::operator""_hash;
    /// switch (fnv1a(command)) {
    ///     case "start"_hash: ...
    /// }
    /// ```
    namespace Literals {

        /// The fnv1a() of a string literal, always computed at compile time.
        [[nodiscard]] consteval std::uint64_t operator""_hash(const char* str, std::size_t size) noexcept
        {
            return fnv1a(std::string_view(str, size));
        }
    }
}
