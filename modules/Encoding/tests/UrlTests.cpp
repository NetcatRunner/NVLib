#include <NVLib/Encoding/Url.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Encoding = NVLib::Encoding;

using Encoding::QueryParameter;
using Encoding::UrlEncoding;

namespace {

    constexpr std::array kEncodings = {UrlEncoding::Component, UrlEncoding::Form};

    constexpr std::string_view kUnreserved = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";

    /// The 256 values of a byte, in order.
    std::string everyByte()
    {
        constexpr std::size_t kByteValues = 256;

        std::string bytes(kByteValues, '\0');
        for (std::size_t value = 0; value < bytes.size(); ++value)
            bytes[value] = static_cast<char>(value);
        return bytes;
    }

    /// Whether buildQuery() then parseQuery() work at compile time. The parameters are local: GCC refuses them as temporaries.
    constexpr bool roundTripsAQuery()
    {
        const std::array parameters = {QueryParameter{.name = "q", .value = "rock & roll"}, QueryParameter{.name = "page", .value = "2"}};
        const std::string query = Encoding::buildQuery(parameters);
        const auto parsed = Encoding::parseQuery(query);
        return query == "q=rock+%26+roll&page=2" && parsed.has_value() && std::ranges::equal(*parsed, parameters);
    }

}

// ── encodeUrl() ──────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Encoding::encodeUrl("a b&c=é") == "a%20b%26c%3D%C3%A9");
static_assert(Encoding::encodeUrl("a b+c", UrlEncoding::Form) == "a+b%2Bc");
static_assert(Encoding::encodeUrl("").empty());

TEST(EncodingUrlTests, KeepsOnlyTheUnreservedCharacters)
{
    for (const UrlEncoding encoding : kEncodings) {
        EXPECT_EQ(Encoding::encodeUrl(kUnreserved, encoding), kUnreserved);
        for (const char character : everyByte()) {
            const std::string encoded = Encoding::encodeUrl(std::string_view(&character, 1), encoding);
            const bool isFormSpace = character == ' ' && encoding == UrlEncoding::Form;
            EXPECT_EQ(encoded.size(), kUnreserved.contains(character) || isFormSpace ? 1 : 3) << encoded;
        }
    }
}

TEST(EncodingUrlTests, EncodesOneComponentNotAWholeUrl)
{
    EXPECT_EQ(Encoding::encodeUrl("https://a.b/c?d=e&f#g"), "https%3A%2F%2Fa.b%2Fc%3Fd%3De%26f%23g");
    EXPECT_EQ(Encoding::encodeUrl("100%"), "100%25");
}

TEST(EncodingUrlTests, WritesASpaceByItsEncoding)
{
    EXPECT_EQ(Encoding::encodeUrl("a b+c"), "a%20b%2Bc");
    EXPECT_EQ(Encoding::encodeUrl("a b+c", UrlEncoding::Form), "a+b%2Bc");
}

TEST(EncodingUrlTests, EncodesEachByteInUpperCase)
{
    EXPECT_EQ(Encoding::encodeUrl("é"), "%C3%A9");
    EXPECT_EQ(Encoding::encodeUrl("🎸"), "%F0%9F%8E%B8");
    EXPECT_EQ(Encoding::encodeUrl(std::string_view("a\0b\xFF", 4)), "a%00b%FF");
}

TEST(EncodingUrlTests, EncodesInTheExactSize)
{
    // A string that grew would have more capacity than size.
    for (const UrlEncoding encoding : kEncodings) {
        const std::string encoded = Encoding::encodeUrl(everyByte(), encoding);
        EXPECT_EQ(encoded.capacity(), encoded.size());
    }
}

// ── decodeUrl() ──────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Encoding::decodeUrl("a%20b%26c%3D%C3%A9") == "a b&c=é");
static_assert(Encoding::decodeUrl("a+b%2Bc", UrlEncoding::Form) == "a b+c");
static_assert(Encoding::decodeUrl("") == "");
static_assert(!Encoding::decodeUrl("%zz").has_value());

TEST(EncodingUrlTests, DecodesBothCases)
{
    EXPECT_EQ(Encoding::decodeUrl("%C3%A9"), "é");
    EXPECT_EQ(Encoding::decodeUrl("%c3%a9"), "é");
    EXPECT_EQ(Encoding::decodeUrl("%2f%2F"), "//");
}

TEST(EncodingUrlTests, ReadsAPlusByItsEncoding)
{
    EXPECT_EQ(Encoding::decodeUrl("a+b%2Bc%20d"), "a+b+c d");
    EXPECT_EQ(Encoding::decodeUrl("a+b%2Bc%20d", UrlEncoding::Form), "a b+c d");
}

TEST(EncodingUrlTests, KeepsAnyOtherCharacter)
{
    for (const UrlEncoding encoding : kEncodings)
        EXPECT_EQ(Encoding::decodeUrl("a b/c?d=é&~", encoding), "a b/c?d=é&~");
}

TEST(EncodingUrlTests, DecodesOnlyOnce)
{
    EXPECT_EQ(Encoding::decodeUrl("%2520"), "%20");
    EXPECT_EQ(Encoding::decodeUrl("%252B", UrlEncoding::Form), "%2B");
}

TEST(EncodingUrlTests, DecodesTextThatMustBeChecked)
{
    EXPECT_EQ(Encoding::decodeUrl("..%2Fetc"), "../etc");
    EXPECT_EQ(Encoding::decodeUrl("a%00b%FF"), std::string("a\0b\xFF", 4));
}

