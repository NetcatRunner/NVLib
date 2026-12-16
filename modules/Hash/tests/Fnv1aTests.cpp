#include <NVLib/Hash/Fnv1a.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Hash = NVLib::Hash;
using NVLib::Hash::Literals::operator""_hash;
using NVLib::Hash::Literals::operator""_hash32;

namespace {

    // The reference values of FNV-1a 64, from its specification.
    constexpr std::uint64_t kEmptyHash = 0xcbf29ce484222325;
    constexpr std::uint64_t kAHash = 0xaf63dc4c8601ec8c;
    constexpr std::uint64_t kFoobarHash = 0x85944171f73967e8;

    // The same for FNV-1a 32.
    constexpr std::uint32_t kEmptyHash32 = 0x811c9dc5;
    constexpr std::uint32_t kAHash32 = 0xe40c292c;
    constexpr std::uint32_t kFoobarHash32 = 0xbf9cf968;

    constexpr std::array kFoobarBytes = {std::byte{'f'}, std::byte{'o'}, std::byte{'o'}, std::byte{'b'}, std::byte{'a'}, std::byte{'r'}};

    /// A text and its two hashes, computed without NVLib.
    struct Reference final {
        std::string_view text;
        std::uint64_t hash = 0;
        std::uint32_t hash32 = 0;
    };

    constexpr std::array kReferences = {
        Reference{.text = "", .hash = kEmptyHash, .hash32 = kEmptyHash32},
        Reference{.text = "a", .hash = kAHash, .hash32 = kAHash32},
        Reference{.text = "foobar", .hash = kFoobarHash, .hash32 = kFoobarHash32},
        Reference{.text = "chongo was here!\n", .hash = 0x46810940eff5f915, .hash32 = 0xd49930d5},
        Reference{.text = {"\xFF\0\0\x01", 4}, .hash = 0x6961196491cc682d, .hash32 = 0xc48fb86d},
        Reference{.text = {"a\0b", 3}, .hash = 0xe5d29919042666b2, .hash32 = 0x10f3abd2},
        Reference{.text = "caf\xC3\xA9", .hash = 0x48e8823acfa40d89, .hash32 = 0xa82b5049},   // UTF-8
    };

    /// Whether Fnv1a gives `hash` for `data`, cut in two at every position.
    template <typename Data>
    constexpr bool givesTheSameHashForAnyCut(Data data, std::uint64_t hash)
    {
        for (std::size_t cut = 0; cut <= data.size(); ++cut) {
            const auto middle = std::next(data.begin(), static_cast<std::ptrdiff_t>(cut));
            if (Hash::Fnv1a().update(Data(data.begin(), middle)).update(Data(middle, data.end())).value() != hash)
                return false;
        }
        return true;
    }

}

// ── Compile time: the hashes are constexpr and the literals are consteval ────────────────────────

static_assert(Hash::fnv1a("") == kEmptyHash);
static_assert(Hash::fnv1a("a") == kAHash);
static_assert(Hash::fnv1a("foobar") == kFoobarHash);
static_assert("foobar"_hash == Hash::fnv1a("foobar"));

static_assert(Hash::fnv1a32("") == kEmptyHash32);
static_assert(Hash::fnv1a32("a") == kAHash32);
static_assert(Hash::fnv1a32("foobar") == kFoobarHash32);
static_assert("foobar"_hash32 == Hash::fnv1a32("foobar"));
static_assert(std::same_as<decltype("foobar"_hash32), std::uint32_t>);

static_assert(Hash::fnv1a(kFoobarBytes) == kFoobarHash);
static_assert(Hash::fnv1a32(kFoobarBytes) == kFoobarHash32);

static_assert(Hash::Fnv1a().value() == kEmptyHash);
static_assert(givesTheSameHashForAnyCut(std::string_view("foobar"), kFoobarHash));
static_assert(givesTheSameHashForAnyCut(std::span<const std::byte>(kFoobarBytes), kFoobarHash));

// ── fnv1a() and fnv1a32() ───────────────────────────────────────────────────────────────────────

TEST(HashFnv1aTests, MatchesTheReferenceValues)
{
    for (const Reference& reference : kReferences) {
        const std::string text(reference.text);
        EXPECT_EQ(Hash::fnv1a(text), reference.hash) << testing::PrintToString(text);
        EXPECT_EQ(Hash::fnv1a32(text), reference.hash32) << testing::PrintToString(text);
    }
}

TEST(HashFnv1aTests, HashesBytesAsTheTextOfTheSameContent)
{
    for (const Reference& reference : kReferences) {
        const std::span<const std::byte> bytes = std::as_bytes(std::span(reference.text));
        EXPECT_EQ(Hash::fnv1a(bytes), reference.hash) << testing::PrintToString(reference.text);
        EXPECT_EQ(Hash::fnv1a32(bytes), reference.hash32) << testing::PrintToString(reference.text);
    }
}

