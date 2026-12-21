#include <NVLib/Uuid/Type.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <compare>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;

namespace {

    constexpr std::string_view kText = "f81d4fae-7dec-11d0-a765-00a0c91e6bf6";   // RFC 9562 §4
    constexpr std::string_view kNilText = "00000000-0000-0000-0000-000000000000";
    constexpr std::string_view kMaxText = "ffffffff-ffff-ffff-ffff-ffffffffffff";
    constexpr Uuid::Uuid kId = "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid;

    constexpr std::byte kFullByte{0xFF};

    using Bytes = std::array<std::byte, Uuid::Uuid::kSize>;

    /// The bytes 0, 1, 2… 15.
    constexpr Bytes kCountingBytes = [] {
        Bytes bytes{};
        for (std::size_t index = 0; index < bytes.size(); ++index)
            bytes[index] = static_cast<std::byte>(index);
        return bytes;
    }();

    /// `count` identifiers of random bytes, the same at each run.
    std::vector<Uuid::Uuid> randomIds(std::size_t count)
    {
        constexpr unsigned kSeed = 42;

        std::mt19937 generator(kSeed);
        std::vector<Uuid::Uuid> ids;
        ids.reserve(count);
        while (ids.size() < count) {
            Bytes bytes{};
            std::ranges::generate(bytes, [&generator] { return static_cast<std::byte>(generator()); });
            ids.emplace_back(bytes);
        }
        return ids;
    }

    /// kText with `character` at `position`.
    std::string textWith(std::size_t position, char character)
    {
        std::string text(kText);
        text[position] = character;
        return text;
    }

    /// A string literal as a template argument, to try a `_uuid` literal where a failure is not an error.
    template <std::size_t Size>
    struct Text final {
        // NOLINTNEXTLINE(google-explicit-constructor, *-avoid-c-arrays): converts from the string literal
        consteval Text(const char (&text)[Size]) noexcept { std::ranges::copy(text, std::begin(chars)); }

        char chars[Size]{};   // NOLINT(*-avoid-c-arrays): what the literal operator takes
    };

    /// Whether `Literal` compiles as a `_uuid` literal: a literal that parse() refuses does not.
    template <Text Literal>
    concept IsUuidLiteral = requires { typename std::bool_constant<operator""_uuid(Literal.chars, std::size(Literal.chars) - 1).isNil()>; };

}

// ── Uuid ─────────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(sizeof(Uuid::Uuid) == 16);   // NOLINT(readability-magic-numbers): the size of the RFC
static_assert(std::is_trivially_copyable_v<Uuid::Uuid> && std::is_standard_layout_v<Uuid::Uuid>);
static_assert(std::is_nothrow_default_constructible_v<Uuid::Uuid> && !std::is_convertible_v<Bytes, Uuid::Uuid>);
static_assert(Uuid::Uuid().isNil() && Uuid::Uuid() == Uuid::Uuid(Bytes{}) && !kId.isNil());
static_assert(Uuid::Uuid(kCountingBytes).bytes() == kCountingBytes);
static_assert(kId.version() == 1 && Uuid::Uuid().version() == 0);
static_assert(std::is_same_v<decltype(kId <=> Uuid::Uuid()), std::strong_ordering>);
static_assert(Uuid::Uuid() < kId && kId == Uuid::Uuid(kId.bytes()) && kId != Uuid::Uuid());
static_assert(noexcept(kId == Uuid::Uuid()) && noexcept(kId < Uuid::Uuid()));

TEST(UuidTypeTests, IsNilByDefault)
{
    const Uuid::Uuid id;

    EXPECT_TRUE(id.isNil());
    EXPECT_EQ(id.bytes(), Bytes{});
    EXPECT_EQ(id.version(), 0U);
    EXPECT_EQ(Uuid::toString(id), kNilText);
}

TEST(UuidTypeTests, IsNotNilWithOneBitSet)
{
    for (std::size_t index = 0; index < Uuid::Uuid::kSize; ++index) {
        Bytes bytes{};
        bytes[index] = std::byte{1};
        EXPECT_FALSE(Uuid::Uuid(bytes).isNil()) << index;
    }
}

TEST(UuidTypeTests, KeepsTheBytesInTheOrderOfTheText)
{
    EXPECT_EQ(Uuid::Uuid(kCountingBytes).bytes(), kCountingBytes);
    EXPECT_EQ(Uuid::toString(Uuid::Uuid(kCountingBytes)), "00010203-0405-0607-0809-0a0b0c0d0e0f");
    EXPECT_EQ(Uuid::parse("00010203-0405-0607-0809-0a0b0c0d0e0f"), Uuid::Uuid(kCountingBytes));
}

TEST(UuidTypeTests, ReadsTheVersion)
{
    EXPECT_EQ("c232ab00-9414-11ec-b3c8-9f6bdeced846"_uuid.version(), 1U);   // the examples of RFC 9562, appendix A
    EXPECT_EQ("919108f7-52d1-4320-9bac-f847db4148a8"_uuid.version(), 4U);
    EXPECT_EQ("017f22e2-79b0-7cc3-98c4-dc0c0c07398f"_uuid.version(), 7U);
    EXPECT_EQ("ffffffff-ffff-0fff-ffff-ffffffffffff"_uuid.version(), 0U);   // the other fields do not leak in it
    EXPECT_EQ("ffffffff-ffff-ffff-ffff-ffffffffffff"_uuid.version(), 15U);
}

