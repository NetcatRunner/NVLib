#include <NVLib/Hash/Combine.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <list>
#include <memory>
#include <optional>
#include <ranges>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace Hash = NVLib::Hash;

namespace {

    /// A value whose `std::hash` is itself, at compile time too: the results do not depend on the standard library.
    struct Id final {
        std::uint64_t value = 0;
    };

    /// A key made of two fields, hashed with hashValues().
    struct Font final {
        std::string name;
        int size = 0;

        bool operator==(const Font&) const = default;
    };

    /// A type without a `std::hash`.
    struct Unhashable final {
        int value = 0;
    };

}

template <>
struct std::hash<Id> {
    constexpr std::size_t operator()(const Id& id) const noexcept { return id.value; }
};

template <>
struct std::hash<Font> {
    std::size_t operator()(const Font& font) const noexcept { return Hash::hashValues(font.name, font.size); }
};

namespace {

    constexpr std::uint64_t kIncrement = 0x9e3779b97f4a7c15;
    constexpr std::uint64_t kLargest = std::numeric_limits<std::uint64_t>::max();

    /// The first outputs of SplitMix64 from the seed 0: output number `n` is the mix() of `n` increments.
    constexpr std::array<std::uint64_t, 5> kSplitMix64 = {0xe220a8397b1dcdaf, 0x6e789e6aa1b965f4, 0x06c45d188009454f, 0xf88bb8a8724c81ec,
                                                          0x1b39896a51a8749b};

    /// The hash of two zeros, the first output of SplitMix64.
    constexpr std::uint64_t kZerosHash = kSplitMix64.front();

    /// Two values and their hash, computed without NVLib.
    struct Pair final {
        std::uint64_t first = 0;
        std::uint64_t second = 0;
        std::uint64_t hash = 0;
    };

    constexpr std::array kPairs = {
        Pair{.first = 0, .second = 0, .hash = kZerosHash},
        Pair{.first = 1, .second = 2, .hash = 0xd04ba4a2b36a25f3},
        Pair{.first = 2, .second = 1, .hash = 0x7018eb47a52c2595},
        Pair{.first = 1, .second = 1, .hash = 0x95041e213fd80dfa},
        Pair{.first = 0, .second = kLargest, .hash = 0xe4d971771b652c20},
        Pair{.first = kLargest, .second = 0, .hash = 0xa577782bc52a9f5a},
        Pair{.first = kLargest, .second = kLargest, .hash = 0x66d390c2fdd6265b},
    };

    constexpr std::array kIds = {Id{1}, Id{2}};
    constexpr std::uint64_t kIdsHash = 0x427f53594ecf1b1b;   // of 1, 2, then their number, computed without NVLib

}

// ── Compile time: everything is constexpr, as far as std::hash is ───────────────────────────────

static_assert(Hash::mix(0) == 0);
static_assert(Hash::mix(kIncrement) == kSplitMix64.front());
static_assert(std::ranges::all_of(kPairs, [](const Pair& pair) { return Hash::hashCombine(pair.first, pair.second) == pair.hash; }));
static_assert(Hash::hashValues(Id{1}, Id{2}) == Hash::hashCombine(1, 2));
static_assert(Hash::hashRange(kIds) == kIdsHash);

static_assert(Hash::Hashable<int> && Hash::Hashable<double> && Hash::Hashable<std::byte> && Hash::Hashable<std::string> && Hash::Hashable<Font>);
static_assert(Hash::Hashable<std::optional<int>> && Hash::Hashable<std::unique_ptr<int>>);
static_assert(!Hash::Hashable<Unhashable> && !Hash::Hashable<std::vector<int>>);
static_assert(!Hash::Hashable<std::remove_cvref_t<decltype("abc")>>);   // hashValues("abc") does not compile, rather than hash an address

static_assert(!std::invocable<decltype([](auto... values) -> decltype(Hash::hashValues(values...)) { return {}; })>);
static_assert(!std::invocable<decltype([](auto range) -> decltype(Hash::hashRange(range)) { return {}; }), std::vector<Unhashable>>);

