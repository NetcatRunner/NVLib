#include <NVLib/Unicode/CodePoint.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Unicode = NVLib::Unicode;

namespace {

    /// A code point and its bytes in UTF-8.
    struct Sample {
        char32_t codePoint;
        std::string_view utf8;
    };

    /// The first and the last code point of each size, both sides of the surrogates, non-characters, and one letter of each size.
    constexpr std::array kSamples = {
        Sample{.codePoint = 0x0000, .utf8 = {"\0", 1}},
        Sample{.codePoint = U'A', .utf8 = "A"},
        Sample{.codePoint = 0x007F, .utf8 = "\x7F"},
        Sample{.codePoint = 0x0080, .utf8 = "\xC2\x80"},
        Sample{.codePoint = U'é', .utf8 = "\xC3\xA9"},
        Sample{.codePoint = 0x07FF, .utf8 = "\xDF\xBF"},
        Sample{.codePoint = 0x0800, .utf8 = "\xE0\xA0\x80"},
        Sample{.codePoint = U'€', .utf8 = "\xE2\x82\xAC"},
        Sample{.codePoint = 0xD7FF, .utf8 = "\xED\x9F\xBF"},   // before the surrogates
        Sample{.codePoint = 0xE000, .utf8 = "\xEE\x80\x80"},   // after them
        Sample{.codePoint = 0xFDD0, .utf8 = "\xEF\xB7\x90"},   // a non-character
        Sample{.codePoint = 0xFFFF, .utf8 = "\xEF\xBF\xBF"},   // another one
        Sample{.codePoint = 0x10000, .utf8 = "\xF0\x90\x80\x80"},
        Sample{.codePoint = U'😀', .utf8 = "\xF0\x9F\x98\x80"},
        Sample{.codePoint = 0x10FFFF, .utf8 = "\xF4\x8F\xBF\xBF"},
    };

    /// The surrogates and the values beyond U+10FFFF: their limits.
    constexpr std::array<char32_t, 7> kNotScalarValues = {0xD800, 0xDBFF, 0xDC00, 0xDFFF, 0x110000, 0x7FFFFFFF, 0xFFFFFFFF};

    /// Whether each sample is written as its bytes, and read back from them.
    constexpr bool goesBothWays(const Sample& sample)
    {
        const Unicode::DecodedCodePoint decoded{.value = sample.codePoint, .size = sample.utf8.size()};
        return Unicode::utf8Size(sample.codePoint) == sample.utf8.size() && Unicode::toUtf8(sample.codePoint) == sample.utf8
               && Unicode::decodeUtf8(sample.utf8) == decoded;
    }

    /// decodeUtf8() of a copy of `text` that ends with its allocation: AddressSanitizer stops any read past the end.
    std::optional<Unicode::DecodedCodePoint> decodeAlone(std::string_view text)
    {
        const std::vector<char> bytes(text.begin(), text.end());
        return Unicode::decodeUtf8(std::string_view(bytes));
    }

    /// `text` in hexadecimal, for the message of a failure.
    std::string describe(std::string_view text)
    {
        std::string bytes;
        for (const char byte : text)
            bytes += std::format("{:02X} ", static_cast<unsigned char>(byte));
        return bytes;
    }

    /// The bytes that may start a sequence, by the table 3-7 of the Unicode standard. The third and the fourth byte go from 80 to
    /// BF.
    struct WellFormed {
        unsigned firstLow;
        unsigned firstHigh;
        unsigned secondLow;
        unsigned secondHigh;
        std::size_t size;
    };
    constexpr std::array kWellFormed = {
        WellFormed{.firstLow = 0x00, .firstHigh = 0x7F, .secondLow = 0x00, .secondHigh = 0xFF, .size = 1},   // any second byte: not read
        WellFormed{.firstLow = 0xC2, .firstHigh = 0xDF, .secondLow = 0x80, .secondHigh = 0xBF, .size = 2},
        WellFormed{.firstLow = 0xE0, .firstHigh = 0xE0, .secondLow = 0xA0, .secondHigh = 0xBF, .size = 3},
        WellFormed{.firstLow = 0xE1, .firstHigh = 0xEC, .secondLow = 0x80, .secondHigh = 0xBF, .size = 3},
        WellFormed{.firstLow = 0xED, .firstHigh = 0xED, .secondLow = 0x80, .secondHigh = 0x9F, .size = 3},
        WellFormed{.firstLow = 0xEE, .firstHigh = 0xEF, .secondLow = 0x80, .secondHigh = 0xBF, .size = 3},
        WellFormed{.firstLow = 0xF0, .firstHigh = 0xF0, .secondLow = 0x90, .secondHigh = 0xBF, .size = 4},
        WellFormed{.firstLow = 0xF1, .firstHigh = 0xF3, .secondLow = 0x80, .secondHigh = 0xBF, .size = 4},
        WellFormed{.firstLow = 0xF4, .firstHigh = 0xF4, .secondLow = 0x80, .secondHigh = 0x8F, .size = 4},
    };

