/// @file
/// @brief The CRC-32 and CRC-32C checksums of text or bytes, at once or in pieces, to detect a corrupted file or packet.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace NVLib::Hash {

    namespace detail {

        /// The polynomials, in reversed bit order: 0x04C11DB7 for CRC-32, 0x1EDC6F41 for CRC-32C.
        inline constexpr std::uint32_t kCrc32Polynomial = 0xEDB88320;
        inline constexpr std::uint32_t kCrc32cPolynomial = 0x82F63B78;

        /// The checksum step of each value of a byte, computed at compile time, once for the whole program.
        template <std::uint32_t Polynomial>
        inline constexpr std::array<std::uint32_t, 256> kCrc32Table = [] {
            constexpr int kByteBits = 8;

            std::array<std::uint32_t, 256> table{};
            for (std::uint32_t byte = 0; byte < table.size(); ++byte) {
                std::uint32_t crc = byte;
                for (int bit = 0; bit < kByteBits; ++bit)
                    crc = (crc >> 1) ^ ((crc & 1) != 0 ? Polynomial : 0);
                table[byte] = crc;
            }
            return table;
        }();

        /// The checksum of `data`, a view of `char`s or of `std::byte`s, that continues `crc`.
        template <std::uint32_t Polynomial, typename Data>
        [[nodiscard]] constexpr std::uint32_t crc32(Data data, std::uint32_t crc = 0) noexcept
        {
            constexpr int kByteBits = 8;

            crc = ~crc;   // 0xFFFFFFFF at the start, so that the first zeros of the data count
            for (const auto element : data) {
                const auto index = static_cast<unsigned char>(crc ^ static_cast<unsigned char>(element));
                crc = (crc >> kByteBits) ^ kCrc32Table<Polynomial>[index];
            }
            return ~crc;
        }
    }

    /// @name Checksums
    /// [Cyclic redundancy checks](https://en.wikipedia.org/wiki/Cyclic_redundancy_check) of 32 bits, to detect a corrupted
    /// file or packet: a change within 4 bytes in a row is always detected, a larger one is missed about once in 4 billion.
    /// The same value on every platform, at compile time and at run time; 0 for empty data. Text and bytes of the same
    /// content give the same checksum.
    /// @warning A checksum finds accidents, not attacks: whoever changes the data can change its checksum too. Against an
    /// attacker, use an HMAC or a signature.
    /// @{

    /// The CRC-32 of `str`: the checksum of ZIP, gzip, PNG and Ethernet, the value of zlib's `crc32()`.
    [[nodiscard]] constexpr std::uint32_t crc32(std::string_view str) noexcept
    {
        return detail::crc32<detail::kCrc32Polynomial>(str);
    }

    /// The CRC-32 of `bytes`: the content of a file, a packet, or `std::as_bytes()` of a span.
    [[nodiscard]] constexpr std::uint32_t crc32(std::span<const std::byte> bytes) noexcept
    {
        return detail::crc32<detail::kCrc32Polynomial>(bytes);
    }

    /// The CRC-32C of `str`: the checksum of iSCSI (RFC 3720), ext4 and Btrfs, another value than crc32().
    [[nodiscard]] constexpr std::uint32_t crc32c(std::string_view str) noexcept
    {
        return detail::crc32<detail::kCrc32cPolynomial>(str);
    }

    /// The CRC-32C of `bytes`.
    [[nodiscard]] constexpr std::uint32_t crc32c(std::span<const std::byte> bytes) noexcept
    {
        return detail::crc32<detail::kCrc32cPolynomial>(bytes);
    }

    /// @}

    /// The checksum of data that arrives in pieces, as a large file read block by block: Crc32 or Crc32c. How the data is cut
    /// does not change the checksum. `Polynomial` is in reversed bit order: `0xEDB88320`, not `0x04C11DB7`.
    template <std::uint32_t Polynomial>
    class BasicCrc32 final {
    public:
        /// Adds `str` at the end of the data. Returns `*this`, to chain the calls.
        constexpr BasicCrc32& update(std::string_view str) noexcept
        {
            _value = detail::crc32<Polynomial>(str, _value);
            return *this;
        }

        /// Adds `bytes` at the end of the data. Returns `*this`, to chain the calls.
        constexpr BasicCrc32& update(std::span<const std::byte> bytes) noexcept
        {
            _value = detail::crc32<Polynomial>(bytes, _value);
            return *this;
        }

        /// The checksum of the data so far, 0 without any; update() can go on after it.
        [[nodiscard]] constexpr std::uint32_t value() const noexcept { return _value; }

    private:
        std::uint32_t _value = 0;
    };

    /// crc32() of data that arrives in pieces: `Crc32().update(header).update(payload).value()`.
    using Crc32 = BasicCrc32<detail::kCrc32Polynomial>;

    /// crc32c() of data that arrives in pieces.
    using Crc32c = BasicCrc32<detail::kCrc32cPolynomial>;
}