// ── mix() ───────────────────────────────────────────────────────────────────────────────────────

TEST(HashCombineTests, MixMatchesSplitMix64)
{
    std::uint64_t state = 0;
    for (const std::uint64_t output : kSplitMix64) {
        state += kIncrement;
        EXPECT_EQ(Hash::mix(state), output);
    }
}

TEST(HashCombineTests, MixChangesHalfOfTheBitsForOneBit)
{
    constexpr std::uint64_t kInputs = 1000;
    constexpr int kLeastBits = 20;
    constexpr int kMostBits = 44;

    for (int bit = 0; bit < std::numeric_limits<std::uint64_t>::digits; ++bit) {
        std::uint64_t changed = 0;
        for (std::uint64_t input = 0; input < kInputs; ++input)
            changed += static_cast<std::uint64_t>(std::popcount(Hash::mix(input) ^ Hash::mix(input ^ (std::uint64_t{1} << bit))));
        EXPECT_GE(changed, kLeastBits * kInputs) << "bit " << bit;
        EXPECT_LE(changed, kMostBits * kInputs) << "bit " << bit;
    }
}

// ── hashCombine() ───────────────────────────────────────────────────────────────────────────────

TEST(HashCombineTests, CombinesTwoHashesInOrder)
{
    for (const Pair& pair : kPairs)
        EXPECT_EQ(Hash::hashCombine(pair.first, pair.second), pair.hash) << pair.first << ", " << pair.second;
    EXPECT_NE(Hash::hashCombine(1, 2), Hash::hashCombine(2, 1));
    EXPECT_NE(Hash::hashCombine(0, 0), 0U);
}

TEST(HashCombineTests, GivesAnotherHashForEachPairOfEqualValues)
{
    constexpr std::uint64_t kValues = 1000;

    std::set<std::uint64_t> hashes;
    for (std::uint64_t value = 0; value < kValues; ++value)
        hashes.insert(Hash::hashCombine(value, value));
    EXPECT_EQ(hashes.size(), kValues);
}

TEST(HashCombineTests, SpreadsTheTilesOfAGrid)
{
    constexpr std::uint64_t kSide = 256;
    constexpr std::size_t kTiles = kSide * kSide;
    constexpr std::size_t kMostInABucket = 11;   // a random hash gives about 8

    std::set<std::uint64_t> hashes;
    std::vector<std::size_t> buckets(kTiles);
    for (std::uint64_t x = 0; x < kSide; ++x) {
        for (std::uint64_t y = 0; y < kSide; ++y) {
            const std::uint64_t hash = Hash::hashCombine(x, y);
            hashes.insert(hash);
            ++buckets[hash % kTiles];
        }
    }
    EXPECT_EQ(hashes.size(), kTiles);
    EXPECT_LE(std::ranges::max(buckets), kMostInABucket);
}

// ── hashValues() ────────────────────────────────────────────────────────────────────────────────

TEST(HashCombineTests, HashesValuesFromTheLeft)
{
    EXPECT_EQ(Hash::hashValues(Id{1}), Hash::mix(1));
    EXPECT_EQ(Hash::hashValues(Id{1}, Id{2}), Hash::hashCombine(1, 2));
    EXPECT_EQ(Hash::hashValues(Id{1}, Id{2}, Id{3}), Hash::hashCombine(Hash::hashCombine(1, 2), 3));
    EXPECT_NE(Hash::hashValues(Id{1}, Id{2}, Id{3}), Hash::hashValues(Id{3}, Id{2}, Id{1}));
}

TEST(HashCombineTests, HashesValuesOfSeveralTypesThroughStdHash)
{
    const std::string name = "Inter";
    constexpr int kSize = 12;

    EXPECT_EQ(Hash::hashValues(name, kSize), Hash::hashCombine(std::hash<std::string>{}(name), std::hash<int>{}(kSize)));
    EXPECT_EQ(Hash::hashValues(name, kSize), Hash::hashValues(std::string_view(name), kSize));   // the same std::hash, by the standard
    EXPECT_NE(Hash::hashValues(name, kSize), Hash::hashValues(name, kSize + 1));
}