    /// The size of the sequence that starts with `first` and `second`, by that table; 0 when there is none.
    std::size_t wellFormedSize(unsigned first, unsigned second)
    {
        const auto matches = [first, second](const WellFormed& row) {
            return first >= row.firstLow && first <= row.firstHigh && second >= row.secondLow && second <= row.secondHigh;
        };
        const auto* const row = std::ranges::find_if(kWellFormed, matches);
        return row == kWellFormed.end() ? 0 : row->size;
    }

}

// ── Compile time ─────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(std::ranges::all_of(kSamples, goesBothWays));
static_assert(std::ranges::none_of(kNotScalarValues, Unicode::isScalarValue));
static_assert(!Unicode::decodeUtf8("").has_value());
static_assert(!Unicode::decodeUtf8("\xC0\xAF").has_value());
static_assert(!Unicode::toUtf8(kNotScalarValues.front()).has_value());
static_assert(Unicode::toUtf8(Unicode::kReplacementCharacter) == "\xEF\xBF\xBD");
static_assert(noexcept(Unicode::decodeUtf8("")) && noexcept(Unicode::utf8Size(U'A')) && noexcept(Unicode::isScalarValue(U'A')));

// ── isScalarValue(), utf8Size() ──────────────────────────────────────────────────────────────────────────────────────

TEST(UnicodeCodePointTests, AcceptsEveryCodePointButTheSurrogates)
{
    for (const Sample& sample : kSamples)
        EXPECT_TRUE(Unicode::isScalarValue(sample.codePoint)) << describe(sample.utf8);
    for (const char32_t codePoint : kNotScalarValues)
        EXPECT_FALSE(Unicode::isScalarValue(codePoint)) << static_cast<std::uint32_t>(codePoint);
}

TEST(UnicodeCodePointTests, GivesTheSizeInUtf8)
{
    for (const Sample& sample : kSamples)
        EXPECT_EQ(Unicode::utf8Size(sample.codePoint), sample.utf8.size()) << describe(sample.utf8);
    for (const char32_t codePoint : kNotScalarValues)
        EXPECT_EQ(Unicode::utf8Size(codePoint), 0U) << static_cast<std::uint32_t>(codePoint);
}

// ── decodeUtf8() ─────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(UnicodeCodePointTests, ReadsTheLimitsOfEachSize)
{
    for (const Sample& sample : kSamples) {
        const Unicode::DecodedCodePoint expected{.value = sample.codePoint, .size = sample.utf8.size()};
        EXPECT_EQ(decodeAlone(sample.utf8), expected) << describe(sample.utf8);
    }
}

TEST(UnicodeCodePointTests, ReadsOnlyTheFirstCodePoint)
{
    EXPECT_EQ(Unicode::decodeUtf8("é€"), (Unicode::DecodedCodePoint{.value = U'é', .size = 2}));
    EXPECT_EQ(Unicode::decodeUtf8("a\xFF"), (Unicode::DecodedCodePoint{.value = U'a', .size = 1}));
    EXPECT_EQ(Unicode::decodeUtf8({"\0a", 2}), (Unicode::DecodedCodePoint{.value = U'\0', .size = 1}));
}

TEST(UnicodeCodePointTests, WalksOverATextBySize)
{
    std::string_view rest = "aé€😀";
    for (const char32_t expected : {U'a', U'é', U'€', U'😀'}) {
        const auto decoded = Unicode::decodeUtf8(rest).value_or(Unicode::DecodedCodePoint());
        EXPECT_EQ(decoded.value, expected);
        rest.remove_prefix(decoded.size);
    }

    EXPECT_TRUE(rest.empty());
}

TEST(UnicodeCodePointTests, RefusesInvalidSequences)
{
    constexpr std::array<std::string_view, 20> kInvalid = {
        "",
        "\xC0\xAF",                   // '/' in two bytes
        "\xC1\xBF",                   // U+007F in two bytes
        "\xE0\x80\xAF",               // '/' in three bytes
        "\xE0\x9F\xBF",               // U+07FF in three bytes
        "\xF0\x80\x80\xAF",           // '/' in four bytes
        "\xF0\x8F\xBF\xBF",           // U+FFFF in four bytes
        "\xED\xA0\x80",               // U+D800, the first surrogate
        "\xED\xBF\xBF",               // U+DFFF, the last one
        "\xED\xA0\xBD\xED\xB8\x80",   // U+1F600 as two surrogates (CESU-8)
        "\xF4\x90\x80\x80",           // U+110000
        "\xF5\x80\x80\x80",
        "\xF7\xBF\xBF\xBF",
        "\xF8\x88\x80\x80\x80",       // the forms of 5 and 6 bytes, of before RFC 3629
        "\xFC\x84\x80\x80\x80\x80",
        "\xFE",
        "\xFF",
        "\x80",                       // a continuation byte alone
        "\xBF",
        "\x80\x41",
    };

    for (const std::string_view text : kInvalid)
        EXPECT_FALSE(decodeAlone(text).has_value()) << describe(text);
}

