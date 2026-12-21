#include <NVLib/Uuid/Format.hpp>

#include <NVLib/Uuid/Type.hpp>

#include <gtest/gtest.h>

#include <format>
#include <iterator>
#include <string>
#include <type_traits>
#include <vector>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;

namespace {

    constexpr Uuid::Uuid kId = "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid;

}

// ── std::format() ────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(std::is_default_constructible_v<std::formatter<Uuid::Uuid, char>>);
static_assert(!std::is_default_constructible_v<std::formatter<Uuid::Uuid, wchar_t>>);   // char only

TEST(UuidFormatTests, WritesTheTextOfToString)
{
    EXPECT_EQ(std::format("{}", kId), "f81d4fae-7dec-11d0-a765-00a0c91e6bf6");
    EXPECT_EQ(std::format("{}", kId), Uuid::toString(kId));
    EXPECT_EQ(std::format("{}", Uuid::Uuid()), "00000000-0000-0000-0000-000000000000");
    EXPECT_EQ(std::format("user {}: {}", kId, 3), "user f81d4fae-7dec-11d0-a765-00a0c91e6bf6: 3");
}

TEST(UuidFormatTests, AlignsLikeAString)
{
    EXPECT_EQ(std::format("{:>40}", kId), "    f81d4fae-7dec-11d0-a765-00a0c91e6bf6");
    EXPECT_EQ(std::format("{:40}|", kId), "f81d4fae-7dec-11d0-a765-00a0c91e6bf6    |");
    EXPECT_EQ(std::format("{:*^40}", kId), "**f81d4fae-7dec-11d0-a765-00a0c91e6bf6**");
    EXPECT_EQ(std::format("{:>{}}", kId, 38), "  f81d4fae-7dec-11d0-a765-00a0c91e6bf6");
    EXPECT_EQ(std::format("{:>10}", kId), "f81d4fae-7dec-11d0-a765-00a0c91e6bf6");   // a width never cuts
}

TEST(UuidFormatTests, KeepsTheFirstCharactersWithAPrecision)
{
    EXPECT_EQ(std::format("{:.8}", kId), "f81d4fae");
    EXPECT_EQ(std::format("{:>10.8}", kId), "  f81d4fae");
}

TEST(UuidFormatTests, WritesIntoAnyOutput)
{
    std::string text = "id=";
    std::format_to(std::back_inserter(text), "{}", kId);

    EXPECT_EQ(text, "id=f81d4fae-7dec-11d0-a765-00a0c91e6bf6");
    EXPECT_EQ(std::formatted_size("{}", kId), 36U);
}

TEST(UuidFormatTests, RefusesTheFormatSpecOfANumber)
{
    EXPECT_THROW(static_cast<void>(std::vformat("{:x}", std::make_format_args(kId))), std::format_error);
}

#ifdef __cpp_lib_format_ranges   // since GCC 15
TEST(UuidFormatTests, WritesARangeWithoutQuotes)
{
    const std::vector<Uuid::Uuid> ids = {kId, Uuid::Uuid()};
    EXPECT_EQ(std::format("{}", ids), "[f81d4fae-7dec-11d0-a765-00a0c91e6bf6, 00000000-0000-0000-0000-000000000000]");
}
#endif
