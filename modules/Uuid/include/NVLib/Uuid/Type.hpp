/// @file
/// @brief Uuid::Uuid, a unique identifier of 16 bytes (RFC 9562), Uuid::parse() and Uuid::toString(); the `_uuid` literal.
#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace NVLib::Uuid {

    /// A unique identifier of 16 bytes, passed by value: `parse("f81d4fae-7dec-11d0-a765-00a0c91e6bf6")`. It holds any value,
    /// whatever its version and its variant, and is a key of `std::map` and `std::unordered_map`.
    /// @warning It identifies, it does not protect: for a token or a secret, use `Crypto::randomToken()`.
    class Uuid final {
    public:
        /// The number of bytes.
        static constexpr std::size_t kSize = 16;

        /// The nil identifier: only zeros.
        constexpr Uuid() noexcept = default;

        /// Holds `bytes`, in the order of the text.
        constexpr explicit Uuid(const std::array<std::byte, kSize>& bytes) noexcept : _bytes(bytes) {}

        /// The bytes, in the order of the text, the same on every machine: for a file, a packet or a database.
        /// @warning The reference lives as long as the object: `const auto& bytes = Uuid().bytes();` dangles.
        [[nodiscard]] constexpr const std::array<std::byte, kSize>& bytes() const noexcept { return _bytes; }

        /// Whether every byte is zero.
        [[nodiscard]] constexpr bool isNil() const noexcept { return *this == Uuid(); }

        /// The version field, 0 to 15: 4 for a random identifier, 7 for one ordered by time. It means something only for an
        /// identifier that follows the RFC.
        [[nodiscard]] constexpr unsigned version() const noexcept
        {
            constexpr std::size_t kVersionByte = 6;
            constexpr unsigned kVersionShift = 4;
            return std::to_integer<unsigned>(_bytes[kVersionByte] >> kVersionShift);
        }

        /// Equal when the 16 bytes are equal.
        [[nodiscard]] constexpr bool operator==(const Uuid&) const noexcept = default;

        /// Ordered like the bytes, hence like the text; for version 7, by date of creation.
        [[nodiscard]] constexpr auto operator<=>(const Uuid&) const noexcept = default;

    private:
        std::array<std::byte, kSize> _bytes{};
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

        /// The canonical text, `f81d4fae-7dec-11d0-a765-00a0c91e6bf6`: its size, its hyphens, and the first digit of each byte.
        inline constexpr std::size_t kTextSize = 36;
        inline constexpr std::array<std::size_t, 4> kHyphenPositions = {8, 13, 18, 23};
        inline constexpr std::array<std::size_t, Uuid::kSize> kDigitPositions = {0, 2, 4, 6, 9, 11, 14, 16, 19, 21, 24, 26, 28, 30, 32, 34};

        /// The text of `uuid`, without allocating: for toString() and the formatter.
        [[nodiscard]] constexpr std::array<char, kTextSize> toChars(const Uuid& uuid) noexcept
        {
            std::array<char, kTextSize> text{};
            text.fill('-');
            for (std::size_t index = 0; index < Uuid::kSize; ++index) {
                const auto byte = std::to_integer<unsigned>(uuid.bytes()[index]);
                const std::size_t position = kDigitPositions[index];
                text[position] = kLowerHexDigits[byte >> kHexDigitBits];
                text[position + 1] = kLowerHexDigits[byte & kHexDigitMask];
            }
            return text;
        }

        /// Not `constexpr`: a `_uuid` literal that calls it does not compile, and its name says why.
        void theLiteralIsNotACanonicalUuid();
    }

    /// @name Text
    /// The canonical form of RFC 9562: 32 hexadecimal digits and 4 hyphens, `f81d4fae-7dec-11d0-a765-00a0c91e6bf6`.
    /// @{

    /// The identifier written in `text`, in either case; std::nullopt for anything else, such as braces, `urn:uuid:`, a
    /// missing hyphen or a space.
    [[nodiscard]] constexpr std::optional<Uuid> parse(std::string_view text) noexcept
    {
        if (text.size() != detail::kTextSize)
            return std::nullopt;
        if (!std::ranges::all_of(detail::kHyphenPositions, [text](std::size_t position) { return text[position] == '-'; }))
            return std::nullopt;

        std::array<std::byte, Uuid::kSize> bytes{};
        for (std::size_t index = 0; index < bytes.size(); ++index) {
            const std::size_t position = detail::kDigitPositions[index];
            const std::uint8_t high = detail::kHexValues[static_cast<unsigned char>(text[position])];
            const std::uint8_t low = detail::kHexValues[static_cast<unsigned char>(text[position + 1])];
            if (high == detail::kNotHex || low == detail::kNotHex)
                return std::nullopt;
            bytes[index] = static_cast<std::byte>((high << detail::kHexDigitBits) | low);
        }
        return Uuid(bytes);
    }

    /// The 36 characters of `uuid`, in lower case, in one allocation; parse() reads them back.
    [[nodiscard]] constexpr std::string toString(const Uuid& uuid)
    {
        const auto text = detail::toChars(uuid);
        return {text.begin(), text.end()};
    }

    /// @}

    /// The `_uuid` literal, for identifiers known at compile time: types of assets, plugins, tests.
    /// ```cpp
    /// using NVLib::Uuid::Literals::operator""_uuid;
    /// constexpr NVLib::Uuid::Uuid kTextureType = "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid;
    /// ```
    namespace Literals {

        /// The identifier of a literal. A literal that parse() refuses does not compile, in release too.
        [[nodiscard]] consteval Uuid operator""_uuid(const char* text, std::size_t size) noexcept
        {
            const std::optional<Uuid> uuid = parse(std::string_view(text, size));
            if (!uuid.has_value())
                detail::theLiteralIsNotACanonicalUuid();
            return uuid.value_or(Uuid());
        }
    }
}

/// Hashes the 16 bytes of an identifier.
/// @warning Like `std::hash`, it changes with the standard library: never store or send it.
template <>
struct std::hash<NVLib::Uuid::Uuid> {
    [[nodiscard]] std::size_t operator()(const NVLib::Uuid::Uuid& uuid) const noexcept
    {
        const auto chars = std::bit_cast<std::array<char, NVLib::Uuid::Uuid::kSize>>(uuid.bytes());
        return std::hash<std::string_view>{}(std::string_view(chars));
    }
};