TEST(UnicodeCodePointTests, RefusesASequenceCutAfterEachByte)
{
    for (const Sample& sample : kSamples) {
        for (std::size_t size = 0; size < sample.utf8.size(); ++size)
            EXPECT_FALSE(decodeAlone(sample.utf8.substr(0, size)).has_value()) << describe(sample.utf8) << "cut to " << size;
    }
}

TEST(UnicodeCodePointTests, RefusesAByteThatDoesNotContinueTheSequence)
{
    constexpr std::array<char, 5> kOthers = {'\0', 'a', '\x7F', '\xC0', '\xFF'};

    for (const Sample& sample : kSamples) {
        for (std::size_t index = 1; index < sample.utf8.size(); ++index) {
            for (const char other : kOthers) {
                std::string text(sample.utf8);
                text[index] = other;
                EXPECT_FALSE(decodeAlone(text).has_value()) << describe(text);
            }
        }
    }
}

TEST(UnicodeCodePointTests, FollowsTheTableOfWellFormedSequences)
{
    constexpr unsigned kByteValues = 256;

    for (unsigned first = 0; first < kByteValues; ++first) {
        for (unsigned second = 0; second < kByteValues; ++second) {
            const std::array bytes = {static_cast<char>(first), static_cast<char>(second), '\x80', '\x80'};
            const auto decoded = Unicode::decodeUtf8(std::string_view(bytes));
            EXPECT_EQ(decoded.has_value() ? decoded->size : 0, wellFormedSize(first, second)) << first << ' ' << second;
        }
    }
}

// ── appendUtf8(), toUtf8() ───────────────────────────────────────────────────────────────────────────────────────────

TEST(UnicodeCodePointTests, WritesTheLimitsOfEachSize)
{
    for (const Sample& sample : kSamples)
        EXPECT_EQ(Unicode::toUtf8(sample.codePoint), sample.utf8) << describe(sample.utf8);
}

TEST(UnicodeCodePointTests, AppendsAfterTheText)
{
    std::string text = "caf";
    EXPECT_TRUE(Unicode::appendUtf8(text, U'é'));
    EXPECT_TRUE(Unicode::appendUtf8(text, U' '));
    EXPECT_TRUE(Unicode::appendUtf8(text, U'€'));
    EXPECT_TRUE(Unicode::appendUtf8(text, U'😀'));

    EXPECT_EQ(text, "café €😀");
}

TEST(UnicodeCodePointTests, WritesNothingForWhatIsNotAScalarValue)
{
    std::string text = "abc";
    for (const char32_t codePoint : kNotScalarValues) {
        EXPECT_FALSE(Unicode::appendUtf8(text, codePoint)) << static_cast<std::uint32_t>(codePoint);
        EXPECT_EQ(Unicode::toUtf8(codePoint), std::nullopt) << static_cast<std::uint32_t>(codePoint);
    }

    EXPECT_EQ(text, "abc");
}

TEST(UnicodeCodePointTests, KeepsTheTextInTheStringItself)
{
    // A string that allocated would have a larger capacity than an empty one.
    for (const Sample& sample : kSamples)
        EXPECT_EQ(Unicode::toUtf8(sample.codePoint).value_or("").capacity(), std::string().capacity()) << describe(sample.utf8);
}

// ── Both ways ────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(UnicodeCodePointTests, ReadsBackEveryScalarValue)
{
    constexpr char32_t kEnd = 0x110000;
    constexpr std::size_t kScalarValues = 0x110000 - 0x800;   // without the surrogates

    std::size_t count = 0;
    std::string text;
    for (char32_t codePoint = 0; codePoint < kEnd; ++codePoint) {
        text.clear();
        if (!Unicode::appendUtf8(text, codePoint))
            continue;
        ++count;
        ASSERT_EQ(Unicode::decodeUtf8(text), (Unicode::DecodedCodePoint{.value = codePoint, .size = text.size()})) << describe(text);
    }

    EXPECT_EQ(count, kScalarValues);
}
