#include <NVLib/Uuid/V7.hpp>

#include <NVLib/Uuid/Type.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <type_traits>
#include <unordered_set>
#include <vector>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;
using std::chrono::milliseconds;

namespace {

#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif

    constexpr Uuid::Timestamp kEpoch{milliseconds{0}};
    constexpr Uuid::Timestamp kLastDate{milliseconds{(std::int64_t{1} << 48) - 1}};
    constexpr Uuid::Timestamp kDate{milliseconds{1'645'557'742'000}};   // the one of RFC 9562, appendix A.6
    constexpr milliseconds kTick{1};

    constexpr unsigned kLastCounter = 4095;
    constexpr unsigned kFirstCounters = 2048;   // the counter of a new millisecond is below

    /// The 12 bits after the version: the counter of V7Generator.
    unsigned counter(const Uuid::Uuid& id)
    {
        constexpr std::size_t kHighByte = 6;
        constexpr std::byte kHighBits{0x0F};
        return (std::to_integer<unsigned>(id.bytes()[kHighByte] & kHighBits) << CHAR_BIT) | std::to_integer<unsigned>(id.bytes()[kHighByte + 1]);
    }

    /// The two high bits of byte 8: 0b10 for an identifier of the RFC.
    unsigned variant(const Uuid::Uuid& id)
    {
        constexpr std::size_t kVariantByte = 8;
        constexpr unsigned kVariantShift = 6;
        return std::to_integer<unsigned>(id.bytes()[kVariantByte] >> kVariantShift);
    }

    /// The number of bits, from the byte `first`, that are not the same in all of `ids`.
    std::size_t changingBits(const std::vector<Uuid::Uuid>& ids, std::size_t first)
    {
        constexpr std::byte kHighBit{0x80};

        std::size_t count = 0;
        for (std::size_t bit = first * CHAR_BIT; bit < Uuid::Uuid::kSize * CHAR_BIT; ++bit) {
            const auto isSet = [bit](const Uuid::Uuid& id) { return (id.bytes()[bit / CHAR_BIT] & (kHighBit >> (bit % CHAR_BIT))) != std::byte{0}; };
            count += std::ranges::any_of(ids, isSet) && !std::ranges::all_of(ids, isSet) ? 1U : 0U;
        }
        return count;
    }

    /// `count` results of `generate`.
    template <typename Generate>
    std::vector<Uuid::Uuid> collect(std::size_t count, Generate generate)
    {
        std::vector<Uuid::Uuid> ids;
        ids.reserve(count);
        std::ranges::generate_n(std::back_inserter(ids), static_cast<std::ptrdiff_t>(count), generate);
        return ids;
    }

    /// Whether each of `ids` is greater than the one before.
    bool isStrictlyIncreasing(const std::vector<Uuid::Uuid>& ids)
    {
        return std::ranges::adjacent_find(ids, std::ranges::greater_equal()) == ids.end();
    }

    /// Calls `ids.next(time)` until the counter is full, at most 4,096 times, and returns the last identifier.
    Uuid::Uuid fillCounter(Uuid::V7Generator& ids, Uuid::Timestamp time)
    {
        Uuid::Uuid last = ids.next(time);
        for (unsigned calls = 1; calls <= kLastCounter && counter(last) != kLastCounter; ++calls)
            last = ids.next(time);
        return last;
    }

}

// ── timestamp() ──────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(noexcept(Uuid::timestamp(Uuid::Uuid())));
static_assert(Uuid::timestamp("017f22e2-79b0-7cc3-98c4-dc0c0c07398f"_uuid) == kDate);
static_assert(Uuid::timestamp("00000000-0000-7000-8000-000000000000"_uuid) == kEpoch);
static_assert(Uuid::timestamp("ffffffff-ffff-7fff-bfff-ffffffffffff"_uuid) == kLastDate);
static_assert(!Uuid::timestamp("919108f7-52d1-4320-9bac-f847db4148a8"_uuid).has_value());   // version 4
static_assert(!Uuid::timestamp("c232ab00-9414-11ec-b3c8-9f6bdeced846"_uuid).has_value());   // version 1, another date
static_assert(!Uuid::timestamp(Uuid::Uuid()).has_value());
static_assert(!Uuid::timestamp("ffffffff-ffff-ffff-ffff-ffffffffffff"_uuid).has_value());

TEST(UuidV7Tests, ReadsTheDateOfVersion7Only)
{
    using std::chrono::February;
    using std::chrono::year;
    constexpr auto kDay = std::chrono::sys_days(year{2022} / February / 22);

    EXPECT_EQ(Uuid::timestamp("017f22e2-79b0-7cc3-98c4-dc0c0c07398f"_uuid),
              kDay + std::chrono::hours(19) + std::chrono::minutes(22) + std::chrono::seconds(22));
    EXPECT_FALSE(Uuid::timestamp("017f22e2-79b0-4cc3-98c4-dc0c0c07398f"_uuid).has_value());
}

