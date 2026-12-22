#include <NVLib/Uuid/V4.hpp>

#include <NVLib/Uuid/Type.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <climits>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <random>
#include <thread>
#include <unordered_set>
#include <vector>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;

namespace {

    constexpr std::size_t kCount = 10'000;
    constexpr unsigned kSeed = 42;

    /// The words made of the bytes 0, 1, 2…, the high one first: the first word of 32 bits is 0x00010203.
    template <std::unsigned_integral Word>
    class CountingWords final {
    public:
        using result_type = Word;

        static constexpr Word min() { return 0; }
        static constexpr Word max() { return std::numeric_limits<Word>::max(); }

        constexpr Word operator()()
        {
            Word word = 0;
            for (std::size_t index = 0; index < sizeof(Word); ++index)
                word = static_cast<Word>((word << CHAR_BIT) | _next++);
            return word;
        }

        /// The number of bytes given so far.
        [[nodiscard]] constexpr unsigned given() const { return _next; }

    private:
        unsigned _next = 0;
    };

    /// The same word at each call.
    template <std::uint64_t Value>
    struct ConstantWords final {
        using result_type = std::uint64_t;

        static constexpr std::uint64_t min() { return 0; }
        static constexpr std::uint64_t max() { return std::numeric_limits<std::uint64_t>::max(); }

        constexpr std::uint64_t operator()() const { return Value; }
    };

    /// A generator of 32 bits that never gives 0: its results are 1 to 2^32 - 1.
    // NOLINTNEXTLINE(readability-magic-numbers): the multiplier and the modulus of the generator
    using NeverZero = std::linear_congruential_engine<std::uint64_t, 69'069, 0, std::uint64_t{1} << 32>;

    /// The identifier of a new `Generator`.
    template <typename Generator>
    constexpr Uuid::Uuid firstOf()
    {
        Generator generator;
        return Uuid::generateV4(generator);
    }

    /// The number of bytes that one identifier takes from a `CountingWords<Word>`.
    template <typename Word>
    constexpr unsigned bytesTaken()
    {
        CountingWords<Word> generator;
        static_cast<void>(Uuid::generateV4(generator));
        return generator.given();
    }

    /// kCount identifiers, from the system and from a generator: what is true of the ones is true of the others.
    std::array<std::vector<Uuid::Uuid>, 2> idsOfBothSources()
    {
        std::array<std::vector<Uuid::Uuid>, 2> ids;
        auto& [system, seeded] = ids;
        std::mt19937_64 generator(kSeed);
        std::ranges::generate_n(std::back_inserter(system), kCount, [] { return Uuid::generateV4(); });
        std::ranges::generate_n(std::back_inserter(seeded), kCount, [&generator] { return Uuid::generateV4(generator); });
        return ids;
    }

    /// The two high bits of byte 8: 0b10 for an identifier of the RFC.
    unsigned variant(const Uuid::Uuid& id)
    {
        constexpr std::size_t kVariantByte = 8;
        constexpr unsigned kVariantShift = 6;
        return std::to_integer<unsigned>(id.bytes()[kVariantByte] >> kVariantShift);
    }

    template <typename G>
    concept Generates = requires(G& generator) { Uuid::generateV4(generator); };

}

// ── RandomWords ──────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Uuid::RandomWords<std::mt19937> && Uuid::RandomWords<std::mt19937_64> && Uuid::RandomWords<std::random_device>);
static_assert(Uuid::RandomWords<CountingWords<std::uint32_t>> && Uuid::RandomWords<CountingWords<std::uint64_t>>);
static_assert(!Uuid::RandomWords<std::minstd_rand> && !Uuid::RandomWords<std::ranlux24> && !Uuid::RandomWords<std::ranlux48>);
static_assert(!Uuid::RandomWords<CountingWords<std::uint8_t>> && !Uuid::RandomWords<CountingWords<std::uint16_t>>);
static_assert(NeverZero::max() == std::mt19937::max() && !Uuid::RandomWords<NeverZero>);
static_assert(!Uuid::RandomWords<const std::mt19937> && !Uuid::RandomWords<int>);
static_assert(Generates<std::mt19937> && Generates<std::mt19937_64> && !Generates<std::minstd_rand> && !Generates<std::ranlux48>);

// ── generateV4() ─────────────────────────────────────────────────────────────────────────────────────────────────────

