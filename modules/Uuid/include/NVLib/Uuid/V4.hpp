/// @file
/// @brief Uuid::generateV4(): random identifiers, from the randomness of the system or from the caller's generator.
#pragma once

#include <NVLib/Uuid/Export.hpp>
#include <NVLib/Uuid/Type.hpp>

#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>

namespace NVLib::Uuid {

    /// A generator whose results are words of 32 or 64 random bits: `std::mt19937`, `std::mt19937_64`, `std::random_device`.
    /// Not `std::minstd_rand`, which never gives some of the values.
    template <typename G>
    concept RandomWords = std::uniform_random_bit_generator<G> && G::min() == 0
                          && (G::max() == std::numeric_limits<std::uint32_t>::max() || G::max() == std::numeric_limits<std::uint64_t>::max());

    /// @name Version 4
    /// Random identifiers, by [RFC 9562](https://www.rfc-editor.org/rfc/rfc9562): 122 random bits, the version and the variant.
    /// Created on any machine, without a counter to share, and without a collision in practice.
    /// @warning Not a secret: for a token, use `Crypto::randomToken()`.
    /// @{

    /// An identifier from the randomness of the system, asked at each call: nothing to seed, no state, no duplicate after a
    /// `fork()`. Thread-safe.
    /// @warning `std::random_device` throws when the system has no randomness to give: NVLib does not catch it.
    [[nodiscard]] NVLIB_UUID_API Uuid generateV4();

    /// An identifier from the next 128 bits of `generator`, faster in large numbers and reproducible in a test: the same seed
    /// gives the same identifiers on every machine. As thread-safe as `generator`.
    /// @warning Only as unique as the seed: never use a fixed one outside a test. One of 32 bits gives at most 4 billion
    /// sequences.
    template <RandomWords G>
    [[nodiscard]] constexpr Uuid generateV4(G& generator)
    {
        constexpr std::size_t kWordSize = G::max() == std::numeric_limits<std::uint32_t>::max() ? sizeof(std::uint32_t) : sizeof(std::uint64_t);

        std::array<std::byte, Uuid::kSize> bytes{};
        for (std::size_t start = 0; start < bytes.size(); start += kWordSize) {
            const std::uint64_t word = generator();
            for (std::size_t index = 0; index < kWordSize; ++index)   // the high byte first, whatever the machine
                bytes[start + index] = static_cast<std::byte>(word >> (CHAR_BIT * (kWordSize - 1 - index)));
        }

        // RFC 9562 §5.4: the version, 4, in the high bits of byte 6; the variant, 10 in binary, in those of byte 8.
        constexpr std::size_t kVersionByte = 6;
        constexpr std::byte kVersionMask{0xF0};
        constexpr std::byte kVersion{0x40};
        constexpr std::size_t kVariantByte = 8;
        constexpr std::byte kVariantMask{0xC0};
        constexpr std::byte kVariant{0x80};
        bytes[kVersionByte] = (bytes[kVersionByte] & ~kVersionMask) | kVersion;
        bytes[kVariantByte] = (bytes[kVariantByte] & ~kVariantMask) | kVariant;
        return Uuid(bytes);
    }

    /// @}
}