// ── generateV7() ─────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(UuidV7Tests, WritesTheDateFirst)
{
    EXPECT_EQ(Uuid::toString(Uuid::generateV7(kDate)).substr(0, 15), "017f22e2-79b0-7");

    for (const Uuid::Timestamp time : {kEpoch, kEpoch + kTick, kDate, kLastDate - kTick, kLastDate}) {
        const Uuid::Uuid id = Uuid::generateV7(time);
        EXPECT_EQ(id.version(), 7U) << time.time_since_epoch().count();
        EXPECT_EQ(variant(id), 0b10U) << time.time_since_epoch().count();
        EXPECT_EQ(Uuid::timestamp(id), time) << time.time_since_epoch().count();
    }
}

TEST(UuidV7Tests, FillsThe74OtherBitsAtRandom)
{
    constexpr std::size_t kCount = 1'000;
    const std::vector<Uuid::Uuid> ids = collect(kCount, [] { return Uuid::generateV7(kDate); });

    EXPECT_EQ(changingBits(ids, 0), 74U);
    EXPECT_EQ(std::unordered_set<Uuid::Uuid>(ids.begin(), ids.end()).size(), kCount);
}

TEST(UuidV7Tests, TakesTheDateOfTheSystem)
{
    const auto before = std::chrono::floor<milliseconds>(std::chrono::system_clock::now());
    const auto date = Uuid::timestamp(Uuid::generateV7());
    const auto after = std::chrono::system_clock::now();

    ASSERT_TRUE(date.has_value());
    EXPECT_GE(*date, before);   // NOLINT(bugprone-unchecked-optional-access): checked above
    EXPECT_LE(*date, after);    // NOLINT(bugprone-unchecked-optional-access): checked above
}

TEST(UuidV7Tests, OrdersByDate)
{
    EXPECT_LT(Uuid::generateV7(kEpoch), Uuid::generateV7(kDate));
    EXPECT_LT(Uuid::generateV7(kDate), Uuid::generateV7(kDate + kTick));
    EXPECT_LT(Uuid::generateV7(kDate + kTick), Uuid::generateV7(kLastDate));
}

// ── V7Generator ──────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(std::is_nothrow_default_constructible_v<Uuid::V7Generator>);
static_assert(!std::is_copy_constructible_v<Uuid::V7Generator> && !std::is_copy_assignable_v<Uuid::V7Generator>);
static_assert(!std::is_move_constructible_v<Uuid::V7Generator> && !std::is_move_assignable_v<Uuid::V7Generator>);

TEST(UuidV7Tests, IncreasesStrictlyWithinOneMillisecond)
{
    constexpr std::size_t kCount = 100'000;
    Uuid::V7Generator generator;
    const std::vector<Uuid::Uuid> ids = collect(kCount, [&generator] { return generator.next(kDate); });

    EXPECT_TRUE(isStrictlyIncreasing(ids));
    EXPECT_TRUE(std::ranges::all_of(ids, [](const Uuid::Uuid& id) { return id.version() == 7 && variant(id) == 0b10; }));
    EXPECT_EQ(Uuid::timestamp(ids.front()), kDate);

    // Each millisecond holds between 2,049 and 4,096 identifiers: the last date is that far ahead, no more.
    const auto last = Uuid::timestamp(ids.back());
    EXPECT_GE(last, kDate + milliseconds(kCount / (kLastCounter + 1)));
    EXPECT_LE(last, kDate + milliseconds(kCount / kFirstCounters));
}

TEST(UuidV7Tests, CountsByOneWithinOneMillisecond)
{
    Uuid::V7Generator ids;
    const Uuid::Uuid first = ids.next(kDate);
    const Uuid::Uuid second = ids.next(kDate);

    EXPECT_EQ(counter(second), counter(first) + 1);
    EXPECT_EQ(Uuid::timestamp(second), kDate);
}

TEST(UuidV7Tests, StartsEachMillisecondAtARandomCounterBelow2048)
{
    constexpr int kDates = 200;
    Uuid::V7Generator ids;
    unsigned lowest = kLastCounter;
    unsigned highest = 0;
    for (int tick = 0; tick < kDates; ++tick) {
        const unsigned start = counter(ids.next(kEpoch + milliseconds(tick)));
        lowest = std::min(lowest, start);
        highest = std::max(highest, start);
    }

    EXPECT_LT(highest, kFirstCounters);
    EXPECT_GE(highest, kFirstCounters / 2);   // by chance, once in 2^200
    EXPECT_LT(lowest, kFirstCounters / 2);
}

