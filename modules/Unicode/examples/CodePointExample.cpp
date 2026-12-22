/// @file
/// @brief One code point with NVLib::Unicode: the escape of a JSON string, the glyphs of a text, input from outside.

#include <NVLib/Unicode/CodePoint.hpp>

#include <cstdint>
#include <cstdlib>
#include <print>
#include <string>
#include <string_view>

namespace Unicode = NVLib::Unicode;

int main()
{
    // The escape \u00e9 of a JSON string, written in UTF-8.
    constexpr char32_t kEscape = 0x00E9;
    std::string city = "Orl";
    if (Unicode::appendUtf8(city, kEscape))
        city += "ans";
    std::println("{}, {} bytes", city, city.size());   // Orléans, 8 bytes

    // Half of a surrogate pair is not a character: nothing is written.
    constexpr char32_t kHalfOfAPair = 0xD83D;
    std::println("{}", Unicode::appendUtf8(city, kHalfOfAPair));   // false

    // The code points of a text, to draw the glyph of each.
    std::string_view rest = "aé€😀";
    while (const auto decoded = Unicode::decodeUtf8(rest)) {
        std::println("U+{:04X}, size {}", static_cast<std::uint32_t>(decoded->value), decoded->size);
        rest.remove_prefix(decoded->size);
    }
    // U+0061, size 1
    // U+00E9, size 2
    // U+20AC, size 3
    // U+1F600, size 4

    // Input from outside: a '/' in two bytes gets around a path filter, and a cut text ends in the middle of a character.
    std::println("{}", Unicode::decodeUtf8("\xC0\xAF").has_value());   // false
    std::println("{}", Unicode::decodeUtf8("\xE2\x82").has_value());   // false

    // One code point as a string.
    std::println("{} {}", Unicode::toUtf8(U'€').value_or("?"), Unicode::toUtf8(Unicode::kReplacementCharacter).value_or("?"));   // € �

    return EXIT_SUCCESS;
}