TEST(UuidTypeTests, OrdersByTheFirstByteThatDiffers)
{
    constexpr std::byte kSmaller{0x7F};
    constexpr std::byte kGreater{0x80};   // a byte is not negative

    for (std::size_t index = 0; index < Uuid::Uuid::kSize; ++index) {
        Bytes smaller = kCountingBytes;
        Bytes greater = kCountingBytes;
        smaller[index] = kSmaller;
        greater[index] = kGreater;
        std::ranges::fill(std::span(smaller).subspan(index + 1), kFullByte);   // what follows does not count

        EXPECT_LT(Uuid::Uuid(smaller), Uuid::Uuid(greater)) << index;
        EXPECT_NE(Uuid::Uuid(smaller), Uuid::Uuid(greater)) << index;
    }
}

TEST(UuidTypeTests, IsAKeyOfTheOrderedAndUnorderedContainers)
{
    const std::map<Uuid::Uuid, int> ordered = {{kId, 1}, {Uuid::Uuid(), 2}};
    const std::unordered_map<Uuid::Uuid, int> unordered = {{kId, 1}, {Uuid::Uuid(), 2}};
    const Uuid::Uuid sameId = "F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6"_uuid;

    EXPECT_TRUE(ordered.begin()->first.isNil());
    EXPECT_EQ(ordered.at(sameId), 1);
    EXPECT_EQ(unordered.at(sameId), 1);
}

// ── parse() ──────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(noexcept(Uuid::parse("")));
static_assert(Uuid::parse(kText) == kId);
static_assert(Uuid::parse(kNilText) == Uuid::Uuid());
static_assert(!Uuid::parse("").has_value());
static_assert(!Uuid::parse("f81d4fae7dec11d0a76500a0c91e6bf6").has_value());

TEST(UuidTypeTests, ParsesBothCases)
{
    EXPECT_EQ(Uuid::parse("f81d4fae-7dec-11d0-a765-00a0c91e6bf6"), kId);
    EXPECT_EQ(Uuid::parse("F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6"), kId);
    EXPECT_EQ(Uuid::parse("f81D4fAe-7DeC-11d0-A765-00a0C91e6Bf6"), kId);
}

TEST(UuidTypeTests, ParsesAnyVersionAndVariant)
{
    EXPECT_EQ(Uuid::parse(kNilText), Uuid::Uuid());

    Bytes full{};
    full.fill(kFullByte);
    EXPECT_EQ(Uuid::parse(kMaxText), Uuid::Uuid(full));

    for (const std::string_view text : {"00000000-0000-9000-0000-000000000001", "00000000-0000-f000-c000-000000000000", "12345678-9abc-def0-1234-56789abcdef0"})
        EXPECT_TRUE(Uuid::parse(text).has_value()) << text;
}

TEST(UuidTypeTests, RefusesAnyOtherLength)
{
    for (std::size_t length = 0; length < kText.size(); ++length)
        EXPECT_FALSE(Uuid::parse(kText.substr(0, length)).has_value()) << length;
    EXPECT_FALSE(Uuid::parse(std::string(kText) + "0").has_value());
    EXPECT_FALSE(Uuid::parse(std::string(kText) + '\0').has_value());
    EXPECT_FALSE(Uuid::parse(std::string(kText) + std::string(kText)).has_value());
}

TEST(UuidTypeTests, RefusesAMisplacedHyphen)
{
    for (std::size_t position = 0; position < kText.size(); ++position) {
        const char other = kText[position] == '-' ? '0' : '-';
        EXPECT_FALSE(Uuid::parse(textWith(position, other)).has_value()) << position;
    }
    EXPECT_FALSE(Uuid::parse("f81d4fa-e7dec-11d0-a765-00a0c91e6bf6").has_value());
    EXPECT_FALSE(Uuid::parse("f81d4fae-7dec-11d0-a76500a0-c91e6bf6").has_value());
    EXPECT_FALSE(Uuid::parse("f81d4fae_7dec_11d0_a765_00a0c91e6bf6").has_value());
}

TEST(UuidTypeTests, RefusesAnyCharacterThatIsNotADigit)
{
    constexpr std::string_view kDigits = "0123456789abcdefABCDEF";
    constexpr int kCharValues = 256;

    for (std::size_t position = 0; position < kText.size(); ++position) {
        if (kText[position] == '-')
            continue;
        for (int value = 0; value < kCharValues; ++value) {
            const char character = static_cast<char>(value);
            EXPECT_EQ(Uuid::parse(textWith(position, character)).has_value(), kDigits.contains(character)) << position << ", character " << value;
        }
    }
}

