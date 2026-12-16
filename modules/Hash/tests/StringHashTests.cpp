#include <NVLib/Hash/StringHash.hpp>

#include <NVLib/Hash/Wyhash.hpp>

#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <functional>
#include <memory_resource>
#include <new>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

namespace Hash = NVLib::Hash;

namespace {

    using Ids = std::unordered_map<std::string, int, Hash::StringHash, std::equal_to<>>;
    using Names = std::unordered_set<std::string, Hash::StringHash, std::equal_to<>>;

    constexpr std::string_view kPlayer = "player";
    constexpr std::size_t kPlayerHash = Hash::wyhash(kPlayer);

}

// ── Compile time: the hash is constexpr, and costs nothing in a table ───────────────────────────

static_assert(Hash::StringHash()(kPlayer) == kPlayerHash);
static_assert(Hash::StringHash()("player") == kPlayerHash);
static_assert(Hash::StringHash()(std::string("player")) == kPlayerHash);
static_assert(Hash::StringHash()("") == Hash::wyhash(""));

static_assert(std::is_empty_v<Hash::StringHash>);
static_assert(sizeof(Ids) == sizeof(std::unordered_map<std::string, int>));
static_assert(std::is_nothrow_invocable_r_v<std::size_t, const Hash::StringHash&, std::string_view>);
static_assert(!std::invocable<Hash::StringHash, std::nullptr_t>);

// ── StringHash ──────────────────────────────────────────────────────────────────────────────────

TEST(HashStringHashTests, GivesTheSameHashForEveryTypeOfText)
{
    const std::string string(kPlayer);
    const char* const literal = string.c_str();
    EXPECT_EQ(Hash::StringHash()(string), kPlayerHash);
    EXPECT_EQ(Hash::StringHash()(std::string_view(string)), kPlayerHash);
    EXPECT_EQ(Hash::StringHash()(literal), kPlayerHash);
    EXPECT_NE(Hash::StringHash()("Player"), kPlayerHash);
}

TEST(HashStringHashTests, FindsTheKeysOfAMap)
{
    Ids ids = {{"ada", 1}, {"grace", 2}};
    const std::string_view line = "grace hopper";

    const auto found = ids.find(line.substr(0, 5));
    ASSERT_NE(found, ids.end());
    EXPECT_EQ(found->second, 2);
    EXPECT_NE(ids.find("ada"), ids.end());
    EXPECT_EQ(ids.find(line), ids.end());

    EXPECT_TRUE(ids.contains(line.substr(0, 5)));
    EXPECT_EQ(ids.count("ada"), 1U);
    const auto [first, last] = ids.equal_range(line.substr(0, 5));
    EXPECT_EQ(first, found);
    EXPECT_NE(first, last);

    ids.erase(found);   // by its iterator, since erase() wants a std::string
    EXPECT_FALSE(ids.contains("grace"));
    EXPECT_TRUE(ids.contains("ada"));
}

TEST(HashStringHashTests, FindsTheKeysOfASet)
{
    const Names names = {"ada", "grace"};
    EXPECT_TRUE(names.contains(std::string_view("ada")));
    EXPECT_TRUE(names.contains("grace"));
    EXPECT_FALSE(names.contains("alan"));
    EXPECT_FALSE(names.contains(""));
}

TEST(HashStringHashTests, FindsEveryKeyOfALargeTable)
{
    constexpr int kKeys = 1000;

    Ids ids;
    for (int key = 0; key < kKeys; ++key)
        ids[std::to_string(key)] = key;
    EXPECT_EQ(ids.size(), 1U * kKeys);
    for (int key = 0; key < kKeys; ++key) {
        const std::string text = std::to_string(key) + " and more";
        const auto found = ids.find(std::string_view(text).substr(0, text.find(' ')));
        ASSERT_NE(found, ids.end()) << key;
        EXPECT_EQ(found->second, key);
    }
}

TEST(HashStringHashTests, ReadsTheWholeKey)
{
    constexpr std::string_view kWithNull("a\0b", 3);
    const std::string longKey(100, 'k');

    EXPECT_EQ(Hash::StringHash()(kWithNull), Hash::wyhash(kWithNull));
    EXPECT_EQ(Hash::StringHash()(longKey), Hash::wyhash(longKey));

    const Names names = {"", std::string(kWithNull), "caf\xC3\xA9"};
    EXPECT_TRUE(names.contains(""));
    EXPECT_TRUE(names.contains(std::string_view()));
    EXPECT_TRUE(names.contains(kWithNull));
    EXPECT_FALSE(names.contains("a"));
    EXPECT_TRUE(names.contains("caf\xC3\xA9"));   // UTF-8
    EXPECT_FALSE(names.contains("cafe"));
}

TEST(HashStringHashTests, LooksUpALongKeyWithoutAllocating)
{
    const std::string key(100, 'k');   // too long for the buffer inside a std::string
    const std::unordered_map<std::pmr::string, int, Hash::StringHash, std::equal_to<>> table = {{std::pmr::string(key), 1}};

    // From here, a new std::pmr::string cannot allocate: it throws std::bad_alloc.
    std::pmr::memory_resource* const previous = std::pmr::set_default_resource(std::pmr::null_memory_resource());
    EXPECT_THROW(static_cast<void>(std::pmr::string(key)), std::bad_alloc);
    EXPECT_NO_THROW(EXPECT_TRUE(table.contains(std::string_view(key))));
    EXPECT_NO_THROW(EXPECT_TRUE(table.contains(key.c_str())));
    EXPECT_NO_THROW(EXPECT_NE(table.find(std::string_view(key)), table.end()));
    EXPECT_NO_THROW(EXPECT_FALSE(table.contains(std::string_view(key).substr(1))));
    std::pmr::set_default_resource(previous);
}
