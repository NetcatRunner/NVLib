#include <NVLib/Encoding/Base32.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Encoding = NVLib::Encoding;

using Encoding::Base32Alphabet;

namespace {

    /// Bytes and their Base32 text, in both alphabets.
    struct Vector final {
        std::string_view bytes;
        std::string_view standard;
        std::string_view crockford;
    };

    /// The test vectors of RFC 4648 §10, with their Crockford text.
    constexpr std::array kRfcVectors = {
        Vector{.bytes = "", .standard = "", .crockford = ""},
        Vector{.bytes = "f", .standard = "MY======", .crockford = "CR"},
        Vector{.bytes = "fo", .standard = "MZXQ====", .crockford = "CSQG"},
        Vector{.bytes = "foo", .standard = "MZXW6===", .crockford = "CSQPY"},
        Vector{.bytes = "foob", .standard = "MZXW6YQ=", .crockford = "CSQPYRG"},
        Vector{.bytes = "fooba", .standard = "MZXW6YTB", .crockford = "CSQPYRK1"},
        Vector{.bytes = "foobar", .standard = "MZXW6YTBOI======", .crockford = "CSQPYRK1E8"},
    };

    /// The bytes of `text`, one per character.
    constexpr std::vector<std::byte> bytesOf(std::string_view text)
    {
        std::vector<std::byte> bytes;
        bytes.reserve(text.size());
        for (const char character : text)
            bytes.push_back(static_cast<std::byte>(character));
        return bytes;
    }

    /// Whether fromBase32() of `text` gives the bytes of `expected`.
    constexpr bool decodesTo(std::string_view text, std::string_view expected, Base32Alphabet alphabet = Base32Alphabet::Standard)
    {
        const auto bytes = Encoding::fromBase32(text, alphabet);
        return bytes.has_value() && *bytes == bytesOf(expected);
    }

    /// Whether every vector of RFC 4648 §10 encodes and decodes as it should, in both alphabets.
    constexpr bool passesTheRfcVectors()
    {
        return std::ranges::all_of(kRfcVectors, [](const Vector& vector) {
            return Encoding::toBase32(vector.bytes) == vector.standard && Encoding::toBase32(vector.bytes, Base32Alphabet::Crockford) == vector.crockford
                && decodesTo(vector.standard, vector.bytes) && decodesTo(vector.crockford, vector.bytes, Base32Alphabet::Crockford);
        });
    }

    /// `text` in lower case.
    std::string lowerCase(std::string_view text)
    {
        std::string lower(text);
        for (char& character : lower) {
            if (character >= 'A' && character <= 'Z')
                character = static_cast<char>(character - 'A' + 'a');
        }
        return lower;
    }

    /// The 256 values of a byte, in order.
    std::vector<std::byte> everyByte()
    {
        constexpr std::size_t kByteValues = 256;

        std::vector<std::byte> bytes(kByteValues);
        for (std::size_t value = 0; value < bytes.size(); ++value)
            bytes[value] = static_cast<std::byte>(value);
        return bytes;
    }

    constexpr std::array kAlphabets = {Base32Alphabet::Standard, Base32Alphabet::Crockford};

    constexpr std::size_t kGroupBytes = 5;

    constexpr std::array kLastDigits = {std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}};   // digit 31

}

// ── toBase32() ───────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Encoding::toBase32("foobar") == "MZXW6YTBOI======");
static_assert(Encoding::toBase32("foobar", Base32Alphabet::Crockford) == "CSQPYRK1E8");
static_assert(Encoding::toBase32("").empty());
static_assert(Encoding::toBase32(std::span<const std::byte>(), Base32Alphabet::Crockford).empty());
static_assert(Encoding::toBase32(kLastDigits) == "77777777");
static_assert(Encoding::toBase32(kLastDigits, Base32Alphabet::Crockford) == "ZZZZZZZZ");
static_assert(passesTheRfcVectors());

TEST(EncodingBase32Tests, EncodesTheRfcVectors)
{
    for (const Vector& vector : kRfcVectors) {
        EXPECT_EQ(Encoding::toBase32(vector.bytes), vector.standard);
        EXPECT_EQ(Encoding::toBase32(vector.bytes, Base32Alphabet::Crockford), vector.crockford);
    }
}

TEST(EncodingBase32Tests, WritesTheCharactersOfItsAlphabetInUpperCase)
{
    EXPECT_EQ(Encoding::toBase32(kLastDigits), "77777777");
    EXPECT_EQ(Encoding::toBase32(kLastDigits, Base32Alphabet::Crockford), "ZZZZZZZZ");

    const std::vector<std::byte> bytes = everyByte();
    const std::span<const std::byte> firstGroup = std::span(bytes).first(kGroupBytes);   // 00 01 02 03 04
    EXPECT_EQ(Encoding::toBase32(firstGroup), "AAAQEAYE");
    EXPECT_EQ(Encoding::toBase32(firstGroup, Base32Alphabet::Crockford), "000G40R4");
    EXPECT_EQ(Encoding::fromBase32("aaaqeaye"), std::vector(firstGroup.begin(), firstGroup.end()));   // every letter, in lower case
}