TEST(UuidTypeTests, RefusesTheOtherForms)
{
    for (const std::string_view text : {
             "{f81d4fae-7dec-11d0-a765-00a0c91e6bf6}",
             "{f81d4fae-7dec-11d0-a765-00a0c91e6b}",   // 36 characters, like the canonical form
             "urn:uuid:f81d4fae-7dec-11d0-a765-00a0c91e6bf6",
             "urn:uuid:f81d4fae-7dec-11d0-a765-00a",
             "f81d4fae7dec11d0a76500a0c91e6bf6",
             " f81d4fae-7dec-11d0-a765-00a0c91e6bf6",
             "f81d4fae-7dec-11d0-a765-00a0c91e6bf6 ",
             " f81d4fae-7dec-11d0-a765-00a0c91e6bf",
             "f81d4fae-7dec-11d0-a765-00a0c91e6bf6\n",
             "0xf81d4f-7dec-11d0-a765-00a0c91e6bf6",
         })
        EXPECT_FALSE(Uuid::parse(text).has_value()) << text;
}

// ── toString() ───────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Uuid::toString("F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6"_uuid) == kText);
static_assert(Uuid::toString(Uuid::Uuid()) == kNilText);

TEST(UuidTypeTests, WritesInLowerCase)
{
    EXPECT_EQ(Uuid::toString(kId), kText);
    EXPECT_EQ(Uuid::toString("ABCDEFAB-CDEF-ABCD-EFAB-CDEFABCDEFAB"_uuid), "abcdefab-cdef-abcd-efab-cdefabcdefab");
    EXPECT_EQ(Uuid::toString("FFFFFFFF-FFFF-FFFF-FFFF-FFFFFFFFFFFF"_uuid), kMaxText);
}

TEST(UuidTypeTests, AllocatesTheExactSizeOnce)
{
    // A string that grew would have more capacity than size.
    const std::string text = Uuid::toString(kId);

    EXPECT_EQ(text.size(), 36U);
    EXPECT_EQ(text.capacity(), text.size());
}

TEST(UuidTypeTests, RoundTripsRandomValuesInTheOrderOfTheirTexts)
{
    constexpr std::size_t kCount = 1'000;

    std::vector<Uuid::Uuid> ids = randomIds(kCount);
    std::vector<std::string> texts;
    texts.reserve(ids.size());
    for (const Uuid::Uuid& id : ids) {
        texts.push_back(Uuid::toString(id));
        EXPECT_EQ(Uuid::parse(texts.back()), id) << texts.back();
    }

    std::ranges::sort(ids);
    std::ranges::sort(texts);
    EXPECT_TRUE(std::ranges::equal(ids, texts, {}, [](const Uuid::Uuid& id) { return Uuid::toString(id); }));
}

// ── _uuid ────────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert("f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid == *Uuid::parse("f81d4fae-7dec-11d0-a765-00a0c91e6bf6"));
static_assert("F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6"_uuid == kId);
static_assert(std::is_same_v<decltype("f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid), Uuid::Uuid>);
static_assert(IsUuidLiteral<"f81d4fae-7dec-11d0-a765-00a0c91e6bf6"> && IsUuidLiteral<"F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6">);
static_assert(IsUuidLiteral<"00000000-0000-0000-0000-000000000000">);
static_assert(!IsUuidLiteral<""> && !IsUuidLiteral<"f81d4fae-7dec-11d0-a765-00a0c91e6bf">);
static_assert(!IsUuidLiteral<"f81d4fae-7dec-11d0-a765-00a0c91e6bg6"> && !IsUuidLiteral<"f81d4fae7dec11d0a76500a0c91e6bf6">);
static_assert(!IsUuidLiteral<"{f81d4fae-7dec-11d0-a765-00a0c91e6bf6}"> && !IsUuidLiteral<"f81d4fae-7dec-11d0-a765-00a0c91e6bf6 ">);

TEST(UuidTypeTests, LiteralEqualsTheParsedText)
{
    EXPECT_EQ(Uuid::parse(kText), "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid);
    EXPECT_EQ(Uuid::toString("f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid), kText);
}

// ── std::hash ────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(noexcept(std::hash<Uuid::Uuid>{}(kId)));

TEST(UuidTypeTests, HashesEqualIdentifiersAlike)
{
    EXPECT_EQ(std::hash<Uuid::Uuid>{}(kId), std::hash<Uuid::Uuid>{}("F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6"_uuid));
}

TEST(UuidTypeTests, HashesIdentifiersThatDifferByTwoBytesApart)
{
    constexpr std::size_t kCount = 10'000;
    constexpr std::size_t kByteValues = 256;

    // The first two bytes, then the last two: a hash that skips a part of the identifier fails one of them.
    for (const std::size_t first : {std::size_t{0}, Uuid::Uuid::kSize - 2}) {
        std::unordered_set<std::size_t> hashes;
        for (std::size_t value = 0; value < kCount; ++value) {
            Bytes bytes = kId.bytes();
            bytes[first] = static_cast<std::byte>(value / kByteValues);
            bytes[first + 1] = static_cast<std::byte>(value % kByteValues);
            hashes.insert(std::hash<Uuid::Uuid>{}(Uuid::Uuid(bytes)));
        }
        EXPECT_EQ(hashes.size(), kCount) << first;
    }
}
