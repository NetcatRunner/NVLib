#include <NVLib/Hash/Fnv1a.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace Hash = NVLib::Hash;
using NVLib::Hash::Literals::operator""_hash;

namespace {

    // The reference values of FNV-1a 64, from its specification.
    constexpr std::uint64_t kEmptyHash = 0xcbf29ce484222325;
    constexpr std::uint64_t kAHash = 0xaf63dc4c8601ec8c;
    constexpr std::uint64_t kFoobarHash = 0x85944171f73967e8;

}

// ── Compile time: fnv1a() is constexpr and _hash is consteval ────────────────────────────────────

static_assert(Hash::fnv1a("") == kEmptyHash);
static_assert(Hash::fnv1a("a") == kAHash);
static_assert(Hash::fnv1a("foobar") == kFoobarHash);
static_assert("foobar"_hash == Hash::fnv1a("foobar"));

// ── Run time ────────────────────────────────────────────────────────────────────────────────────

TEST(HashFnv1aTests, MatchesTheReferenceValues)
{
    const std::string empty;
    const std::string a = "a";
    const std::string foobar = "foobar";
    EXPECT_EQ(Hash::fnv1a(empty), kEmptyHash);
    EXPECT_EQ(Hash::fnv1a(a), kAHash);
    EXPECT_EQ(Hash::fnv1a(foobar), kFoobarHash);
}

TEST(HashFnv1aTests, RunTimeMatchesCompileTime)
{
    const std::string command = "start";
    EXPECT_EQ(Hash::fnv1a(command), "start"_hash);
}

TEST(HashFnv1aTests, DifferentStringsGiveDifferentHashes)
{
    EXPECT_NE(Hash::fnv1a("start"), Hash::fnv1a("stop"));
    EXPECT_NE(Hash::fnv1a("ab"), Hash::fnv1a("ba"));
    EXPECT_NE(Hash::fnv1a("a"), Hash::fnv1a("A"));
    EXPECT_NE(Hash::fnv1a(""), Hash::fnv1a(std::string_view("\0", 1)));
}

TEST(HashFnv1aTests, HashesEveryByte)
{
    const std::string_view withNull("a\0b", 3);
    EXPECT_NE(Hash::fnv1a(withNull), Hash::fnv1a("ab"));
    EXPECT_NE(Hash::fnv1a("café"), Hash::fnv1a("cafe"));
    EXPECT_NE(Hash::fnv1a("\xFF"), Hash::fnv1a("\x7F"));   // a negative char counts as a byte
}

TEST(HashFnv1aTests, SwitchesOnStrings)
{
    const auto action = [](std::string_view command) {
        switch (Hash::fnv1a(command)) {
            case "start"_hash: return 1;
            case "stop"_hash: return 2;
            default: return 0;
        }
    };
    EXPECT_EQ(action("start"), 1);
    EXPECT_EQ(action("stop"), 2);
    EXPECT_EQ(action("pause"), 0);
}
