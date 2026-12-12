#include <NVLib/String/Case.hpp>
#include <NVLib/String/Char.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <string_view>

namespace Str = NVLib::String;

namespace {

    constexpr int kByteEnd = 256;   // a byte is [0, 256)

}

// ── In place ────────────────────────────────────────────────────────────────────────────────────

TEST(StringCaseTests, ConvertsInPlace)
{
    std::string lower = "Hello, World!";
    std::string upper = "Hello, World!";
    Str::toLower(lower);
    Str::toUpper(upper);
    EXPECT_EQ(lower, "hello, world!");
    EXPECT_EQ(upper, "HELLO, WORLD!");
}

TEST(StringCaseTests, EmptyStringStaysEmpty)
{
    std::string str;
    Str::toLower(str);
    EXPECT_TRUE(str.empty());
    Str::toUpper(str);
    EXPECT_TRUE(str.empty());
    EXPECT_EQ(Str::toLowerCopy(""), "");
    EXPECT_EQ(Str::toUpperCopy(""), "");
}

TEST(StringCaseTests, KeepsEverythingButAsciiLetters)
{
    const std::string others = "0123456789 \t\n!?@[]{}_-+=~";
    EXPECT_EQ(Str::toLowerCopy(others), others);
    EXPECT_EQ(Str::toUpperCopy(others), others);
}

TEST(StringCaseTests, KeepsTheBytesOfUtf8)
{
    const std::string utf8 = "Élan café ß";   // only E, l, a, n, c, a, f, e change
    EXPECT_EQ(Str::toLowerCopy(utf8), "Élan café ß");
    EXPECT_EQ(Str::toUpperCopy(utf8), "ÉLAN CAFé ß");
}

TEST(StringCaseTests, AlreadyConvertedIsUnchanged)
{
    EXPECT_EQ(Str::toLowerCopy("abc"), "abc");
    EXPECT_EQ(Str::toUpperCopy("ABC"), "ABC");
}

TEST(StringCaseTests, MatchesTheCharVersionForEveryByte)
{
    std::string bytes;
    for (int i = 0; i < kByteEnd; ++i)
        bytes += static_cast<char>(i);

    const std::string lower = Str::toLowerCopy(bytes);
    const std::string upper = Str::toUpperCopy(bytes);
    ASSERT_EQ(lower.size(), bytes.size());
    ASSERT_EQ(upper.size(), bytes.size());
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        EXPECT_EQ(lower[i], Str::toLower(bytes[i]));
        EXPECT_EQ(upper[i], Str::toUpper(bytes[i]));
    }
}

// ── Copies ──────────────────────────────────────────────────────────────────────────────────────

TEST(StringCaseTests, CopyLeavesTheSourceUnchanged)
{
    const std::string source = "MiXeD";
    EXPECT_EQ(Str::toLowerCopy(source), "mixed");
    EXPECT_EQ(Str::toUpperCopy(source), "MIXED");
    EXPECT_EQ(source, "MiXeD");
}

TEST(StringCaseTests, CopyAcceptsAnyStringView)
{
    constexpr std::string_view kView = "View";
    EXPECT_EQ(Str::toLowerCopy(kView.substr(1)), "iew");
    EXPECT_EQ(Str::toUpperCopy("literal"), "LITERAL");
}
