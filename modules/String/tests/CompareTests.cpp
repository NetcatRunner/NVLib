#include <NVLib/String/Compare.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <compare>
#include <cstddef>
#include <string>
#include <string_view>

namespace Str = NVLib::String;

// ── Compile time: everything is constexpr ───────────────────────────────────────────────────────

static_assert(Str::contains("NVLib", "Lib") && Str::contains("NVLib", 'V'));
static_assert(Str::equalsIgnoreCase("NVLib", "nvLIB"));
static_assert(Str::startsWithIgnoreCase("HTTP://host", "http://"));
static_assert(Str::endsWithIgnoreCase("photo.JPG", ".jpg"));
static_assert(Str::findIgnoreCase("Hello World", "WORLD") == std::string_view("Hello ").size());
static_assert(Str::compareIgnoreCase("apple", "BANANA") < 0);

// ── contains() ──────────────────────────────────────────────────────────────────────────────────

TEST(StringCompareTests, ContainsIsCaseSensitive)
{
    EXPECT_TRUE(Str::contains("hello world", "lo w"));
    EXPECT_FALSE(Str::contains("hello world", "World"));
    EXPECT_TRUE(Str::contains("hello", 'e'));
    EXPECT_FALSE(Str::contains("hello", 'E'));
}

TEST(StringCompareTests, EmptyNeedleIsAlwaysFound)
{
    EXPECT_TRUE(Str::contains("", ""));
    EXPECT_TRUE(Str::contains("abc", ""));
    EXPECT_TRUE(Str::containsIgnoreCase("abc", ""));
}

// ── equalsIgnoreCase(), startsWithIgnoreCase(), endsWithIgnoreCase() ────────────────────────────

TEST(StringCompareTests, EqualsIgnoresCase)
{
    EXPECT_TRUE(Str::equalsIgnoreCase("Content-Type", "content-type"));
    EXPECT_TRUE(Str::equalsIgnoreCase("", ""));
    EXPECT_FALSE(Str::equalsIgnoreCase("abc", "abd"));
    EXPECT_FALSE(Str::equalsIgnoreCase("abc", "ab"));
}

TEST(StringCompareTests, IgnoresTheCaseOfAsciiLettersOnly)
{
    EXPECT_FALSE(Str::equalsIgnoreCase("[", "{"));             // '[' + 32 == '{': not letters
    EXPECT_FALSE(Str::equalsIgnoreCase("\xC9", "\xE9"));       // É and é in Latin-1: not ASCII
}

TEST(StringCompareTests, StartsAndEndsWithIgnoreCase)
{
    EXPECT_TRUE(Str::startsWithIgnoreCase("README.md", "readme"));
    EXPECT_TRUE(Str::endsWithIgnoreCase("README.md", ".MD"));
    EXPECT_TRUE(Str::startsWithIgnoreCase("abc", ""));
    EXPECT_TRUE(Str::endsWithIgnoreCase("abc", ""));
    EXPECT_FALSE(Str::startsWithIgnoreCase("ab", "abc"));
    EXPECT_FALSE(Str::endsWithIgnoreCase("bc", "abc"));
}

// ── findIgnoreCase(), containsIgnoreCase() ──────────────────────────────────────────────────────

TEST(StringCompareTests, FindsIgnoringCase)
{
    EXPECT_EQ(Str::findIgnoreCase("Hello World", "world"), 6U);
    EXPECT_EQ(Str::findIgnoreCase("abcABC", "abc", 1), 3U);
    EXPECT_EQ(Str::findIgnoreCase("abc", "x"), std::string_view::npos);
    EXPECT_EQ(Str::findIgnoreCase("ab", "abc"), std::string_view::npos);
    EXPECT_TRUE(Str::containsIgnoreCase("Hello World", "O W"));
    EXPECT_FALSE(Str::containsIgnoreCase("Hello", "xyz"));
}

TEST(StringCompareTests, FindEmptyNeedleLikeStringView)
{
    for (const std::size_t from : {0U, 2U, 3U, 4U}) {
        SCOPED_TRACE(from);
        EXPECT_EQ(Str::findIgnoreCase("abc", "", from), std::string_view("abc").find("", from));
    }
}

// ── compareIgnoreCase() ─────────────────────────────────────────────────────────────────────────

TEST(StringCompareTests, ComparesIgnoringCase)
{
    EXPECT_EQ(Str::compareIgnoreCase("abc", "ABC"), std::weak_ordering::equivalent);
    EXPECT_EQ(Str::compareIgnoreCase("abc", "ABD"), std::weak_ordering::less);
    EXPECT_EQ(Str::compareIgnoreCase("b", "A"), std::weak_ordering::greater);
}

TEST(StringCompareTests, ShorterPrefixComesFirst)
{
    // A std::weak_ordering compares with the literal 0 only, not with an int: no EXPECT_LT(..., 0).
    EXPECT_TRUE(Str::compareIgnoreCase("ab", "ABC") < 0);
    EXPECT_TRUE(Str::compareIgnoreCase("ABC", "ab") > 0);
    EXPECT_TRUE(Str::compareIgnoreCase("", "a") < 0);
    EXPECT_TRUE(Str::compareIgnoreCase("", "") == 0);
}

TEST(StringCompareTests, SortsIgnoringCase)
{
    std::array<std::string, 4> words = {"cherry", "Banana", "apple", "Date"};
    std::ranges::sort(words, [](const std::string& a, const std::string& b) { return Str::compareIgnoreCase(a, b) < 0; });
    EXPECT_EQ(words, (std::array<std::string, 4>{"apple", "Banana", "cherry", "Date"}));
}