TEST(HashCombineTests, GivesTheSameHashForEqualValues)
{
    EXPECT_EQ(Hash::hashValues(0.0, 1), Hash::hashValues(-0.0, 1));   // 0.0 == -0.0
    EXPECT_EQ(Hash::hashValues(std::optional(1)), Hash::hashValues(std::optional(1)));
}

TEST(HashCombineTests, MakesTheKeyOfAnUnorderedMap)
{
    constexpr int kSizes = 100;

    std::unordered_map<Font, int> widths;
    for (int size = 0; size < kSizes; ++size) {
        widths[{.name = "Inter", .size = size}] = size;
        widths[{.name = "Mono", .size = size}] = -size;
    }
    EXPECT_EQ(widths.size(), 2U * kSizes);
    for (int size = 0; size < kSizes; ++size) {
        EXPECT_EQ((widths[{.name = "Inter", .size = size}]), size);
        EXPECT_EQ((widths[{.name = "Mono", .size = size}]), -size);
    }
    EXPECT_FALSE(widths.contains({.name = "Inter", .size = kSizes}));
}

// ── hashRange() ─────────────────────────────────────────────────────────────────────────────────

TEST(HashCombineTests, HashesTheElementsThenTheirNumber)
{
    EXPECT_EQ(Hash::hashRange(kIds), kIdsHash);
    EXPECT_EQ(Hash::hashRange(std::vector{Id{2}, Id{1}}), Hash::hashCombine(Hash::hashCombine(Hash::hashCombine(0, 2), 1), 2));
    EXPECT_NE(Hash::hashRange(std::vector{Id{2}, Id{1}}), kIdsHash);
}

TEST(HashCombineTests, HashesAnEmptyRange)
{
    EXPECT_EQ(Hash::hashRange(std::vector<int>()), kZerosHash);
    EXPECT_EQ(Hash::hashRange(std::string_view()), kZerosHash);
    EXPECT_NE(Hash::hashRange(std::vector{0}), kZerosHash);
    EXPECT_NE(Hash::hashRange(std::vector{0, 0}), Hash::hashRange(std::vector{0}));
}

TEST(HashCombineTests, CountsWhereARangeEnds)
{
    const auto hashOfTwo = [](const std::vector<int>& first, const std::vector<int>& second) {
        return Hash::hashCombine(Hash::hashRange(first), Hash::hashRange(second));
    };
    EXPECT_NE(hashOfTwo({1}, {2}), hashOfTwo({1, 2}, {}));
    EXPECT_NE(hashOfTwo({1}, {2}), hashOfTwo({}, {1, 2}));
}

TEST(HashCombineTests, GivesTheSameHashForAnyRangeOfTheSameElements)
{
    const std::vector<int> vector = {1, 2, 3};
    const std::size_t expected = Hash::hashRange(vector);
    EXPECT_EQ(Hash::hashRange(std::list{1, 2, 3}), expected);
    EXPECT_EQ(Hash::hashRange(std::array{1, 2, 3}), expected);
    EXPECT_EQ(Hash::hashRange(std::views::iota(1, 4)), expected);
    EXPECT_EQ(Hash::hashRange(vector | std::views::take(2)), Hash::hashRange(std::vector{1, 2}));

    auto odd = vector | std::views::filter([](int value) { return value % 2 != 0; });   // can be iterated only when not const
    EXPECT_EQ(Hash::hashRange(odd), Hash::hashRange(std::vector{1, 3}));

    std::istringstream numbers("1 2 3");   // can be read only once
    EXPECT_EQ(Hash::hashRange(std::views::istream<int>(numbers)), expected);
}

TEST(HashCombineTests, HashesTheBitsOfAVectorOfBool)
{
    EXPECT_EQ(Hash::hashRange(std::vector<bool>{true, false}), Hash::hashRange(std::array{true, false}));
    EXPECT_NE(Hash::hashRange(std::vector<bool>{true, false}), Hash::hashRange(std::vector<bool>{false, true}));
}
