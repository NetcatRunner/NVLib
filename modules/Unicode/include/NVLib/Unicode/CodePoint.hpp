/// @file
/// @brief Unicode::decodeUtf8(), Unicode::appendUtf8() and Unicode::toUtf8(): one code point from UTF-8, and back.
#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace NVLib::Unicode {

    /// `U+FFFD`, the character `�`: what replaces an invalid sequence when the text cannot be refused.
    inline constexpr char32_t kReplacementCharacter = 0xFFFD;

    /// What decodeUtf8() reads: a code point, and how many bytes to skip to reach the next one.
    struct DecodedCodePoint {
        char32_t value = 0;     ///< The code point, a scalar value.
        std::size_t size = 0;   ///< Its number of bytes, 1 to 4.

        /// Equal when the code points and the sizes are equal.
        [[nodiscard]] constexpr bool operator==(const DecodedCodePoint&) const = default;
    };

    /// @name Code points
    /// The numbers that Unicode gives to characters, the unit of this module. A visible character may have several: `é` can be
    /// `e` followed by an accent, and a flag is two.
    /// @{

    /// Whether text may contain `codePoint`: up to `U+10FFFF`, without the surrogates (`U+D800` to `U+DFFF`), which only UTF-16
    /// uses. Non-characters such as `U+FFFF` are scalar values.
    [[nodiscard]] constexpr bool isScalarValue(char32_t codePoint) noexcept
    {
        constexpr char32_t kFirstSurrogate = 0xD800;
        constexpr char32_t kLastSurrogate = 0xDFFF;
        constexpr char32_t kLastCodePoint = 0x10FFFF;

        return codePoint < kFirstSurrogate || (codePoint > kLastSurrogate && codePoint <= kLastCodePoint);
    }

    /// The number of bytes of `codePoint` in UTF-8, 1 to 4; 0 when it is not a scalar value.
    [[nodiscard]] constexpr std::size_t utf8Size(char32_t codePoint) noexcept
    {
        constexpr char32_t kLastOfOneByte = 0x7F;
        constexpr char32_t kLastOfTwoBytes = 0x7FF;
        constexpr char32_t kLastOfThreeBytes = 0xFFFF;

        if (codePoint <= kLastOfOneByte)
            return 1;
        if (codePoint <= kLastOfTwoBytes)
            return 2;
        if (!isScalarValue(codePoint))
            return 0;
        return codePoint <= kLastOfThreeBytes ? 3 : 4;
    }

    /// @}

    namespace detail {

        /// A sequence of 2 to 4 bytes: the first one has as many high bits set as the sequence has bytes; each of the others is
        /// `0b10`, then 6 bits. The high bits of the code point come first.
        inline constexpr unsigned kContinuation = 0x80;
        inline constexpr unsigned kContinuationMask = 0xC0;
        inline constexpr unsigned kContinuationValue = 0x3F;
        inline constexpr unsigned kContinuationBits = 6;

        /// The sequence of `Size` bytes, 2 to 4, that the first byte of `text` announces. `Size` is a template argument so that
        /// the compiler unrolls the loop: 2 to 3 times faster on Chinese text than a size known at run time.
        template <std::size_t Size>
        [[nodiscard]] constexpr std::optional<DecodedCodePoint> decodeSequence(std::string_view text) noexcept
        {
            constexpr unsigned kLeadValue = 0x7F >> Size;   // the bits of the first byte that are not its marker

            if (text.size() < Size)
                return std::nullopt;
            char32_t value = static_cast<unsigned char>(text.front()) & kLeadValue;
            for (std::size_t index = 1; index < Size; ++index) {
                const auto byte = static_cast<unsigned char>(text[index]);
                if ((byte & kContinuationMask) != kContinuation)
                    return std::nullopt;
                value = (value << kContinuationBits) | (byte & kContinuationValue);
            }
            if (utf8Size(value) != Size)   // an overlong form, a surrogate or beyond U+10FFFF
                return std::nullopt;
            return DecodedCodePoint{.value = value, .size = Size};
        }

        /// Appends the sequence of `Size` bytes, 2 to 4, of `codePoint`.
        template <std::size_t Size>
        constexpr void appendSequence(std::string& text, char32_t codePoint)
        {
            constexpr unsigned kLeadMarker = 0xFF ^ (0xFF >> Size);

            std::array<char, Size> bytes{};
            for (std::size_t index = Size - 1; index > 0; --index) {
                bytes[index] = static_cast<char>(kContinuation | (codePoint & kContinuationValue));
                codePoint >>= kContinuationBits;
            }
            bytes.front() = static_cast<char>(kLeadMarker | codePoint);
            text.append(bytes.data(), bytes.size());
        }
    }

    /// @name One code point in UTF-8
    /// By [RFC 3629](https://www.rfc-editor.org/rfc/rfc3629), strictly: each scalar value has one sequence of 1 to 4 bytes, and
    /// anything else is refused, never guessed. `U+0000` is a code point like another.
    /// @{

    /// The first code point of `text`; std::nullopt when it is empty or starts with an invalid sequence: an overlong form
    /// (`C0 AF` for `/`), a surrogate, a value beyond `U+10FFFF`, a continuation byte alone or a cut sequence. Never reads past
    /// the end of `text`.
    [[nodiscard]] constexpr std::optional<DecodedCodePoint> decodeUtf8(std::string_view text) noexcept
    {
        if (text.empty())
            return std::nullopt;
        const auto first = static_cast<unsigned char>(text.front());
        if (first < detail::kContinuation)   // ASCII
            return DecodedCodePoint{.value = first, .size = 1};

        switch (std::countl_one(first)) {
        case 2: return detail::decodeSequence<2>(text);
        case 3: return detail::decodeSequence<3>(text);
        case 4: return detail::decodeSequence<4>(text);
        default: return std::nullopt;
        }
    }

    /// Appends `codePoint` to `text`; false, with `text` unchanged, when it is not a scalar value.
    [[nodiscard]] constexpr bool appendUtf8(std::string& text, char32_t codePoint)
    {
        switch (utf8Size(codePoint)) {
        case 1: text.push_back(static_cast<char>(codePoint)); return true;
        case 2: detail::appendSequence<2>(text, codePoint); return true;
        case 3: detail::appendSequence<3>(text, codePoint); return true;
        case 4: detail::appendSequence<4>(text, codePoint); return true;
        default: return false;
        }
    }

    /// `codePoint` in UTF-8: `toUtf8(0x20AC)` gives `"€"`; std::nullopt when it is not a scalar value. In practice, no allocation:
    /// 4 bytes fit in the string itself.
    [[nodiscard]] constexpr std::optional<std::string> toUtf8(char32_t codePoint)
    {
        std::string text;
        if (!appendUtf8(text, codePoint))
            return std::nullopt;
        return text;
    }

    /// @}
}