// The words in order, the high byte first. The version turns byte 6 from 06 to 46, the variant turns byte 8 from 08 to 88.
static_assert(firstOf<CountingWords<std::uint32_t>>() == "00010203-0405-4607-8809-0a0b0c0d0e0f"_uuid);
static_assert(firstOf<CountingWords<std::uint64_t>>() == "00010203-0405-4607-8809-0a0b0c0d0e0f"_uuid);
static_assert(bytesTaken<std::uint32_t>() == Uuid::Uuid::kSize && bytesTaken<std::uint64_t>() == Uuid::Uuid::kSize);

// Only the 6 bits of the version and of the variant are fixed.
static_assert(firstOf<ConstantWords<0>>() == "00000000-0000-4000-8000-000000000000"_uuid);
static_assert(firstOf<ConstantWords<std::numeric_limits<std::uint64_t>::max()>>() == "ffffffff-ffff-4fff-bfff-ffffffffffff"_uuid);

TEST(UuidV4Tests, GivesDistinctIdentifiersOfVersion4)
{
    for (const std::vector<Uuid::Uuid>& ids : idsOfBothSources()) {
        EXPECT_TRUE(std::ranges::all_of(ids, [](const Uuid::Uuid& id) { return id.version() == 4 && variant(id) == 0b10; }));
        EXPECT_EQ(std::unordered_set<Uuid::Uuid>(ids.begin(), ids.end()).size(), kCount);
    }
}

TEST(UuidV4Tests, SetsEachOfThe122RandomBitsHalfOfTheTime)
{
    constexpr std::size_t kBits = Uuid::Uuid::kSize * CHAR_BIT;
    constexpr std::size_t kFewest = kCount * 45 / 100;
    constexpr std::size_t kMost = kCount * 55 / 100;   // 10 standard deviations away: never by chance

    for (const std::vector<Uuid::Uuid>& ids : idsOfBothSources()) {
        std::size_t randomBits = 0;
        for (std::size_t bit = 0; bit < kBits; ++bit) {
            const std::byte mask = std::byte{0x80} >> (bit % CHAR_BIT);
            const auto ones = static_cast<std::size_t>(
                std::ranges::count_if(ids, [bit, mask](const Uuid::Uuid& id) { return (id.bytes()[bit / CHAR_BIT] & mask) != std::byte{0}; }));
            if (ones == 0 || ones == kCount)   // a bit of the version or of the variant
                continue;
            ++randomBits;
            EXPECT_GE(ones, kFewest) << bit;
            EXPECT_LE(ones, kMost) << bit;
        }
        EXPECT_EQ(randomBits, 122U);
    }
}

TEST(UuidV4Tests, RepeatsTheIdentifiersOfASeed)
{
    std::mt19937_64 first(kSeed);
    std::mt19937_64 second(kSeed);

    EXPECT_EQ(Uuid::generateV4(first), "c151df7d-6ee5-42d6-a397-8fb9b92502a8"_uuid);
    EXPECT_EQ(Uuid::generateV4(first), "c08c967f-0e5e-4b0a-a2e2-c43f8a1ad34e"_uuid);
    EXPECT_EQ(Uuid::generateV4(second), "c151df7d-6ee5-42d6-a397-8fb9b92502a8"_uuid);
}

TEST(UuidV4Tests, TakesFourWordsOf32Bits)
{
    std::mt19937 generator(kSeed);

    EXPECT_EQ(Uuid::generateV4(generator), "5fe1dc66-cbea-4db3-b362-035c2ef5950e"_uuid);
    EXPECT_EQ(Uuid::generateV4(generator), "bb63f46a-c799-4447-9941-aebc98cb2c14"_uuid);
}

TEST(UuidV4Tests, GeneratesFromSeveralThreads)
{
    constexpr std::size_t kThreads = 4;
    constexpr std::size_t kPerThread = 500;

    std::array<std::vector<Uuid::Uuid>, kThreads> ids;
    {
        std::vector<std::jthread> threads;
        threads.reserve(kThreads);
        for (std::vector<Uuid::Uuid>& own : ids)
            threads.emplace_back([&own] { std::ranges::generate_n(std::back_inserter(own), kPerThread, [] { return Uuid::generateV4(); }); });
    }

    std::unordered_set<Uuid::Uuid> distinct;
    for (const std::vector<Uuid::Uuid>& own : ids)
        distinct.insert(own.begin(), own.end());
    EXPECT_EQ(distinct.size(), kThreads * kPerThread);
}
