#include <NVLib/Encoding/Hex.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace Encoding = NVLib::Encoding;

using NVLib::Encoding::Literals::operator""_hex;

namespace {

    constexpr std::array kMac = {std::byte{0x00}, std::byte{0x1A}, std::byte{0x2B}, std::byte{0x3C}, std::byte{0x4D}, std::byte{0x5E}};
    constexpr std::array kZeroAndFull = {std::byte{0x00}, std::byte{0xFF}};

    /// The bytes of `text`, one per character.
    constexpr std::vector<std::byte> bytesOf(std::string_view text)
    {
        std::vector<std::byte> bytes;
        bytes.reserve(text.size());
        for (const char character : text)
            bytes.push_back(static_cast<std::byte>(character));
        return bytes;
    }

    /// Whether fromHex() of `text` gives the bytes of `expected`.
    constexpr bool decodesTo(std::string_view text, std::string_view expected)
    {
        const auto bytes = Encoding::fromHex(text);
        return bytes.has_value() && *bytes == bytesOf(expected);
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

    /// A string literal as a template argument, to try a `_hex` literal where a failure is not an error.
    template <std::size_t Size>
    struct Text final {
        // NOLINTNEXTLINE(google-explicit-constructor, *-avoid-c-arrays): converts from the string literal
        consteval Text(const char (&text)[Size]) noexcept { std::ranges::copy(text, std::begin(chars)); }

        char chars[Size]{};   // NOLINT(*-avoid-c-arrays): what the literal operator takes
    };

    /// Whether `Literal` compiles as a `_hex` literal: a literal that fromHex() refuses does not.
    template <Text Literal>
    concept IsHexLiteral = requires { operator""_hex<Literal.chars>(); };

}

// ── toHex() ──────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Encoding::toHex("").empty());
static_assert(Encoding::toHex("foobar") == "666f6f626172");   // RFC 4648 §10
static_assert(Encoding::toHex(std::span<const std::byte>()).empty());
static_assert(Encoding::toHex(kMac) == "001a2b3c4d5e");
static_assert(Encoding::toHex(kMac, {.uppercase = true, .separator = ":"}) == "00:1A:2B:3C:4D:5E");
static_assert(Encoding::toHex(std::string_view("\0\xFF", 2)) == "00ff");

TEST(EncodingHexTests, WritesLowerCaseWithoutSeparatorByDefault)
{
    EXPECT_EQ(Encoding::toHex("foobar"), "666f6f626172");
    EXPECT_EQ(Encoding::toHex(kMac), "001a2b3c4d5e");
    EXPECT_EQ(Encoding::toHex(std::string_view("\xAB\xCD\xEF", 3)), "abcdef");
}

TEST(EncodingHexTests, WritesUpperCaseOnRequest)
{
    EXPECT_EQ(Encoding::toHex(kMac, {.uppercase = true}), "001A2B3C4D5E");
    EXPECT_EQ(Encoding::toHex(std::string_view("\xAB\xCD\xEF", 3), {.uppercase = true}), "ABCDEF");
}

TEST(EncodingHexTests, PutsTheSeparatorOnlyBetweenBytes)
{
    const std::span<const std::byte> none;
    const std::span<const std::byte> one = std::span(kMac).first(1);

    for (const std::string_view separator : {":", ", "}) {
        EXPECT_EQ(Encoding::toHex(none, {.uppercase = true, .separator = separator}), "");
        EXPECT_EQ(Encoding::toHex(one, {.uppercase = true, .separator = separator}), "00");
    }
    EXPECT_EQ(Encoding::toHex(kMac, {.uppercase = true, .separator = ":"}), "00:1A:2B:3C:4D:5E");
    EXPECT_EQ(Encoding::toHex(kMac, {.uppercase = true, .separator = ", "}), "00, 1A, 2B, 3C, 4D, 5E");
    EXPECT_EQ(Encoding::toHex(kMac, {.separator = "-"}), "00-1a-2b-3c-4d-5e");
}

TEST(EncodingHexTests, WritesEveryByteValue)
{
    const std::vector<std::byte> bytes = everyByte();
    const std::string text = Encoding::toHex(bytes);

    ASSERT_EQ(text.size(), 2 * bytes.size());
    EXPECT_EQ(text.substr(0, 8), "00010203");
    EXPECT_EQ(text.substr(std::size_t{2} * 0x7E, 8), "7e7f8081");   // the bytes from 0x80 are not negative
    EXPECT_EQ(text.substr(text.size() - 4), "feff");
}

TEST(EncodingHexTests, GivesTheSameTextForTextAndBytes)
{
    constexpr std::string_view kText("caf\xC3\xA9\0!", 7);   // UTF-8 and a '\0'

    EXPECT_EQ(Encoding::toHex(kText), Encoding::toHex(bytesOf(kText)));
    EXPECT_EQ(Encoding::toHex(kText, {.uppercase = true, .separator = " "}), Encoding::toHex(bytesOf(kText), {.uppercase = true, .separator = " "}));
}

TEST(EncodingHexTests, AllocatesTheExactSizeOnce)
{
    // A string that grew would have more capacity than size.
    const std::vector<std::byte> bytes = everyByte();

    for (const std::string_view separator : {"", ":", ", "}) {
        const std::string text = Encoding::toHex(bytes, {.separator = separator});
        EXPECT_EQ(text.size(), (2 * bytes.size()) + ((bytes.size() - 1) * separator.size()));
        EXPECT_EQ(text.capacity(), text.size());
    }
}

// ── fromHex() ────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(decodesTo("", ""));
static_assert(decodesTo("666f6f626172", "foobar"));   // RFC 4648 §10
static_assert(decodesTo("666F6F626172", "foobar"));
static_assert(decodesTo("00fF", {"\0\xFF", 2}));
static_assert(!Encoding::fromHex("abc").has_value());
static_assert(!Encoding::fromHex("0g").has_value());

TEST(EncodingHexTests, DecodesBothCases)
{
    EXPECT_TRUE(decodesTo("666f6f626172", "foobar"));
    EXPECT_TRUE(decodesTo("666F6F626172", "foobar"));
    EXPECT_TRUE(decodesTo("aBcDeF", "\xAB\xCD\xEF"));
    EXPECT_TRUE(decodesTo("00", {"\0", 1}));
}

TEST(EncodingHexTests, DecodesEmptyTextToEmptyBytes)
{
    const auto bytes = Encoding::fromHex("");

    ASSERT_TRUE(bytes.has_value());
    EXPECT_TRUE(bytes->empty());   // NOLINT(bugprone-unchecked-optional-access): checked above
}

TEST(EncodingHexTests, RefusesAnOddLength)
{
    for (const std::string_view text : {"a", "abc", "00f", "666f6f62617"})
        EXPECT_FALSE(Encoding::fromHex(text).has_value()) << text;
}

TEST(EncodingHexTests, RefusesAnyCharacterThatIsNotADigit)
{
    for (const std::string_view text : {"0g", "g0", "0x00", "00 ff", " 00", "00:ff", "00-f", "+1", "-1", "zz", "\xC3\xA9"})
        EXPECT_FALSE(Encoding::fromHex(text).has_value()) << text;
    EXPECT_FALSE(Encoding::fromHex(std::string_view("0\0", 2)).has_value());
    EXPECT_FALSE(Encoding::fromHex(std::string_view("\0" "0", 2)).has_value());
}

TEST(EncodingHexTests, RoundTripsEveryByteValueAndEveryLength)
{
    const std::vector<std::byte> bytes = everyByte();
    EXPECT_EQ(Encoding::fromHex(Encoding::toHex(bytes)), bytes);
    EXPECT_EQ(Encoding::fromHex(Encoding::toHex(bytes, {.uppercase = true})), bytes);

    constexpr std::size_t kLongest = 64;
    for (std::size_t length = 0; length <= kLongest; ++length) {
        const std::vector<std::byte> tail(bytes.end() - static_cast<std::ptrdiff_t>(length), bytes.end());
        EXPECT_EQ(Encoding::fromHex(Encoding::toHex(tail)), tail) << length;
    }
}

TEST(EncodingHexTests, DecodesInTheExactSize)
{
    const auto bytes = Encoding::fromHex(Encoding::toHex(everyByte()));

    ASSERT_TRUE(bytes.has_value());
    EXPECT_EQ(bytes->capacity(), bytes->size());   // NOLINT(bugprone-unchecked-optional-access): checked above
}

// ── fromHexArray() ───────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(std::is_same_v<decltype(Encoding::fromHexArray<4>("")), std::optional<std::array<std::byte, 4>>>);
static_assert(noexcept(Encoding::fromHexArray<4>("")));
static_assert(Encoding::fromHexArray<2>("00ff") == kZeroAndFull);
static_assert(Encoding::fromHexArray<0>("") == std::array<std::byte, 0>{});
static_assert(!Encoding::fromHexArray<2>("00f").has_value());

TEST(EncodingHexTests, DecodesAnArrayOfExactlyItsSize)
{
    EXPECT_EQ(Encoding::fromHexArray<2>("00ff"), kZeroAndFull);
    EXPECT_EQ(Encoding::fromHexArray<2>("00FF"), kZeroAndFull);
    EXPECT_EQ(Encoding::fromHexArray<6>("001a2b3c4d5e"), kMac);
    EXPECT_EQ(Encoding::fromHexArray<0>(""), (std::array<std::byte, 0>{}));
}

TEST(EncodingHexTests, RefusesAnArrayOfAnotherSize)
{
    for (const std::string_view text : {"", "00", "00f", "00ff0", "00ff00", "00fg", "0x00ff"})
        EXPECT_FALSE(Encoding::fromHexArray<2>(text).has_value()) << text;
    EXPECT_FALSE(Encoding::fromHexArray<0>("00").has_value());
}

// ── _hex ─────────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert("00fF"_hex == kZeroAndFull);
static_assert(std::is_same_v<decltype(""_hex), std::array<std::byte, 0>>);
static_assert(std::is_same_v<decltype("89504e470d0a1a0a"_hex), std::array<std::byte, 8>>);
static_assert(noexcept("00"_hex));
static_assert("001A2B3C4D5E"_hex == kMac);
static_assert("001a2b3c4d5e"_hex == Encoding::fromHexArray<kMac.size()>("001a2b3c4d5e"));
static_assert(IsHexLiteral<""> && IsHexLiteral<"00fF"> && IsHexLiteral<"89504e470d0a1a0a">);
static_assert(!IsHexLiteral<"0"> && !IsHexLiteral<"abc"> && !IsHexLiteral<"0g"> && !IsHexLiteral<"g0">);
static_assert(!IsHexLiteral<"0x00"> && !IsHexLiteral<"00 ff"> && !IsHexLiteral<"00:ff"> && !IsHexLiteral<" 00">);

TEST(EncodingHexTests, LiteralEqualsTheArrayOfTheSameText)
{
    constexpr auto kSignature = "89504e470d0a1a0a"_hex;   // the signature of every PNG file

    EXPECT_EQ(kSignature, Encoding::fromHexArray<8>("89504e470d0a1a0a"));
    EXPECT_EQ(std::vector<std::byte>(kSignature.begin(), kSignature.end()), Encoding::fromHex("89504E470D0A1A0A"));
    EXPECT_EQ(Encoding::toHex(kSignature), "89504e470d0a1a0a");
}