TEST(EncodingBase32Tests, GivesTheSameTextForTextAndBytes)
{
    constexpr std::string_view kText("caf\xC3\xA9\0!", 7);   // UTF-8 and a '\0'

    for (const Base32Alphabet alphabet : kAlphabets)
        EXPECT_EQ(Encoding::toBase32(kText, alphabet), Encoding::toBase32(bytesOf(kText), alphabet));
}

TEST(EncodingBase32Tests, AllocatesTheExactSizeOnce)
{
    // A string that grew would have more capacity than size; each length of the last group.
    const std::vector<std::byte> bytes = everyByte();

    for (const Base32Alphabet alphabet : kAlphabets) {
        for (std::size_t cut = 0; cut < kGroupBytes; ++cut) {
            const std::string text = Encoding::toBase32(std::span(bytes).first(bytes.size() - cut), alphabet);
            EXPECT_EQ(text.capacity(), text.size()) << cut;
        }
    }
}

// ── fromBase32() ─────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(decodesTo("MZXW6YTBOI======", "foobar"));
static_assert(decodesTo("mzxw6ytboi", "foobar"));
static_assert(decodesTo("CSQP-YRK1-E8", "foobar", Base32Alphabet::Crockford));
static_assert(decodesTo("csqpyrkie8", "foobar", Base32Alphabet::Crockford));
static_assert(!Encoding::fromBase32("MZ======").has_value());
static_assert(!Encoding::fromBase32("MY=====").has_value());

TEST(EncodingBase32Tests, DecodesTheRfcVectorsWithOrWithoutPaddingInBothCases)
{
    for (const Vector& vector : kRfcVectors) {
        const std::string_view unpadded = vector.standard.substr(0, vector.standard.find('='));
        for (const std::string_view text : {vector.standard, unpadded}) {
            EXPECT_TRUE(decodesTo(text, vector.bytes)) << text;
            EXPECT_TRUE(decodesTo(lowerCase(text), vector.bytes)) << text;
        }
        EXPECT_TRUE(decodesTo(vector.crockford, vector.bytes, Base32Alphabet::Crockford)) << vector.crockford;
        EXPECT_TRUE(decodesTo(lowerCase(vector.crockford), vector.bytes, Base32Alphabet::Crockford)) << vector.crockford;
    }
}

TEST(EncodingBase32Tests, DecodesEmptyTextToEmptyBytes)
{
    for (const Base32Alphabet alphabet : kAlphabets) {
        const auto bytes = Encoding::fromBase32("", alphabet);
        ASSERT_TRUE(bytes.has_value());
        EXPECT_TRUE(bytes->empty());   // NOLINT(bugprone-unchecked-optional-access): checked above
    }
}

TEST(EncodingBase32Tests, RefusesTheCriteriaOfTheIssue)
{
    for (const std::string_view text : {"M", "MZXW6YTBO", "MY=====", "M1======"})
        EXPECT_FALSE(Encoding::fromBase32(text).has_value()) << text;
}

TEST(EncodingBase32Tests, AcceptsAllOfThePaddingOrNone)
{
    // Short of a whole group, too long, in the middle, or a group of `=` alone.
    for (const std::string_view text : {"MY=", "MY==", "MY=====", "MY=======", "MZXW6YQ==", "MY======MY======", "MY==M===", "M=Y=====", "========",
                                        "MZXW6YTB========", "MZXW6YTB="})
        EXPECT_FALSE(Encoding::fromBase32(text).has_value()) << text;
}

TEST(EncodingBase32Tests, ReadsTheLettersThatLookLikeDigitsInCrockford)
{
    // 0x00 is "00" and 0x08 is "10": `O` reads as `0`, `I` and `L` as `1`, in either case.
    for (const std::string_view text : {"00", "0O", "o0", "Oo"})
        EXPECT_TRUE(decodesTo(text, std::string_view("\0", 1), Base32Alphabet::Crockford)) << text;
    for (const std::string_view text : {"10", "I0", "i0", "L0", "l0"})
        EXPECT_TRUE(decodesTo(text, "\x08", Base32Alphabet::Crockford)) << text;
}

