/// @file
/// @brief Encoding::toHex() and Encoding::fromHex(): bytes as hexadecimal text, and back; the `_hex` literal.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace NVLib::Encoding {

    /// How toHex() writes: `{.uppercase = true, .separator = ":"}` gives `00:1A:2B`.
    struct HexOptions {
        bool uppercase = false;   ///< `A`-`F` instead of `a`-`f`.
        // NOLINTNEXTLINE(readability-redundant-member-init): without it, GCC warns on `{.uppercase = true}`
        std::string_view separator{};   ///< Between two bytes, never at the ends.
    };

    namespace detail {

        inline constexpr std::string_view kLowerHexDigits = "0123456789abcdef";
        inline constexpr std::string_view kUpperHexDigits = "0123456789ABCDEF";
        inline constexpr unsigned kHexDigitBits = 4;
        inline constexpr unsigned kHexDigitMask = 0x0F;
        inline constexpr std::uint8_t kNotHex = 0xFF;

        /// The value of each character as a hexadecimal digit, in either case, or kNotHex; built at compile time.
        inline constexpr std::array<std::uint8_t, 256> kHexValues = [] {
            std::array<std::uint8_t, 256> values{};
            values.fill(kNotHex);
            for (std::size_t value = 0; value < kLowerHexDigits.size(); ++value) {
                values[static_cast<unsigned char>(kLowerHexDigits[value])] = static_cast<std::uint8_t>(value);
                values[static_cast<unsigned char>(kUpperHexDigits[value])] = static_cast<std::uint8_t>(value);
            }
            return values;
        }();

        /// Decodes `text` into `bytes`, two digits per byte; false if `text` is anything else, with `bytes` partly written.
        [[nodiscard]] constexpr bool decodeHex(std::string_view text, std::span<std::byte> bytes) noexcept
        {
            if (text.size() % 2 != 0 || text.size() / 2 != bytes.size())
                return false;
            for (std::size_t index = 0; index < bytes.size(); ++index) {
                const std::uint8_t high = kHexValues[static_cast<unsigned char>(text[2 * index])];
                const std::uint8_t low = kHexValues[static_cast<unsigned char>(text[(2 * index) + 1])];
                if (high == kNotHex || low == kNotHex)
                    return false;
                bytes[index] = static_cast<std::byte>((high << kHexDigitBits) | low);
            }
            return true;
        }

        /// toHex() of a view of `char` or of `std::byte`.
        template <typename Bytes>
        [[nodiscard]] constexpr std::string toHex(Bytes bytes, const HexOptions& options)
        {
            if (bytes.empty())
                return {};

            const std::string_view digits = options.uppercase ? kUpperHexDigits : kLowerHexDigits;
            std::string text((2 * bytes.size()) + ((bytes.size() - 1) * options.separator.size()), '\0');
            auto out = text.begin();
            for (std::size_t index = 0; index < bytes.size(); ++index) {
                if (index != 0)
                    out = std::ranges::copy(options.separator, out).out;
                const auto byte = static_cast<unsigned char>(bytes[index]);
                *out++ = digits[byte >> kHexDigitBits];
                *out++ = digits[byte & kHexDigitMask];
            }
            return text;
        }

        /// Not `constexpr`: a `_hex` literal that calls it does not compile, and its name says why.
        void theLiteralIsNotPairsOfHexDigits();

        /// A `_hex` literal, decoded at compile time. `Size` counts the final `'\0'`.
        template <std::size_t Size>
        struct HexLiteral final {
            // NOLINTNEXTLINE(google-explicit-constructor, *-avoid-c-arrays): converts from the string literal
            consteval HexLiteral(const char (&text)[Size]) noexcept
            {
                if (!decodeHex(std::string_view(std::data(text), Size - 1), bytes))
                    theLiteralIsNotPairsOfHexDigits();
            }

            std::array<std::byte, Size / 2> bytes{};
        };
    }

    /// @name Hexadecimal
    /// Two digits per byte, the high one first. Decoding is strict: it accepts either case and refuses anything else, such as
    /// `0x`, a separator or whitespace. Empty in, empty out; one allocation of the exact size.
    /// @warning Not constant-time: for secrets, use the import functions of Crypto, which decode in constant time.
    /// @{

    /// `bytes` as hexadecimal text, lower case without separator by default:
    /// `toHex(mac, {.uppercase = true, .separator = ":"})` gives `"00:1A:2B:3C:4D:5E"`.
    [[nodiscard]] constexpr std::string toHex(std::span<const std::byte> bytes, const HexOptions& options = {})
    {
        return detail::toHex(bytes, options);
    }

    /// The bytes of a string as hexadecimal text: `toHex("foobar")` gives `"666f6f626172"`.
    [[nodiscard]] constexpr std::string toHex(std::string_view bytes, const HexOptions& options = {})
    {
        return detail::toHex(bytes, options);
    }

    /// The bytes of `text`; std::nullopt for an odd length or a character that is not a digit.
    [[nodiscard]] constexpr std::optional<std::vector<std::byte>> fromHex(std::string_view text)
    {
        std::vector<std::byte> bytes(text.size() / 2);
        if (!detail::decodeHex(text, bytes))
            return std::nullopt;
        return bytes;
    }

    /// Exactly `N` bytes, without allocating: `fromHexArray<32>(digest)`. std::nullopt unless `text` is `2 * N` digits.
    template <std::size_t N>
    [[nodiscard]] constexpr std::optional<std::array<std::byte, N>> fromHexArray(std::string_view text) noexcept
    {
        std::array<std::byte, N> bytes{};
        if (!detail::decodeHex(text, bytes))
            return std::nullopt;
        return bytes;
    }

    /// @}

    /// The `_hex` literal, for bytes known at compile time: file signatures, test vectors, protocol constants.
    /// ```cpp
    /// using NVLib::Encoding::Literals::operator""_hex;
    /// constexpr auto kPngSignature = "89504e470d0a1a0a"_hex;   // std::array<std::byte, 8>
    /// ```
    namespace Literals {

        /// The bytes of a hexadecimal literal, as a `std::array<std::byte, N>`. A literal that fromHex() refuses does not
        /// compile, in release too; `""_hex` is an empty array.
        template <detail::HexLiteral Text>
        [[nodiscard]] consteval auto operator""_hex() noexcept
        {
            return Text.bytes;
        }
    }
}