TEST(UuidV7Tests, StartsEachGeneratorAtARandomCounter)
{
    constexpr std::size_t kCount = 1'000;

    // At the first date of all: the 11 low bits of the counter and the 62 last bits.
    EXPECT_EQ(changingBits(collect(kCount, [] { return Uuid::V7Generator().next(kEpoch); }), 0), 73U);
}

TEST(UuidV7Tests, KeepsThe62LastBitsRandom)
{
    constexpr std::size_t kCount = 1'000;
    constexpr std::size_t kVariantByte = 8;
    Uuid::V7Generator generator;

    EXPECT_EQ(changingBits(collect(kCount, [&generator] { return generator.next(kDate); }), kVariantByte), 62U);
}

TEST(UuidV7Tests, MovesOneMillisecondAheadWhenTheCounterIsFull)
{
    Uuid::V7Generator ids;
    const Uuid::Uuid last = fillCounter(ids, kDate);
    ASSERT_EQ(counter(last), kLastCounter);
    EXPECT_EQ(Uuid::timestamp(last), kDate);

    const Uuid::Uuid ahead = ids.next(kDate);
    EXPECT_GT(ahead, last);
    EXPECT_EQ(Uuid::timestamp(ahead), kDate + kTick);
    EXPECT_LT(counter(ahead), kFirstCounters);

    // The clock reaches the date of the generator, then passes it.
    const Uuid::Uuid reached = ids.next(kDate + kTick);
    EXPECT_EQ(Uuid::timestamp(reached), kDate + kTick);
    EXPECT_EQ(counter(reached), counter(ahead) + 1);
    EXPECT_EQ(Uuid::timestamp(ids.next(kDate + (2 * kTick))), kDate + (2 * kTick));
}

TEST(UuidV7Tests, FollowsTheClockWhenTheCounterIsFull)
{
    Uuid::V7Generator ids;
    static_cast<void>(fillCounter(ids, kDate));

    EXPECT_EQ(Uuid::timestamp(ids.next(kLastDate)), kLastDate);
}

TEST(UuidV7Tests, KeepsItsDateWhenTheClockGoesBack)
{
    Uuid::V7Generator ids;
    const Uuid::Uuid first = ids.next(kDate + kTick);
    const Uuid::Uuid back = ids.next(kDate);
    const Uuid::Uuid farBack = ids.next(kEpoch);

    EXPECT_LT(first, back);
    EXPECT_LT(back, farBack);
    EXPECT_EQ(Uuid::timestamp(farBack), kDate + kTick);
    EXPECT_EQ(counter(farBack), counter(first) + 2);
}

TEST(UuidV7Tests, AcceptsTheFirstAndTheLastDate)
{
    Uuid::V7Generator ids;

    EXPECT_EQ(Uuid::timestamp(ids.next(kEpoch)), kEpoch);
    EXPECT_EQ(Uuid::timestamp(ids.next(kLastDate)), kLastDate);
    EXPECT_EQ(Uuid::timestamp(ids.next(kLastDate)), kLastDate);
}

TEST(UuidV7Tests, IncreasesStrictlyWithTheClockOfTheSystem)
{
    constexpr std::size_t kCount = 5'000;
    const auto before = std::chrono::floor<milliseconds>(std::chrono::system_clock::now());
    Uuid::V7Generator generator;
    const std::vector<Uuid::Uuid> ids = collect(kCount, [&generator] { return generator.next(); });

    EXPECT_TRUE(isStrictlyIncreasing(ids));
    EXPECT_GE(Uuid::timestamp(ids.front()), before);
}

// ── The dates that do not fit in 48 bits ─────────────────────────────────────────────────────────────────────────────

TEST(UuidV7Tests, ADateBefore1970OrBeyond48BitsIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    Uuid::V7Generator ids;

    for (const Uuid::Timestamp time : {kEpoch - kTick, kLastDate + kTick}) {
        EXPECT_DEATH(static_cast<void>(Uuid::generateV7(time)), "before 1970 or beyond 48 bits");
        EXPECT_DEATH(static_cast<void>(ids.next(time)), "before 1970 or beyond 48 bits");
    }
    static_cast<void>(fillCounter(ids, kLastDate));
    EXPECT_DEATH(static_cast<void>(ids.next(kLastDate)), "before 1970 or beyond 48 bits");   // no millisecond ahead
}

TEST(UuidV7Tests, WithoutAssertsADateKeepsItsLow48Bits)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() stops this date in this build";
    Uuid::V7Generator ids;

    EXPECT_EQ(Uuid::timestamp(Uuid::generateV7(kLastDate + (2 * kTick))), kEpoch + kTick);
    EXPECT_EQ(Uuid::timestamp(ids.next(Uuid::Timestamp::max())), kLastDate);
}
