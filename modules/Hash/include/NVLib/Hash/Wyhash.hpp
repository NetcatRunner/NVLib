/// @file
/// @brief Hash::wyhash(), a fast 64-bit hash of text or bytes, at compile time or at run time, with an optional seed.
#pragma once

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <utility>

namespace NVLib::Hash {

    /// The seed of a hash: another seed gives an unrelated hash of the same data.
    enum class Seed : std::uint64_t {};

    namespace detail {

        /// The 128 bits of a product of two 64-bit integers.
        struct Product final {
            std::uint64_t low = 0;
            std::uint64_t high = 0;
        };

        /// The whole product `a * b`, from the products of their 32-bit halves: the standard has no 128-bit integer.
        [[nodiscard]] constexpr Product multiply(std::uint64_t a, std::uint64_t b) noexcept
        {
            constexpr int kHalf = 32;
            constexpr std::uint64_t kLowHalf = 0xFFFFFFFF;

            const std::uint64_t low = (a & kLowHalf) * (b & kLowHalf);
            const std::uint64_t left = ((a >> kHalf) * (b & kLowHalf)) + (low >> kHalf);   // no sum here can overflow
            const std::uint64_t right = ((a & kLowHalf) * (b >> kHalf)) + (left & kLowHalf);
            return {.low = (right << kHalf) | (low & kLowHalf), .high = ((a >> kHalf) * (b >> kHalf)) + (left >> kHalf) + (right >> kHalf)};
        }

        /// The two halves of `a * b`, folded in one word: the step of wyhash.
        [[nodiscard]] constexpr std::uint64_t foldedMultiply(std::uint64_t a, std::uint64_t b) noexcept
        {
            const Product product = multiply(a, b);
            return product.low ^ product.high;
        }

        /// The `T` at `offset` in `data`, read in little-endian order, whatever the machine.
        template <std::unsigned_integral T, typename Data>
        [[nodiscard]] constexpr std::uint64_t readWord(Data data, std::size_t offset) noexcept
        {
            constexpr std::size_t kByteBits = 8;

            T word = 0;
            if consteval {
                for (std::size_t index = 0; index < sizeof(T); ++index)
                    word |= static_cast<T>(static_cast<unsigned char>(data[offset + index])) << (kByteBits * index);
            }
            else {
                std::memcpy(&word, &data[offset], sizeof(T));   // one load: the compilers do not always merge the loop above
                if constexpr (std::endian::native == std::endian::big)
                    word = std::byteswap(word);
            }
            return word;
        }

        /// The wyhash of `data`, a view of `char`s or of `std::byte`s.
        template <typename Data>
        [[nodiscard]] constexpr std::uint64_t wyhash(Data data, std::uint64_t seed) noexcept
        {
            constexpr std::array<std::uint64_t, 4> kSecret = {0x2d358dccaa6c78a5, 0x8bb84b93962eacc9, 0x4b33a62ed433d4a3, 0x4d5a2da51de1aa47};
            constexpr std::size_t kWord = sizeof(std::uint64_t);
            constexpr std::size_t kHalfWord = sizeof(std::uint32_t);
            constexpr std::size_t kPair = 2 * kWord;
            constexpr std::size_t kBlock = 3 * kPair;
            constexpr int kByteBits = 8;
            constexpr int kHalfWordBits = 32;

            const auto word = [data](std::size_t offset) { return readWord<std::uint64_t>(data, offset); };
            const auto halfWord = [data](std::size_t offset) { return readWord<std::uint32_t>(data, offset); };
            const auto byte = [data](std::size_t offset) { return std::uint64_t{static_cast<unsigned char>(data[offset])}; };

            const std::size_t size = data.size();
            std::uint64_t first = 0;
            std::uint64_t second = 0;
            seed ^= foldedMultiply(seed ^ kSecret[0], kSecret[1]);

            if (size > kPair) {
                std::size_t offset = 0;
                if (size >= kBlock) {   // three independent products, that the processor computes together
                    std::uint64_t seed1 = seed;
                    std::uint64_t seed2 = seed;
                    for (; size - offset >= kBlock; offset += kBlock) {
                        seed = foldedMultiply(word(offset) ^ kSecret[1], word(offset + kWord) ^ seed);
                        seed1 = foldedMultiply(word(offset + kPair) ^ kSecret[2], word(offset + kPair + kWord) ^ seed1);
                        seed2 = foldedMultiply(word(offset + (2 * kPair)) ^ kSecret[3], word(offset + (2 * kPair) + kWord) ^ seed2);
                    }
                    seed ^= seed1 ^ seed2;
                }
                for (; size - offset > kPair; offset += kPair)
                    seed = foldedMultiply(word(offset) ^ kSecret[1], word(offset + kWord) ^ seed);
                first = word(size - kPair);   // the last 16 bytes, which can overlap the previous ones
                second = word(size - kWord);
            }
            else if (size >= kHalfWord) {   // four reads of 4 bytes, that overlap below 16 bytes
                const std::size_t step = size / kWord * kHalfWord;
                first = (halfWord(0) << kHalfWordBits) | halfWord(step);
                second = (halfWord(size - kHalfWord) << kHalfWordBits) | halfWord(size - kHalfWord - step);
            }
            else if (size > 0) {
                first = (byte(0) << (2 * kByteBits)) | (byte(size / 2) << kByteBits) | byte(size - 1);
            }

            const Product product = multiply(first ^ kSecret[1], second ^ seed);
            return foldedMultiply(product.low ^ kSecret[0] ^ size, product.high ^ kSecret[1]);
        }
    }

    /// @name Fast hashing
    /// [wyhash](https://github.com/wangyi-fudan/wyhash), final version 4.3, by Wang Yi (public domain), with its default
    /// secret: up to 48 bytes per step, for a file, a long key or the keys of a large table. The same value on every platform,
    /// at compile time and at run time, and in every version of NVLib: it can be stored. The other versions of wyhash give
    /// other values. Text and bytes of the same content give the same hash.
    /// @warning Not a cryptographic hash, and the seed is not a key: whoever chooses the data can build collisions. Never use
    /// it for passwords, signatures, or a hash table fed by untrusted input.
    /// @warning Never hash a struct with padding through its bytes: the padding is not initialized. The bytes of a number are
    /// also in another order on a big-endian processor.
    /// @{

    /// The hash of `str`: `wyhash(url)`, or `wyhash(url, Seed{42})` for another hash function.
    [[nodiscard]] constexpr std::uint64_t wyhash(std::string_view str, Seed seed = {}) noexcept
    {
        return detail::wyhash(str, std::to_underlying(seed));
    }

    /// The hash of `bytes`: the content of a file, a packet, or `std::as_bytes()` of a span.
    [[nodiscard]] constexpr std::uint64_t wyhash(std::span<const std::byte> bytes, Seed seed = {}) noexcept
    {
        return detail::wyhash(bytes, std::to_underlying(seed));
    }

    /// @}
}
