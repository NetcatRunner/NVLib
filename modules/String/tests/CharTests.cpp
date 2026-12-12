#include <NVLib/String/Char.hpp>

#include <gtest/gtest.h>

#include <cctype>

namespace Str = NVLib::String;

namespace {

    constexpr int kAsciiEnd = 128;   // ASCII is [0, 128)
    constexpr int kByteEnd = 256;    // a byte is [0, 256)

}

// ── Compile time: every function is constexpr ───────────────────────────────────────────────────

static_assert(Str::isSpace(' ') && Str::isSpace('\t') && Str::isSpace('\n') && Str::isSpace('\v') && Str::isSpace('\f') && Str::isSpace('\r'));
static_assert(!Str::isSpace('a') && !Str::isSpace('\0'));
static_assert(Str::isDigit('0') && Str::isDigit('9') && !Str::isDigit('a'));
static_assert(Str::isUpper('A') && Str::isUpper('Z') && !Str::isUpper('a'));
static_assert(Str::isLower('a') && Str::isLower('z') && !Str::isLower('A'));
static_assert(Str::isAlpha('a') && Str::isAlpha('Z') && !Str::isAlpha('1'));
static_assert(Str::isAlnum('a') && Str::isAlnum('7') && !Str::isAlnum('_'));
static_assert(Str::isHexDigit('f') && Str::isHexDigit('F') && Str::isHexDigit('9') && !Str::isHexDigit('g'));
static_assert(Str::toLower('A') == 'a' && Str::toLower('a') == 'a' && Str::toLower('1') == '1');
static_assert(Str::toUpper('z') == 'Z' && Str::toUpper('Z') == 'Z' && Str::toUpper('-') == '-');

// ── Every ASCII character: the same answer as <cctype> in the "C" locale ────────────────────────

TEST(StringCharTests, MatchesCctypeForEveryAsciiCharacter)
{
    for (int i = 0; i < kAsciiEnd; ++i) {
        const char c = static_cast<char>(i);
        SCOPED_TRACE(i);
        EXPECT_EQ(Str::isSpace(c), std::isspace(i) != 0);
        EXPECT_EQ(Str::isDigit(c), std::isdigit(i) != 0);
        EXPECT_EQ(Str::isUpper(c), std::isupper(i) != 0);
        EXPECT_EQ(Str::isLower(c), std::islower(i) != 0);
        EXPECT_EQ(Str::isAlpha(c), std::isalpha(i) != 0);
        EXPECT_EQ(Str::isAlnum(c), std::isalnum(i) != 0);
        EXPECT_EQ(Str::isHexDigit(c), std::isxdigit(i) != 0);
        EXPECT_EQ(Str::toLower(c), static_cast<char>(std::tolower(i)));
        EXPECT_EQ(Str::toUpper(c), static_cast<char>(std::toupper(i)));
    }
}

// ── Bytes outside ASCII: accepted, in no class, unchanged ───────────────────────────────────────

TEST(StringCharTests, NonAsciiBytesAreInNoClassAndUnchanged)
{
    for (int i = kAsciiEnd; i < kByteEnd; ++i) {
        const char c = static_cast<char>(i);   // negative where char is signed: still well-defined here
        SCOPED_TRACE(i);
        EXPECT_FALSE(Str::isSpace(c));
        EXPECT_FALSE(Str::isAlnum(c));
        EXPECT_FALSE(Str::isHexDigit(c));
        EXPECT_EQ(Str::toLower(c), c);
        EXPECT_EQ(Str::toUpper(c), c);
    }
}
