/// @file
/// @brief The FNV-1a hash of text or bytes, in 64 or 32 bits, at once or in pieces, and the `_hash` and `_hash32` literals.
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace NVLib::Hash {

    namespace detail {

        /// The parameters of FNV-1a for a hash of type `T`, from its specification.
        template <std::unsigned_integral T>
        struct Fnv1aParameters;

        template <>
        struct Fnv1aParameters<std::uint64_t> {
            static constexpr std::uint64_t kOffsetBasis = 0xcbf29ce484222325;
            static constexpr std::uint64_t kPrime = 0x100000001b3;
        };

        template <>
        struct Fnv1aParameters<std::uint32_t> {
            static constexpr std::uint32_t kOffsetBasis = 0x811c9dc5;
            static constexpr std::uint32_t kPrime = 0x01000193;
        };

        /// The hash of `data`, a view of `char`s or of `std::byte`s, that continues `hash`.
        template <std::unsigned_integral T, typename Data>
        [[nodiscard]] constexpr T fnv1a(Data data, T hash = Fnv1aParameters<T>::kOffsetBasis) noexcept
        {
            for (const auto element : data) {
                hash ^= static_cast<unsigned char>(element);   // the byte, never a negative char: the same hash everywhere
                hash *= Fnv1aParameters<T>::kPrime;
            }
            return hash;
        }
    }

    /// @name Hashing
    /// The [FNV-1a](http://www.isthe.com/chongo/tech/comp/fnv/) hash: fast on short data, well spread, and the same value
    /// on every platform and compiler, at compile time and at run time. Every byte counts, UTF-8 included; text and bytes of
    /// the same content give the same hash.
    /// @warning Not a cryptographic hash, and not resistant to chosen collisions: never use it for passwords,
    /// signatures, or a hash table fed by untrusted input.
    /// @warning Never hash a struct with padding through its bytes: the padding is not initialized. The bytes of a number are
    /// also in another order on a big-endian processor.
    /// @{

    /// The 64-bit hash of `str`: `fnv1a("")` is the FNV offset basis, `0xcbf29ce484222325`.
    [[nodiscard]] constexpr std::uint64_t fnv1a(std::string_view str) noexcept
    {
        return detail::fnv1a<std::uint64_t>(str);
    }

    /// The 64-bit hash of `bytes`: a packet, a `std::array<std::byte, N>`, or `std::as_bytes()` of a span.
    [[nodiscard]] constexpr std::uint64_t fnv1a(std::span<const std::byte> bytes) noexcept
    {
        return detail::fnv1a<std::uint64_t>(bytes);
    }

    /// The 32-bit hash of `str`, for a format with 32-bit identifiers. It is the FNV-1a of 32 bits, not half of fnv1a().
    /// @warning 32 bits collide early: about 1 chance in 2 with 77,000 names. Check for collisions when the names are known.
    [[nodiscard]] constexpr std::uint32_t fnv1a32(std::string_view str) noexcept
    {
        return detail::fnv1a<std::uint32_t>(str);
    }

    /// The 32-bit hash of `bytes`.
    [[nodiscard]] constexpr std::uint32_t fnv1a32(std::span<const std::byte> bytes) noexcept
    {
        return detail::fnv1a<std::uint32_t>(bytes);
    }

    /// @}

    /// fnv1a() of data that arrives in pieces: `Fnv1a().update(folder).update("/").update(name).value()` is the hash of
    /// `"folder/name"`, without building the string. How the data is cut does not change the hash.
    class Fnv1a final {
    public:
        /// Adds `str` at the end of the data. Returns `*this`, to chain the calls.
        constexpr Fnv1a& update(std::string_view str) noexcept
        {
            _value = detail::fnv1a(str, _value);
            return *this;
        }

        /// Adds `bytes` at the end of the data. Returns `*this`, to chain the calls.
        constexpr Fnv1a& update(std::span<const std::byte> bytes) noexcept
        {
            _value = detail::fnv1a(bytes, _value);
            return *this;
        }

        /// The hash of the data so far, `fnv1a("")` without any; update() can go on after it.
        [[nodiscard]] constexpr std::uint64_t value() const noexcept { return _value; }

    private:
        std::uint64_t _value = fnv1a("");
    };

    /// The `_hash` literal, to switch on strings, and `_hash32`, its twin for fnv1a32():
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

        /// The fnv1a32() of a string literal, always computed at compile time.
        /// @warning In a `switch` on fnv1a(), it compiles but never matches: use `_hash` there.
        [[nodiscard]] consteval std::uint32_t operator""_hash32(const char* str, std::size_t size) noexcept
        {
            return fnv1a32(std::string_view(str, size));
        }
    }
}