TEST(EncodingUrlTests, RefusesAPercentWithoutTwoDigits)
{
    for (const UrlEncoding encoding : kEncodings) {
        for (const std::string_view text : {"%", "%2", "%zz", "%2z", "%z2", "abc%", "abc%4", "%%41", "%4%41", "%41%", "% 41", "%+1", "%\xC3\xA9"})
            EXPECT_FALSE(Encoding::decodeUrl(text, encoding).has_value()) << text;
    }
    EXPECT_FALSE(Encoding::decodeUrl(std::string_view("%41", 2)).has_value());   // the digit after the end is not read
}

TEST(EncodingUrlTests, RoundTripsEveryByteValue)
{
    const std::string bytes = everyByte();

    for (const UrlEncoding encoding : kEncodings)
        EXPECT_EQ(Encoding::decodeUrl(Encoding::encodeUrl(bytes, encoding), encoding), bytes);
}

TEST(EncodingUrlTests, DecodesInOneAllocation)
{
    // The size of the text is the largest one: a string that grew would have another capacity.
    const std::string encoded = Encoding::encodeUrl(everyByte());
    const auto decoded = Encoding::decodeUrl(encoded);

    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->capacity(), encoded.size());   // NOLINT(bugprone-unchecked-optional-access): checked above
}

// ── buildQuery() ─────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(roundTripsAQuery());
static_assert(Encoding::buildQuery({}).empty());

TEST(EncodingUrlTests, BuildsAQueryInFormEncoding)
{
    const std::vector<QueryParameter> parameters = {{"q", "rock & roll"}, {"page", "2"}};

    EXPECT_EQ(Encoding::buildQuery(parameters), "q=rock+%26+roll&page=2");
    EXPECT_EQ(Encoding::buildQuery(std::span(parameters).first(1)), "q=rock+%26+roll");
    EXPECT_EQ(Encoding::buildQuery({}), "");
}

TEST(EncodingUrlTests, WritesTheEqualsOfAnEmptyValue)
{
    const std::vector<QueryParameter> parameters = {{.name = "debug"}, {"", "x"}, {}};

    EXPECT_EQ(Encoding::buildQuery(parameters), "debug=&=x&=");
}

TEST(EncodingUrlTests, EncodesNamesAndValues)
{
    const std::vector<QueryParameter> parameters = {{"a&b", "c=d"}, {"é", "1+1"}, {"a b", "c d"}};

    EXPECT_EQ(Encoding::buildQuery(parameters), "a%26b=c%3Dd&%C3%A9=1%2B1&a+b=c+d");
}

TEST(EncodingUrlTests, BuildsAQueryInTheExactSize)
{
    const std::vector<QueryParameter> parameters = {{"every", everyByte()}, {"byte", everyByte()}, {"value", everyByte()}};
    const std::string query = Encoding::buildQuery(parameters);

    EXPECT_EQ(query.capacity(), query.size());
}

// ── parseQuery() ─────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Encoding::parseQuery("a=1&&b&c=")->size() == 3);
static_assert(Encoding::parseQuery("")->empty());
static_assert(!Encoding::parseQuery("a=1&b=%").has_value());

TEST(EncodingUrlTests, SplitsThenDecodes)
{
    const std::vector<QueryParameter> search = {{"q", "rock & roll"}, {"page", "2"}};
    const std::vector<QueryParameter> encodedNames = {{"a&b", "c=d"}, {"a b", "+"}};

    EXPECT_EQ(Encoding::parseQuery("q=rock+%26+roll&page=2"), search);
    EXPECT_EQ(Encoding::parseQuery("a%26b=c%3Dd&a+b=%2B"), encodedNames);
}

TEST(EncodingUrlTests, SkipsEmptyParts)
{
    const std::vector<QueryParameter> expected = {{"a", "1"}, {"b", ""}, {"c", ""}};

    EXPECT_EQ(Encoding::parseQuery("a=1&&b&c="), expected);
    EXPECT_EQ(Encoding::parseQuery("&a=1&b&c=&"), expected);
}

TEST(EncodingUrlTests, ParsesAnEmptyQueryToNoParameter)
{
    const std::vector<QueryParameter> none;

    EXPECT_EQ(Encoding::parseQuery(""), none);
    EXPECT_EQ(Encoding::parseQuery("&"), none);
    EXPECT_EQ(Encoding::parseQuery("&&&"), none);
}

TEST(EncodingUrlTests, SplitsOnTheFirstEquals)
{
    const std::vector<QueryParameter> expected = {{"a", "1=2"}, {"", "x"}, {"", ""}, {"", "="}};

    EXPECT_EQ(Encoding::parseQuery("a=1=2&=x&=&=="), expected);
}

TEST(EncodingUrlTests, KeepsALeadingQuestionMark)
{
    const std::vector<QueryParameter> expected = {{"?a", "1"}};

    EXPECT_EQ(Encoding::parseQuery("?a=1"), expected);
}

TEST(EncodingUrlTests, RefusesTheWholeQueryForOneInvalidPart)
{
    for (const std::string_view query : {"%", "a=%zz", "%2=1", "a=1&b=%4", "a=1&%zz=2&c=3", "a=%&b=1"})
        EXPECT_FALSE(Encoding::parseQuery(query).has_value()) << query;
}

TEST(EncodingUrlTests, GivesTheBuiltParametersBack)
{
    const std::vector<QueryParameter> parameters = {
        {"tag", "a"}, {"tag", "b"}, {"empty", ""}, {"", "unnamed"}, {"", ""}, {"a&b=c", "&=?+% "}, {"é", "🎸"}, {"bytes", everyByte()},
    };

    EXPECT_EQ(Encoding::parseQuery(Encoding::buildQuery(parameters)), parameters);
}