TEST(EncodingBase32Tests, SkipsTheHyphensOfCrockford)
{
    for (const std::string_view text : {"CSQP-YRK1-E8", "-CSQPYRK1E8-", "C-S-Q-P-Y-R-K-1-E-8", "CSQP--YRK1E8"})
        EXPECT_TRUE(decodesTo(text, "foobar", Base32Alphabet::Crockford)) << text;
    EXPECT_TRUE(decodesTo("---", "", Base32Alphabet::Crockford));
    EXPECT_FALSE(Encoding::fromBase32("C-", Base32Alphabet::Crockford).has_value());   // a hyphen is not a digit
}

TEST(EncodingBase32Tests, RefusesTheCharactersCrockfordLeavesOut)
{
    // `U`, the check symbols `*~$=U`, and the padding.
    for (const std::string_view text : {"CU", "cu", "UU", "C*", "C~", "C$", "CR======", "CR=", "C="})
        EXPECT_FALSE(Encoding::fromBase32(text, Base32Alphabet::Crockford).has_value()) << text;
}

TEST(EncodingBase32Tests, RefusesTheOtherAlphabet)
{
    for (const std::string_view text : {"M0======", "M1======", "M8======", "M9======", "MZXW-6YQ", "CSQPYRK1E8"})
        EXPECT_FALSE(Encoding::fromBase32(text).has_value()) << text;
}

TEST(EncodingBase32Tests, RefusesALengthThatNoBytesGive)
{
    // A last digit of 1, 3 or 6 in a group ends no byte, even when it is zero.
    for (const std::string_view text : {"A", "AAAAAAAAA", "M", "MZX", "MZXW6Y", "MZXW6YTBO", "MZXW6YTBOIA"})
        EXPECT_FALSE(Encoding::fromBase32(text).has_value()) << text;
    for (const std::string_view text : {"0", "O", "C", "CSQ", "CSQPYR", "CSQPYRK1E", "C-S-Q"})
        EXPECT_FALSE(Encoding::fromBase32(text, Base32Alphabet::Crockford).has_value()) << text;
}

TEST(EncodingBase32Tests, RefusesNonZeroTrailingBits)
{
    // "MY======" is "f": "MZ======" would be "f" too, so it is refused.
    for (const std::string_view text : {"MZ======", "MZXR====", "MZXW7===", "MZXW6YR=", "MZXW6YTBOJ======"})
        EXPECT_FALSE(Encoding::fromBase32(text).has_value()) << text;
    for (const std::string_view text : {"CS", "CSQH", "CSQPZ", "CSQPYRH", "CSQPYRK1E9"})
        EXPECT_FALSE(Encoding::fromBase32(text, Base32Alphabet::Crockford).has_value()) << text;
}

TEST(EncodingBase32Tests, RefusesWhitespaceAndAnyOtherCharacter)
{
    for (const Base32Alphabet alphabet : kAlphabets) {
        for (const std::string_view text : {"M\n", "MY\r\n", "M ", " M", "M\t", "M.", "M_", "M+", "\xC3\xA9"})
            EXPECT_FALSE(Encoding::fromBase32(text, alphabet).has_value()) << text;
        EXPECT_FALSE(Encoding::fromBase32(std::string_view("M\0", 2), alphabet).has_value());
    }
}

TEST(EncodingBase32Tests, RoundTripsEveryByteValueAndEveryLength)
{
    const std::vector<std::byte> bytes = everyByte();
    constexpr std::size_t kLongest = 64;

    for (const Base32Alphabet alphabet : kAlphabets) {
        EXPECT_EQ(Encoding::fromBase32(Encoding::toBase32(bytes, alphabet), alphabet), bytes);
        for (std::size_t length = 0; length <= kLongest; ++length) {
            const std::vector<std::byte> tail(bytes.end() - static_cast<std::ptrdiff_t>(length), bytes.end());
            EXPECT_EQ(Encoding::fromBase32(Encoding::toBase32(tail, alphabet), alphabet), tail) << length;
        }
    }
}

TEST(EncodingBase32Tests, DecodesInTheExactSize)
{
    const std::vector<std::byte> bytes = everyByte();

    for (const Base32Alphabet alphabet : kAlphabets) {
        for (std::size_t cut = 0; cut < kGroupBytes; ++cut) {
            const std::size_t length = bytes.size() - cut;
            const auto decoded = Encoding::fromBase32(Encoding::toBase32(std::span(bytes).first(length), alphabet), alphabet);
            ASSERT_TRUE(decoded.has_value());
            EXPECT_EQ(decoded->capacity(), length);   // NOLINT(bugprone-unchecked-optional-access): checked above
        }
    }

    // The hyphens of Crockford are not counted.
    const auto code = Encoding::fromBase32("7EDC-M1TY", Base32Alphabet::Crockford);
    ASSERT_TRUE(code.has_value());
    EXPECT_EQ(code->capacity(), 5U);   // NOLINT(bugprone-unchecked-optional-access): checked above
}
