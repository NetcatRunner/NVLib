/// @file
/// @brief Encoding::hexDump(): bytes as offsets, hexadecimal and text side by side, to read a packet or a file.
#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace NVLib::Encoding {

    /// What hexDump() shows: `{.firstOffset = 0x100, .maxBytes = 64}` for a part of a file.
    struct HexDumpOptions {
        // NOLINTBEGIN(readability-magic-numbers): each member names its default value
        std::size_t bytesPerLine = 16;   ///< 0 is an `assert`.
        std::size_t firstOffset = 0;     ///< The offset shown for the first byte.
        std::size_t maxBytes = 4096;     ///< Beyond, the dump stops and says how many bytes are left.
        // NOLINTEND(readability-magic-numbers)
    };

    namespace detail {

        inline constexpr std::string_view kDumpDigits = "0123456789abcdef";
        inline constexpr std::size_t kDumpOffsetDigits = 8;   // more beyond 4 GiB
        inline constexpr std::size_t kDumpDigitBits = 4;
        inline constexpr std::size_t kLargestDumpLine = std::numeric_limits<std::size_t>::max() / 16;   // beyond, the size overflows
        inline constexpr std::size_t kLongestDumpEnd = std::string_view("... 18446744073709551615 more bytes\n").size();

        /// hexDump() of a view of `char` or of `std::byte`.
        template <typename Bytes>
        [[nodiscard]] constexpr std::string hexDump(Bytes bytes, const HexDumpOptions& options)
        {
            assert(options.bytesPerLine != 0 && "hexDump(): bytesPerLine is 0");
            // With asserts off, 0 is 1, and a line that no memory can hold is std::bad_alloc.
            const std::size_t bytesPerLine = std::clamp(options.bytesPerLine, std::size_t{1}, kLargestDumpLine);
            const std::size_t shown = std::min(bytes.size(), options.maxBytes);
            const std::size_t left = bytes.size() - shown;
            const std::size_t lines = (shown + bytesPerLine - 1) / bytesPerLine;

            // Every offset has the digits of the largest one, so that the columns do not move.
            const std::size_t lastOffset = options.firstOffset + (lines == 0 ? 0 : (lines - 1) * bytesPerLine);
            const auto offsetBits = static_cast<std::size_t>(std::bit_width(options.firstOffset | lastOffset));
            const std::size_t offsetDigits = std::max(kDumpOffsetDigits, (offsetBits + kDumpDigitBits - 1) / kDumpDigitBits);

            // A line: the offset, 2 spaces, "xx " for each byte, a space in the middle, a space, then the text between bars.
            const std::size_t middle = (bytesPerLine + 1) / 2;
            const std::size_t bar = offsetDigits + 2 + (3 * bytesPerLine) + 2;
            const std::size_t size = (lines * (bar + 3)) + shown;   // 3: the two bars and the '\n'

            std::string text;
            text.reserve(size + (left == 0 ? 0 : kLongestDumpEnd));
            text.resize(size, ' ');   // the gaps, and the padding of the last line

            const std::span<char> out(text);
            std::size_t line = 0;   // where the line starts in `out`
            for (std::size_t start = 0; start < shown; start += bytesPerLine) {
                std::size_t offset = options.firstOffset + start;
                for (std::size_t digit = offsetDigits; digit > 0; --digit) {
                    out[line + digit - 1] = kDumpDigits[offset % kDumpDigits.size()];
                    offset /= kDumpDigits.size();
                }

                const std::size_t count = std::min(bytesPerLine, shown - start);
                std::size_t column = line + offsetDigits + 2;
                std::size_t character = line + bar;
                out[character++] = '|';
                for (std::size_t index = 0; index < count; ++index) {
                    if (index == middle)
                        ++column;
                    const auto byte = static_cast<unsigned char>(bytes[start + index]);
                    out[column] = kDumpDigits[byte / kDumpDigits.size()];
                    out[column + 1] = kDumpDigits[byte % kDumpDigits.size()];
                    column += 3;
                    out[character++] = byte >= ' ' && byte <= '~' ? static_cast<char>(byte) : '.';   // printable ASCII, or a dot
                }
                out[character] = '|';
                out[character + 1] = '\n';
                line = character + 2;
            }

            if (left != 0) {
                std::array<char, std::numeric_limits<std::size_t>::digits10 + 1> digits{};
                const std::string_view number(digits.data(), std::to_chars(digits.data(), std::to_address(digits.end()), left).ptr);
                text.append("... ").append(number).append(left == 1 ? " more byte\n" : " more bytes\n");
            }
            return text;
        }
    }

    /// @name Hex dump
    /// The layout of `hexdump -C`: the offset, the bytes with a wider gap in the middle, then the text, with `.` for a byte
    /// that is not printable ASCII.
    /// ```
    /// 00000000  47 45 54 20 2f 20 48 54  54 50 2f 31 2e 31 0d 0a  |GET / HTTP/1.1..|
    /// ```
    /// Every line ends with `\n` and is written, even repeated, so two dumps compare line by line. Empty in, empty out; one
    /// allocation.
    /// @warning It shows everything: never dump a secret in a log.
    /// @{

    /// `bytes` as lines to print or to log: `hexDump(packet)`. Beyond `maxBytes`, the last line is `... 1234 more bytes`.
    [[nodiscard]] constexpr std::string hexDump(std::span<const std::byte> bytes, const HexDumpOptions& options = {})
    {
        return detail::hexDump(bytes, options);
    }

    /// The bytes of a string as lines to print or to log: `hexDump(response, {.maxBytes = 256})`.
    [[nodiscard]] constexpr std::string hexDump(std::string_view bytes, const HexDumpOptions& options = {})
    {
        return detail::hexDump(bytes, options);
    }

    /// @}
}
