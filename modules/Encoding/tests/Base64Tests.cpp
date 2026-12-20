#include <NVLib/Encoding/Base64.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Encoding = NVLib::Encoding;

using Encoding::Base64Alphabet;

namespace {

    /// Bytes and their Base64 text, in both alphabets.
    struct Vector final {
        std::string_view bytes;
        std::string_view standard;
        std::string_view url;
    };

    /// The test vectors of RFC 4648 §10, with their Url text, unpadded.
    constexpr std::array kRfcVectors = {
        Vector{.bytes = "", .standard = "", .url = ""},
        Vector{.bytes = "f", .standard = "Zg==", .url = "Zg"},
        Vector{.bytes = "fo", .standard = "Zm8=", .url = "Zm8"},
        Vector{.bytes = "foo", .standard = "Zm9v", .url = "Zm9v"},
        Vector{.bytes = "foob", .standard = "Zm9vYg==", .url = "Zm9vYg"},
        Vector{.bytes = "fooba", .standard = "Zm9vYmE=", .url = "Zm9vYmE"},
        Vector{.bytes = "foobar", .standard = "Zm9vYmFy", .url = "Zm9vYmFy"},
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

    /// Whether fromBase64() of `text` gives the bytes of `expected`.
    constexpr bool decodesTo(std::string_view text, std::string_view expected, Base64Alphabet alphabet = Base64Alphabet::Standard)
    {
        const auto bytes = Encoding::fromBase64(text, alphabet);
        return bytes.has_value() && *bytes == bytesOf(expected);
    }

    /// Whether every vector of RFC 4648 §10 encodes and decodes as it should, in both alphabets.
    constexpr bool passesTheRfcVectors()
    {
        return std::ranges::all_of(kRfcVectors, [](const Vector& vector) {
            return Encoding::toBase64(vector.bytes) == vector.standard && Encoding::toBase64(vector.bytes, Base64Alphabet::Url) == vector.url
                && decodesTo(vector.standard, vector.bytes) && decodesTo(vector.url, vector.bytes, Base64Alphabet::Url);
        });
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

    constexpr std::array kAlphabets = {Base64Alphabet::Standard, Base64Alphabet::Url};

    constexpr std::array kLastDigits = {std::byte{0xFB}, std::byte{0xFF}};   // digits 62 and 63: "+/8=", or "-_8"

}

// ── toBase64() ───────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Encoding::toBase64("foobar") == "Zm9vYmFy");
static_assert(Encoding::toBase64("").empty());
static_assert(Encoding::toBase64(std::span<const std::byte>(), Base64Alphabet::Url).empty());
static_assert(Encoding::toBase64(kLastDigits) == "+/8=");
static_assert(Encoding::toBase64(kLastDigits, Base64Alphabet::Url) == "-_8");
static_assert(passesTheRfcVectors());

TEST(EncodingBase64Tests, EncodesTheRfcVectors)
{
    for (const Vector& vector : kRfcVectors) {
        EXPECT_EQ(Encoding::toBase64(vector.bytes), vector.standard);
        EXPECT_EQ(Encoding::toBase64(vector.bytes, Base64Alphabet::Url), vector.url);
    }
}

TEST(EncodingBase64Tests, WritesTheCharactersOfItsAlphabet)
{
    EXPECT_EQ(Encoding::toBase64(kLastDigits), "+/8=");
    EXPECT_EQ(Encoding::toBase64(kLastDigits, Base64Alphabet::Url), "-_8");
}

TEST(EncodingBase64Tests, GivesTheSameTextForTextAndBytes)
{
    constexpr std::string_view kText("caf\xC3\xA9\0!", 7);   // UTF-8 and a '\0'

    for (const Base64Alphabet alphabet : kAlphabets)
        EXPECT_EQ(Encoding::toBase64(kText, alphabet), Encoding::toBase64(bytesOf(kText), alphabet));
}

TEST(EncodingBase64Tests, AllocatesTheExactSizeOnce)
{
    // A string that grew would have more capacity than size.
    const std::vector<std::byte> bytes = everyByte();

    for (const Base64Alphabet alphabet : kAlphabets) {
        for (const std::size_t length : {bytes.size(), bytes.size() - 1, bytes.size() - 2}) {
            const std::string text = Encoding::toBase64(std::span(bytes).first(length), alphabet);
            EXPECT_EQ(text.capacity(), text.size()) << length;
        }
    }
}

// ── fromBase64() ─────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(decodesTo("Zm9vYmFy", "foobar"));
static_assert(decodesTo("Zg", "f", Base64Alphabet::Url));
static_assert(decodesTo("Zg==", "f", Base64Alphabet::Url));
static_assert(decodesTo("+/8=", "\xFB\xFF"));
static_assert(decodesTo("-_8", "\xFB\xFF", Base64Alphabet::Url));
static_assert(!Encoding::fromBase64("Zh==").has_value());
static_assert(!Encoding::fromBase64("Zm8").has_value());

TEST(EncodingBase64Tests, DecodesTheRfcVectors)
{
    for (const Vector& vector : kRfcVectors) {
        EXPECT_TRUE(decodesTo(vector.standard, vector.bytes)) << vector.standard;
        EXPECT_TRUE(decodesTo(vector.url, vector.bytes, Base64Alphabet::Url)) << vector.url;
    }
}

TEST(EncodingBase64Tests, DecodesEmptyTextToEmptyBytes)
{
    for (const Base64Alphabet alphabet : kAlphabets) {
        const auto bytes = Encoding::fromBase64("", alphabet);
        ASSERT_TRUE(bytes.has_value());
        EXPECT_TRUE(bytes->empty());   // NOLINT(bugprone-unchecked-optional-access): checked above
    }
}

TEST(EncodingBase64Tests, RequiresThePaddingInTheStandardAlphabet)
{
    for (const std::string_view text : {"Zg", "Zm8", "Zm9vYg", "Zm9vYmE", "Zg=", "Zm9vYg="})
        EXPECT_FALSE(Encoding::fromBase64(text).has_value()) << text;
}

TEST(EncodingBase64Tests, AcceptsTheUrlAlphabetWithOrWithoutPadding)
{
    for (const Vector& vector : kRfcVectors)
        EXPECT_TRUE(decodesTo(vector.standard, vector.bytes, Base64Alphabet::Url)) << vector.standard;   // the same padding
    EXPECT_TRUE(decodesTo("-_8=", "\xFB\xFF", Base64Alphabet::Url));

    // A wrong padding is refused.
    for (const std::string_view text : {"Zg=", "Zg===", "Zm8==", "Zm9v=", "Zm9vYg="})
        EXPECT_FALSE(Encoding::fromBase64(text, Base64Alphabet::Url).has_value()) << text;
}

TEST(EncodingBase64Tests, RefusesAMisplacedPadding)
{
    for (const Base64Alphabet alphabet : kAlphabets) {
        for (const std::string_view text : {"=", "==", "===", "====", "Z===", "=Zm9", "Zg==Zg==", "Zm=v", "Zm9v===="})
            EXPECT_FALSE(Encoding::fromBase64(text, alphabet).has_value()) << text;
    }
}

TEST(EncodingBase64Tests, RefusesALengthThatNoBytesGive)
{
    for (const Base64Alphabet alphabet : kAlphabets) {
        for (const std::string_view text : {"A", "Z", "Zm9vA", "Zm9vY", "Zm9vYmFyZ"})
            EXPECT_FALSE(Encoding::fromBase64(text, alphabet).has_value()) << text;
    }
}

TEST(EncodingBase64Tests, RefusesNonZeroTrailingBits)
{
    // "Zg==" is "f": "Zh==" would be "f" too, so it is refused (RFC 4648 §3.5).
    for (const std::string_view text : {"Zh==", "Zm9=", "Zm9vYh==", "Zm9vYmF="})
        EXPECT_FALSE(Encoding::fromBase64(text).has_value()) << text;
    for (const std::string_view text : {"Zh", "Zm9", "-_9"})
        EXPECT_FALSE(Encoding::fromBase64(text, Base64Alphabet::Url).has_value()) << text;
}

TEST(EncodingBase64Tests, RefusesTheOtherAlphabet)
{
    for (const std::string_view text : {"Zm9v-", "Zm9-", "-_8=", "Zm9v____"})
        EXPECT_FALSE(Encoding::fromBase64(text).has_value()) << text;
    for (const std::string_view text : {"+/8", "+/8=", "Zm9v////"})
        EXPECT_FALSE(Encoding::fromBase64(text, Base64Alphabet::Url).has_value()) << text;
}

TEST(EncodingBase64Tests, RefusesWhitespaceAndAnyOtherCharacter)
{
    for (const Base64Alphabet alphabet : kAlphabets) {
        for (const std::string_view text : {"Zm9v\n", "Zm9\n", "Zm\r\n", " Zm9", "Zm 9", "Zm9\t", "Zm9.", "Zm9*", "\xC3\xA9Zm"})
            EXPECT_FALSE(Encoding::fromBase64(text, alphabet).has_value()) << text;
        EXPECT_FALSE(Encoding::fromBase64(std::string_view("Zm9\0", 4), alphabet).has_value());
    }
}

TEST(EncodingBase64Tests, RoundTripsEveryByteValueAndEveryLength)
{
    const std::vector<std::byte> bytes = everyByte();
    constexpr std::size_t kLongest = 64;

    for (const Base64Alphabet alphabet : kAlphabets) {
        EXPECT_EQ(Encoding::fromBase64(Encoding::toBase64(bytes, alphabet), alphabet), bytes);
        for (std::size_t length = 0; length <= kLongest; ++length) {
            const std::vector<std::byte> tail(bytes.end() - static_cast<std::ptrdiff_t>(length), bytes.end());
            EXPECT_EQ(Encoding::fromBase64(Encoding::toBase64(tail, alphabet), alphabet), tail) << length;
        }
    }
}

TEST(EncodingBase64Tests, DecodesInTheExactSize)
{
    const std::vector<std::byte> bytes = everyByte();

    for (const Base64Alphabet alphabet : kAlphabets) {
        for (const std::size_t length : {bytes.size(), bytes.size() - 1, bytes.size() - 2}) {
            const auto decoded = Encoding::fromBase64(Encoding::toBase64(std::span(bytes).first(length), alphabet), alphabet);
            ASSERT_TRUE(decoded.has_value());
            EXPECT_EQ(decoded->capacity(), length);   // NOLINT(bugprone-unchecked-optional-access): checked above
        }
    }
}
