/// @file
/// @brief Encoding::toBase32() and Encoding::fromBase32(): bytes as Base32 text (RFC 4648, Crockford), and back.
#pragma once

#include <algorithm>
#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace NVLib::Encoding {

    /// The alphabet of a Base32 text, and its padding.
    enum class Base32Alphabet : std::uint8_t {
        Standard,    ///< RFC 4648 §6: `A` to `Z`, `2` to `7`, with `=` padding. Two-factor secrets.
        Crockford,   ///< Digits and letters without I, L, O and U, no padding. Codes typed by people.
    };

    namespace detail {

        inline constexpr std::string_view kBase32Standard = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
        inline constexpr std::string_view kBase32Crockford = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
        inline constexpr char kBase32Padding = '=';
        inline constexpr char kBase32Separator = '-';   // groups the characters of a Crockford code
        inline constexpr std::uint8_t kNotBase32 = 0xFF;

        /// A group: 5 bytes of 8 bits, 8 digits of 5 bits.
        inline constexpr std::size_t kBase32GroupBytes = 5;
        inline constexpr std::size_t kBase32GroupDigits = 8;
        inline constexpr unsigned kBase32DigitBits = 5;
        inline constexpr std::uint32_t kBase32DigitMask = 0x1F;

        /// The 32 digits of `alphabet`, in the order of their values.
        [[nodiscard]] constexpr std::string_view base32Digits(Base32Alphabet alphabet) noexcept
        {
            return alphabet == Base32Alphabet::Crockford ? kBase32Crockford : kBase32Standard;
        }

        /// The value of each character as a digit of `Alphabet`, in either case, or kNotBase32; in Crockford, `I` and `L`
        /// are `1` and `O` is `0`. Built at compile time.
        template <Base32Alphabet Alphabet>
        inline constexpr std::array<std::uint8_t, 256> kBase32Values = [] {
            std::array<std::uint8_t, 256> values{};
            values.fill(kNotBase32);
            const auto set = [&values](char digit, std::size_t value) {   // in upper and lower case
                values[static_cast<unsigned char>(digit)] = static_cast<std::uint8_t>(value);
                if (digit >= 'A' && digit <= 'Z')
                    values[static_cast<unsigned char>(digit - 'A' + 'a')] = static_cast<std::uint8_t>(value);
            };

            const std::string_view digits = base32Digits(Alphabet);
            for (std::size_t value = 0; value < digits.size(); ++value)
                set(digits[value], value);
            if constexpr (Alphabet == Base32Alphabet::Crockford) {
                set('I', 1);
                set('L', 1);
                set('O', 0);
            }
            return values;
        }();

        /// toBase32() of a view of `char` or of `std::byte`.
        template <typename Bytes>
        [[nodiscard]] constexpr std::string toBase32(Bytes bytes, Base32Alphabet alphabet)
        {
            const std::string_view digits = base32Digits(alphabet);
            const std::size_t size = alphabet == Base32Alphabet::Standard
                                         ? (bytes.size() + kBase32GroupBytes - 1) / kBase32GroupBytes * kBase32GroupDigits
                                         : ((bytes.size() * CHAR_BIT) + kBase32DigitBits - 1) / kBase32DigitBits;
            std::string text(size, kBase32Padding);   // padding in place
            auto out = text.begin();
            std::uint32_t bits = 0;   // the bits read, of which the low `bitCount` are not written yet
            unsigned bitCount = 0;
            for (const auto byte : bytes) {
                bits = (bits << CHAR_BIT) | static_cast<unsigned char>(byte);
                bitCount += CHAR_BIT;
                while (bitCount >= kBase32DigitBits) {
                    bitCount -= kBase32DigitBits;
                    *out++ = digits[(bits >> bitCount) & kBase32DigitMask];
                }
            }
            if (bitCount != 0)   // the last bits, completed with zeros
                *out = digits[(bits << (kBase32DigitBits - bitCount)) & kBase32DigitMask];
            return text;
        }

        /// fromBase32().
        [[nodiscard]] constexpr std::optional<std::vector<std::byte>> fromBase32(std::string_view text, Base32Alphabet alphabet)
        {
            const bool isCrockford = alphabet == Base32Alphabet::Crockford;
            std::string_view digits = text;
            if (const std::size_t padding = text.find(kBase32Padding); padding != std::string_view::npos && !isCrockford) {
                // All of the padding: up to a whole group, less than a group of `=`, and nothing after it.
                digits = text.substr(0, padding);
                if (text.size() % kBase32GroupDigits != 0 || digits.size() % kBase32GroupDigits == 0
                    || text.find_first_not_of(kBase32Padding, padding) != std::string_view::npos)
                    return std::nullopt;
            }
            std::size_t digitCount = digits.size();
            if (isCrockford)
                digitCount -= static_cast<std::size_t>(std::ranges::count(digits, kBase32Separator));
            if ((digitCount * kBase32DigitBits) % CHAR_BIT >= kBase32DigitBits)   // a last digit that ends no byte
                return std::nullopt;

            const auto& values = isCrockford ? kBase32Values<Base32Alphabet::Crockford> : kBase32Values<Base32Alphabet::Standard>;
            std::vector<std::byte> bytes(digitCount * kBase32DigitBits / CHAR_BIT);
            auto out = bytes.begin();
            std::uint32_t bits = 0;   // the bits read, of which the low `bitCount` are not written yet
            unsigned bitCount = 0;
            for (const char digit : digits) {
                if (isCrockford && digit == kBase32Separator)
                    continue;
                const std::uint8_t value = values[static_cast<unsigned char>(digit)];
                if (value == kNotBase32)
                    return std::nullopt;
                bits = (bits << kBase32DigitBits) | value;
                bitCount += kBase32DigitBits;
                if (bitCount >= CHAR_BIT) {
                    bitCount -= CHAR_BIT;
                    *out++ = static_cast<std::byte>(bits >> bitCount);
                }
            }
            // Non-zero trailing bits: "MZ======" would be a second text of "f".
            if ((bits & ((std::uint32_t{1} << bitCount) - 1)) != 0)
                return std::nullopt;
            return bytes;
        }
    }

    /// @name Base32
    /// [RFC 4648](https://www.rfc-editor.org/rfc/rfc4648) and [Crockford](https://www.crockford.com/base32.html): 8
    /// characters per 5 bytes, letters and digits only, written in upper case and read in either case. Decoding is otherwise
    /// strict: another character, an impossible length or non-zero trailing bits are refused. Empty in, empty out; one
    /// allocation of the exact size.
    /// @warning Not constant-time: for secrets, use the import functions of Crypto, which decode in constant time.
    /// @{

    /// `bytes` as Base32 text: padded in the Standard alphabet, unpadded in the Crockford one.
    [[nodiscard]] constexpr std::string toBase32(std::span<const std::byte> bytes, Base32Alphabet alphabet = Base32Alphabet::Standard)
    {
        return detail::toBase32(bytes, alphabet);
    }

    /// The bytes of a string as Base32 text: `toBase32(invitation, Base32Alphabet::Crockford)`.
    [[nodiscard]] constexpr std::string toBase32(std::string_view bytes, Base32Alphabet alphabet = Base32Alphabet::Standard)
    {
        return detail::toBase32(bytes, alphabet);
    }

    /// The bytes of `text`; std::nullopt on the first thing its alphabet does not allow. Standard accepts all of the padding
    /// or none; Crockford reads `I` and `L` as `1` and `O` as `0`, and skips the hyphens: `7edc-mlty` is `7EDCM1TY`.
    [[nodiscard]] constexpr std::optional<std::vector<std::byte>> fromBase32(std::string_view text, Base32Alphabet alphabet = Base32Alphabet::Standard)
    {
        return detail::fromBase32(text, alphabet);
    }

    /// @}
}
