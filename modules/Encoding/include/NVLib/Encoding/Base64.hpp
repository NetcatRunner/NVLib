/// @file
/// @brief Encoding::toBase64() and Encoding::fromBase64(): bytes as Base64 text (RFC 4648), and back.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace NVLib::Encoding {

    /// The alphabet of a Base64 text, and its padding.
    enum class Base64Alphabet : std::uint8_t {
        Standard,   ///< RFC 4648 §4: `+` and `/`, with `=` padding. MIME, PEM, JSON, HTTP Basic.
        Url,        ///< RFC 4648 §5: `-` and `_`, without padding. URLs, file names, JWT.
    };

    namespace detail {

        inline constexpr std::string_view kBase64Standard = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        inline constexpr std::string_view kBase64Url = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        inline constexpr char kBase64Padding = '=';

        /// A group: 3 bytes of 8 bits, 4 digits of 6 bits.
        inline constexpr std::size_t kGroupBytes = 3;
        inline constexpr std::size_t kGroupDigits = 4;
        inline constexpr std::size_t kByteBits = 8;
        inline constexpr std::size_t kDigitBits = 6;
        inline constexpr std::uint32_t kDigitMask = 0x3F;
        inline constexpr std::uint8_t kNotBase64 = 0xFF;

        /// The 64 digits of `alphabet`, in the order of their values.
        [[nodiscard]] constexpr std::string_view base64Digits(Base64Alphabet alphabet) noexcept
        {
            return alphabet == Base64Alphabet::Url ? kBase64Url : kBase64Standard;
        }

        /// The value of each character in `Alphabet`, or kNotBase64; built at compile time.
        template <Base64Alphabet Alphabet>
        inline constexpr std::array<std::uint8_t, 256> kBase64Values = [] {
            std::array<std::uint8_t, 256> values{};
            values.fill(kNotBase64);
            const std::string_view digits = base64Digits(Alphabet);
            for (std::size_t value = 0; value < digits.size(); ++value)
                values[static_cast<unsigned char>(digits[value])] = static_cast<std::uint8_t>(value);
            return values;
        }();

        /// kBase64Values of `alphabet`.
        [[nodiscard]] constexpr const auto& base64Values(Base64Alphabet alphabet) noexcept
        {
            return alphabet == Base64Alphabet::Url ? kBase64Values<Base64Alphabet::Url> : kBase64Values<Base64Alphabet::Standard>;
        }

        /// The length of the Base64 text of `size` bytes: 4 characters per group begun, or without padding, 1 per 6 bits
        /// begun.
        [[nodiscard]] constexpr std::size_t base64Size(std::size_t size, bool padded) noexcept
        {
            return padded ? (size + kGroupBytes - 1) / kGroupBytes * kGroupDigits : ((size * kGroupDigits) + kGroupBytes - 1) / kGroupBytes;
        }

        /// The value of `bytes[index]`, a `char` or a `std::byte`.
        template <typename Bytes>
        [[nodiscard]] constexpr std::uint32_t byteAt(const Bytes& bytes, std::size_t index) noexcept
        {
            return static_cast<unsigned char>(bytes[index]);
        }

        /// Three bytes as the 24 bits of a group, the first one high.
        [[nodiscard]] constexpr std::uint32_t groupOfBytes(std::uint32_t first, std::uint32_t second, std::uint32_t third) noexcept
        {
            return (first << (2 * kByteBits)) | (second << kByteBits) | third;
        }

        /// toBase64() of a view of `char` or of `std::byte`.
        template <typename Bytes>
        [[nodiscard]] constexpr std::string toBase64(Bytes bytes, Base64Alphabet alphabet)
        {
            const std::string_view digits = base64Digits(alphabet);
            std::string text(base64Size(bytes.size(), alphabet == Base64Alphabet::Standard), kBase64Padding);   // padding in place
            auto out = text.begin();
            const auto put = [&](std::uint32_t group, std::size_t count) {   // the first `count` digits of `group`
                for (std::size_t digit = 0; digit < count; ++digit)
                    *out++ = digits[(group >> (kDigitBits * (kGroupDigits - 1 - digit))) & kDigitMask];
            };

            std::size_t index = 0;
            for (; index + kGroupBytes <= bytes.size(); index += kGroupBytes)   // whole groups: 3 bytes, 4 digits
                put(groupOfBytes(byteAt(bytes, index), byteAt(bytes, index + 1), byteAt(bytes, index + 2)), kGroupDigits);
            if (const std::size_t rest = bytes.size() - index; rest != 0)   // 1 or 2 bytes left: 2 or 3 digits
                put(groupOfBytes(byteAt(bytes, index), rest == 2 ? byteAt(bytes, index + 1) : 0, 0), rest + 1);
            return text;
        }

        /// fromBase64().
        [[nodiscard]] constexpr std::optional<std::vector<std::byte>> fromBase64(std::string_view text, Base64Alphabet alphabet)
        {
            std::size_t padding = 0;   // a third '=' is a character out of place
            if (text.ends_with("=="))
                padding = 2;
            else if (text.ends_with(kBase64Padding))
                padding = 1;
            if ((padding != 0 || alphabet == Base64Alphabet::Standard) && text.size() % kGroupDigits != 0)
                return std::nullopt;
            const std::string_view digits = text.substr(0, text.size() - padding);
            const std::size_t rest = digits.size() % kGroupDigits;
            if (rest == 1)
                return std::nullopt;

            const auto& values = base64Values(alphabet);
            std::vector<std::byte> bytes(digits.size() * kGroupBytes / kGroupDigits);
            auto out = bytes.begin();
            const auto put = [&](std::uint32_t bits, std::size_t count) {   // the low `count` bytes of `bits`, the high one first
                for (std::size_t byte = count; byte > 0; --byte)
                    *out++ = static_cast<std::byte>(bits >> (kByteBits * (byte - 1)));
            };

            std::uint32_t group = 0;
            for (std::size_t index = 0; index < digits.size(); ++index) {
                const std::uint8_t value = values[static_cast<unsigned char>(digits[index])];
                if (value == kNotBase64)
                    return std::nullopt;
                group = (group << kDigitBits) | value;
                if (index % kGroupDigits == kGroupDigits - 1) {   // a whole group: 4 digits, 3 bytes
                    put(group, kGroupBytes);
                    group = 0;
                }
            }
            if (rest != 0) {   // 2 or 3 digits left: 1 or 2 bytes, then 4 or 2 bits
                const std::size_t unusedBits = (rest * kDigitBits) % kByteBits;
                // Non-zero trailing bits: "Zh==" would be a second text of "f".
                if ((group & ((std::uint32_t{1} << unusedBits) - 1)) != 0)
                    return std::nullopt;
                put(group >> unusedBits, rest - 1);
            }
            return bytes;
        }
    }

    /// @name Base64
    /// [RFC 4648](https://www.rfc-editor.org/rfc/rfc4648): 4 characters per 3 bytes. Decoding is strict (§3.5): it refuses
    /// the other alphabet, whitespace, a misplaced `=` and non-zero trailing bits, so that bytes have a single text. Empty
    /// in, empty out; one allocation of the exact size.
    /// @warning Not constant-time: for secrets, use the import functions of Crypto, which decode in constant time.
    /// @{

    /// `bytes` as Base64 text: padded in the Standard alphabet, unpadded in the Url one.
    [[nodiscard]] constexpr std::string toBase64(std::span<const std::byte> bytes, Base64Alphabet alphabet = Base64Alphabet::Standard)
    {
        return detail::toBase64(bytes, alphabet);
    }

    /// The bytes of a string as Base64 text: `"Basic " + toBase64(user + ':' + password)`.
    [[nodiscard]] constexpr std::string toBase64(std::string_view bytes, Base64Alphabet alphabet = Base64Alphabet::Standard)
    {
        return detail::toBase64(bytes, alphabet);
    }

    /// The bytes of `text`; std::nullopt on the first thing the RFC does not allow. The Standard alphabet requires the
    /// padding; the Url one accepts it or its absence.
    [[nodiscard]] constexpr std::optional<std::vector<std::byte>> fromBase64(std::string_view text, Base64Alphabet alphabet = Base64Alphabet::Standard)
    {
        return detail::fromBase64(text, alphabet);
    }

    /// @}
}
