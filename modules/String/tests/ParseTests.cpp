#include <NVLib/String/Parse.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace Str = NVLib::String;

namespace {

    constexpr int kAnswer = 42;
    constexpr int kHexadecimal = 16;
    constexpr int kByteMax = 255;

}

// ── Compile time: integers and booleans are constexpr; bool is not a Number ─────────────────────

static_assert(Str::parseNumber<int>("42") == kAnswer);
static_assert(Str::parseNumber<int>(" -42 ") == -kAnswer);
static_assert(Str::parseNumber<int>("0xFF", kHexadecimal) == kByteMax);
static_assert(!Str::parseNumber<int>("4x2").has_value());
static_assert(Str::parseBool("Yes") == true);
static_assert(Str::Number<int> && Str::Number<double> && !Str::Number<bool>);

// ── Integers ────────────────────────────────────────────────────────────────────────────────────

TEST(StringParseTests, ParsesIntegers)
{
    EXPECT_EQ(Str::parseNumber<int>("0"), 0);
    EXPECT_EQ(Str::parseNumber<int>("123"), 123);
    EXPECT_EQ(Str::parseNumber<int>("-123"), -123);
    EXPECT_EQ(Str::parseNumber<int>("+123"), 123);
    EXPECT_EQ(Str::parseNumber<long long>("9000000000"), 9'000'000'000LL);
}

TEST(StringParseTests, TrimsWhitespaceAtBothEnds)
{
    EXPECT_EQ(Str::parseNumber<int>("  42\t\n"), 42);
    EXPECT_EQ(Str::parseNumber<double>(" 1.5 "), 1.5);
}

TEST(StringParseTests, RejectsTextThatIsNotEntirelyANumber)
{
    for (const std::string_view text : {"", "   ", "abc", "12abc", "4 2", "1.5", "+", "-", "+-1", "-+1", "++1", "--1"}) {
        SCOPED_TRACE(text);
        EXPECT_EQ(Str::parseNumber<int>(text), std::nullopt);
    }
}

TEST(StringParseTests, RejectsValuesOutOfRange)
{
    constexpr long long kMax = std::numeric_limits<int>::max();
    constexpr long long kMin = std::numeric_limits<int>::min();
    EXPECT_EQ(Str::parseNumber<int>(std::to_string(kMax)), kMax);
    EXPECT_EQ(Str::parseNumber<int>(std::to_string(kMin)), kMin);
    EXPECT_EQ(Str::parseNumber<int>(std::to_string(kMax + 1)), std::nullopt);
    EXPECT_EQ(Str::parseNumber<int>(std::to_string(kMin - 1)), std::nullopt);
    EXPECT_EQ(Str::parseNumber<std::uint8_t>("255"), 255);
    EXPECT_EQ(Str::parseNumber<std::uint8_t>("256"), std::nullopt);
}

TEST(StringParseTests, UnsignedRejectsNegative)
{
    EXPECT_EQ(Str::parseNumber<unsigned>("-1"), std::nullopt);
    EXPECT_EQ(Str::parseNumber<unsigned>("+1"), 1U);
}

TEST(StringParseTests, ParsesOtherBases)
{
    EXPECT_EQ(Str::parseNumber<int>("1010", 2), 10);
    EXPECT_EQ(Str::parseNumber<int>("ff", 16), 255);
    EXPECT_EQ(Str::parseNumber<int>("0xff", 16), 255);
    EXPECT_EQ(Str::parseNumber<int>("0XFF", 16), 255);
    EXPECT_EQ(Str::parseNumber<int>("-0x10", 16), std::nullopt);   // the sign goes after the prefix: "-10"
    EXPECT_EQ(Str::parseNumber<int>("-10", 16), -16);
    EXPECT_EQ(Str::parseNumber<int>("z", 36), 35);
    EXPECT_EQ(Str::parseNumber<int>("2", 2), std::nullopt);
    EXPECT_EQ(Str::parseNumber<int>("0x", 16), std::nullopt);
}

TEST(StringParseTests, RejectsInvalidBases)
{
    EXPECT_EQ(Str::parseNumber<int>("1", 1), std::nullopt);
    EXPECT_EQ(Str::parseNumber<int>("1", 37), std::nullopt);
    EXPECT_EQ(Str::parseNumber<double>("1", 16), std::nullopt);
}

// ── Floating point ──────────────────────────────────────────────────────────────────────────────

TEST(StringParseTests, ParsesFloatingPoint)
{
    EXPECT_EQ(Str::parseNumber<double>("3.25"), 3.25);
    EXPECT_EQ(Str::parseNumber<double>("-0.5"), -0.5);
    EXPECT_EQ(Str::parseNumber<double>("+2"), 2.0);
    EXPECT_EQ(Str::parseNumber<double>("1e3"), 1000.0);
    EXPECT_EQ(Str::parseNumber<float>("0.25"), 0.25F);
    EXPECT_EQ(Str::parseNumber<double>("1.5x"), std::nullopt);
    EXPECT_EQ(Str::parseNumber<double>("1,5"), std::nullopt);   // no locale: the decimal point is '.'
}

TEST(StringParseTests, ParsesInfinityAndNan)
{
    EXPECT_TRUE(std::isinf(Str::parseNumber<double>("inf").value_or(0.0)));   // 0.0 is neither: a failure stays a failure
    EXPECT_TRUE(std::isnan(Str::parseNumber<double>("nan").value_or(0.0)));
}

// ── Booleans ────────────────────────────────────────────────────────────────────────────────────

TEST(StringParseTests, ParsesBooleansIgnoringCase)
{
    for (const std::string_view text : {"true", "TRUE", "yes", "Yes", "on", "ON", "1", "  true  "}) {
        SCOPED_TRACE(text);
        EXPECT_EQ(Str::parseBool(text), true);
    }
    for (const std::string_view text : {"false", "False", "no", "NO", "off", "Off", "0", "\tno\n"}) {
        SCOPED_TRACE(text);
        EXPECT_EQ(Str::parseBool(text), false);
    }
}

TEST(StringParseTests, RejectsOtherBooleans)
{
    for (const std::string_view text : {"", "maybe", "2", "yess", "t", "o n"}) {
        SCOPED_TRACE(text);
        EXPECT_EQ(Str::parseBool(text), std::nullopt);
    }
}