TEST(HashFnv1aTests, HashesAnyContiguousBytes)
{
    std::vector<std::byte> bytes(kFoobarBytes.begin(), kFoobarBytes.end());
    EXPECT_EQ(Hash::fnv1a(bytes), kFoobarHash);
    EXPECT_EQ(Hash::fnv1a(std::span(bytes)), kFoobarHash);   // of mutable bytes
    EXPECT_EQ(Hash::fnv1a(std::vector<std::byte>()), kEmptyHash);
    EXPECT_EQ(Hash::fnv1a32(bytes), kFoobarHash32);
    EXPECT_EQ(Hash::fnv1a32(std::vector<std::byte>()), kEmptyHash32);
}

TEST(HashFnv1aTests, RunTimeMatchesCompileTime)
{
    const std::string command = "start";
    EXPECT_EQ(Hash::fnv1a(command), "start"_hash);
    EXPECT_EQ(Hash::fnv1a32(command), "start"_hash32);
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

TEST(HashFnv1aTests, IsNotHalfOfTheOtherSize)
{
    constexpr int kHalf = 32;

    EXPECT_NE(Hash::fnv1a32("foobar"), static_cast<std::uint32_t>(kFoobarHash));
    EXPECT_NE(Hash::fnv1a32("foobar"), static_cast<std::uint32_t>(kFoobarHash >> kHalf));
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

TEST(HashFnv1aTests, SwitchesOnStringsIn32Bits)
{
    const auto action = [](std::string_view command) {
        switch (Hash::fnv1a32(command)) {
            case "start"_hash32: return 1;
            case "stop"_hash32: return 2;
            default: return 0;
        }
    };
    EXPECT_EQ(action("start"), 1);
    EXPECT_EQ(action("stop"), 2);
    EXPECT_EQ(action("pause"), 0);
}

// ── Fnv1a ───────────────────────────────────────────────────────────────────────────────────────

TEST(HashFnv1aTests, GivesTheHashOfTheWholeForAnyCut)
{
    for (const Reference& reference : kReferences) {
        EXPECT_TRUE(givesTheSameHashForAnyCut(reference.text, reference.hash)) << testing::PrintToString(reference.text);
        EXPECT_TRUE(givesTheSameHashForAnyCut(std::as_bytes(std::span(reference.text)), reference.hash)) << testing::PrintToString(reference.text);
    }
}

TEST(HashFnv1aTests, MixesTextAndBytes)
{
    const std::string name = "foo";
    const std::span<const std::byte> end = std::span(kFoobarBytes).last<3>();
    EXPECT_EQ(Hash::Fnv1a().update(name).update(end).value(), kFoobarHash);
    EXPECT_EQ(Hash::Fnv1a().update(std::as_bytes(std::span(name))).update("bar").value(), kFoobarHash);
}

TEST(HashFnv1aTests, GivesItsValueAtAnyTime)
{
    Hash::Fnv1a hash;
    EXPECT_EQ(hash.value(), kEmptyHash);
    EXPECT_EQ(hash.update("a").value(), kAHash);
    EXPECT_EQ(hash.value(), kAHash);
    EXPECT_EQ(hash.update("").update(std::span<const std::byte>()).value(), kAHash);   // nothing to add
    EXPECT_EQ(hash.update("b").value(), Hash::fnv1a("ab"));
}

TEST(HashFnv1aTests, ChainsTheUpdatesOfOneObject)
{
    Hash::Fnv1a hash;
    EXPECT_EQ(&hash.update("a"), &hash);
    EXPECT_EQ(&hash.update(kFoobarBytes), &hash);
}

TEST(HashFnv1aTests, ContinuesACopyOnItsOwn)
{
    Hash::Fnv1a folder;
    folder.update("textures/");

    Hash::Fnv1a hero = folder;
    Hash::Fnv1a wall = folder;
    EXPECT_EQ(hero.update("hero.png").value(), "textures/hero.png"_hash);
    EXPECT_EQ(wall.update("wall.png").value(), "textures/wall.png"_hash);
    EXPECT_EQ(folder.value(), "textures/"_hash);
}

TEST(HashFnv1aTests, HashesALongDataInBlocks)
{
    constexpr std::size_t kSize = 100'000;
    constexpr std::size_t kBlock = 4096;

    std::string data(kSize, '\0');
    std::ranges::generate(data, [value = 0U]() mutable { return static_cast<char>(value++); });   // every byte, 0x80 to 0xFF included

    Hash::Fnv1a hash;
    for (std::size_t offset = 0; offset < data.size(); offset += kBlock)
        hash.update(std::string_view(data).substr(offset, kBlock));
    EXPECT_EQ(hash.value(), Hash::fnv1a(data));
}
