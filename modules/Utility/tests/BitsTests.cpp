#include <NVLib/Utility/Bits.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstdint>
#include <iterator>
#include <limits>
#include <ranges>
#include <vector>

namespace Utility = NVLib::Utility;

namespace {

    // The death tests need assert(): without it, the call they make is undefined behaviour (a shift by too many bits).
#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif

    /// The first 32 bits of an IPv4 header: version 4, 5 words of header, 60 bytes in all.
    constexpr std::uint32_t kIpv4 = 0x4500003C;
    constexpr Utility::BitRange kVersion{.offset = 28, .count = 4};
    constexpr Utility::BitRange kLength{.offset = 0, .count = 16};

    constexpr std::uint32_t kMask = 0b10110;   // the bits 1, 2 and 4
    constexpr std::uint64_t kLastBit = 1ULL << 63;

    using Indexes = std::vector<unsigned>;

    /// The indexes of the bits set in `value`, through setBits().
    template <typename T>
    Indexes indexesOf(T value)
    {
        return std::ranges::to<std::vector>(Utility::setBits(value));
    }

    template <typename T>
    concept HasBits = requires(T value) { Utility::hasBit(value, 0U); } || requires(T value) { Utility::setBit(value, 0U); } ||
                      requires(T value) { Utility::extractBits(value, {}); } || requires(T value) { Utility::insertBits(value, {}, value); } ||
                      requires { Utility::lowBits<T>(1U); } || requires(T value) { Utility::setBits(value); };

    template <typename T>
    class UtilityBitsTests : public testing::Test {};

    using Integers = testing::Types<std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>;
    TYPED_TEST_SUITE(UtilityBitsTests, Integers);

}

// ── Compile time: everything is constexpr, and a small type stays small ─────────────────────────

static_assert(Utility::extractBits(kIpv4, kVersion) == 4);
static_assert(Utility::insertBits(Utility::insertBits(kIpv4, kVersion, 0U), kVersion, 4U) == kIpv4);
static_assert(Utility::hasBit(kMask, 2) && !Utility::hasBit(kMask, 3));
static_assert(Utility::setBit(Utility::clearBit(kMask, 2), 2) == kMask);
static_assert(Utility::toggleBit(Utility::toggleBit(kMask, 0), 0) == kMask);
static_assert(Utility::lowBits<std::uint32_t>(kLength.count) == std::numeric_limits<std::uint16_t>::max());
static_assert(std::ranges::equal(Utility::setBits(kMask), std::array{1U, 2U, 4U}));

static_assert(std::same_as<decltype(Utility::setBit(std::uint8_t{0}, 0)), std::uint8_t>);
static_assert(std::same_as<decltype(Utility::extractBits(std::uint16_t{0}, {})), std::uint16_t>);

static_assert(HasBits<std::uint8_t> && HasBits<unsigned> && HasBits<std::uint64_t>);
static_assert(!HasBits<int> && !HasBits<bool> && !HasBits<double>);

static_assert(std::ranges::forward_range<decltype(Utility::setBits(1U))> && std::ranges::common_range<decltype(Utility::setBits(1U))>);
static_assert(std::ranges::view<decltype(Utility::setBits(1U))> && std::ranges::borrowed_range<decltype(Utility::setBits(1U))>);
static_assert(std::same_as<std::ranges::range_value_t<decltype(Utility::setBits(std::uint8_t{1}))>, unsigned>);

// ── hasBit(), setBit(), clearBit() and toggleBit() ──────────────────────────────────────────────

TYPED_TEST(UtilityBitsTests, ChangesOneBitUpToTheLast)
{
    constexpr TypeParam kAll = std::numeric_limits<TypeParam>::max();
    constexpr TypeParam kNone = 0;

    for (unsigned index = 0; index < std::numeric_limits<TypeParam>::digits; ++index) {
        const TypeParam bit = Utility::setBit(kNone, index);
        EXPECT_EQ(std::popcount(bit), 1) << "bit " << index;
        EXPECT_EQ(std::countr_zero(bit), static_cast<int>(index));
        EXPECT_TRUE(Utility::hasBit(bit, index));
        EXPECT_FALSE(Utility::hasBit(static_cast<TypeParam>(~bit), index));

        EXPECT_EQ(Utility::clearBit(kAll, index), static_cast<TypeParam>(~bit));
        EXPECT_EQ(Utility::toggleBit(kNone, index), bit);
        EXPECT_EQ(Utility::toggleBit(kAll, index), static_cast<TypeParam>(~bit));

        EXPECT_EQ(Utility::setBit(kAll, index), kAll);   // already set
        EXPECT_EQ(Utility::clearBit(kNone, index), kNone);   // already clear
    }
}

TEST(UtilityBitsTests, AnIndexBeyondTheLastBitIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(static_cast<void>(Utility::hasBit(std::uint8_t{1}, 8)), "beyond the last bit");
    EXPECT_DEATH(static_cast<void>(Utility::setBit(1U, 32)), "beyond the last bit");
    EXPECT_DEATH(static_cast<void>(Utility::clearBit(1U, 32)), "beyond the last bit");
    EXPECT_DEATH(static_cast<void>(Utility::toggleBit(std::uint64_t{1}, 64)), "beyond the last bit");
}

// ── lowBits() ───────────────────────────────────────────────────────────────────────────────────

TYPED_TEST(UtilityBitsTests, GivesFromNoneToEveryLowBit)
{
    constexpr unsigned kDigits = std::numeric_limits<TypeParam>::digits;

    EXPECT_EQ(Utility::lowBits<TypeParam>(0), 0U);
    EXPECT_EQ(Utility::lowBits<TypeParam>(1), 1U);
    EXPECT_EQ(Utility::lowBits<TypeParam>(kDigits), std::numeric_limits<TypeParam>::max());
    for (unsigned count = 0; count <= kDigits; ++count)
        EXPECT_EQ(std::countr_one(Utility::lowBits<TypeParam>(count)), static_cast<int>(count));
    for (unsigned count = 0; count <= kDigits; ++count)
        EXPECT_EQ(std::popcount(Utility::lowBits<TypeParam>(count)), static_cast<int>(count));
}

TEST(UtilityBitsTests, GivesTheLowBitsOf64)
{
    EXPECT_EQ(Utility::lowBits<std::uint64_t>(63), kLastBit - 1);
    EXPECT_EQ(Utility::lowBits<std::uint64_t>(64), std::numeric_limits<std::uint64_t>::max());
}

// ── extractBits() and insertBits() ──────────────────────────────────────────────────────────────

TEST(UtilityBitsTests, ReadsAndWritesTheFieldsOfAHeader)
{
    EXPECT_EQ(Utility::extractBits(kIpv4, kVersion), 4U);
    EXPECT_EQ(Utility::extractBits(kIpv4, kLength), 60U);
    EXPECT_EQ(Utility::insertBits(kIpv4, kVersion, 6U), 0x6500003CU);
    EXPECT_EQ(Utility::insertBits(kIpv4, kLength, 0xFFFFU), 0x4500FFFFU);
}

TEST(UtilityBitsTests, GivesBackEveryFieldOf8Bits)
{
    constexpr unsigned kDigits = 8;
    constexpr std::array<std::uint8_t, 3> kValues = {0x00, 0xA5, 0xFF};

    for (unsigned offset = 0; offset <= kDigits; ++offset) {
        for (unsigned count = 0; count <= kDigits - offset; ++count) {
            const Utility::BitRange range{.offset = offset, .count = count};
            const unsigned mask = ((1U << count) - 1) << offset;
            for (const std::uint8_t value : kValues) {
                for (unsigned field = 0; field < 1U << count; ++field) {
                    const std::uint8_t result = Utility::insertBits(value, range, static_cast<std::uint8_t>(field));
                    ASSERT_EQ(Utility::extractBits(result, range), field) << count << " bits from " << offset;
                    ASSERT_EQ(result & ~mask, value & ~mask) << count << " bits from " << offset;   // the other bits
                }
            }
        }
    }
}

TYPED_TEST(UtilityBitsTests, ReadsAndWritesTheWholeIntegerAndItsEnd)
{
    constexpr unsigned kDigits = std::numeric_limits<TypeParam>::digits;
    constexpr TypeParam kAll = std::numeric_limits<TypeParam>::max();
    constexpr Utility::BitRange kWhole{.offset = 0, .count = kDigits};
    constexpr Utility::BitRange kLast{.offset = kDigits - 1, .count = 1};
    constexpr Utility::BitRange kEmptyAtTheEnd{.offset = kDigits, .count = 0};

    EXPECT_EQ(Utility::extractBits(kAll, kWhole), kAll);
    EXPECT_EQ(Utility::insertBits(TypeParam{0}, kWhole, kAll), kAll);
    EXPECT_EQ(Utility::extractBits(kAll, kLast), 1U);
    EXPECT_EQ(Utility::insertBits(TypeParam{0}, kLast, TypeParam{1}), static_cast<TypeParam>(~(kAll >> 1U)));
    EXPECT_EQ(Utility::extractBits(kAll, kEmptyAtTheEnd), 0U);
    EXPECT_EQ(Utility::insertBits(kAll, kEmptyAtTheEnd, TypeParam{0}), kAll);
}

TEST(UtilityBitsTests, ARangePastTheEndOrAFieldTooLargeIsAnAssert)
{
    constexpr unsigned kHuge = std::numeric_limits<unsigned>::max();

    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(static_cast<void>(Utility::lowBits<std::uint8_t>(9)), "more bits than the integer has");
    EXPECT_DEATH(static_cast<void>(Utility::extractBits(kIpv4, {.offset = 28, .count = 5})), "past the end");
    EXPECT_DEATH(static_cast<void>(Utility::extractBits(kIpv4, {.offset = 33, .count = 0})), "past the end");
    EXPECT_DEATH(static_cast<void>(Utility::extractBits(kIpv4, {.offset = kHuge, .count = 2})), "past the end");   // offset + count is 1
    EXPECT_DEATH(static_cast<void>(Utility::insertBits(kIpv4, {.offset = 28, .count = 5}, 1U)), "past the end");
    EXPECT_DEATH(static_cast<void>(Utility::insertBits(kIpv4, kVersion, 16U)), "does not fit");
    EXPECT_DEATH(static_cast<void>(Utility::insertBits(kIpv4, {.offset = 0, .count = 0}, 1U)), "does not fit");
}

// ── setBits() ───────────────────────────────────────────────────────────────────────────────────

TEST(UtilityBitsTests, GivesTheIndexesOfTheBitsSet)
{
    EXPECT_EQ(indexesOf(0U), Indexes());
    EXPECT_EQ(indexesOf(1U), Indexes{0});
    EXPECT_EQ(indexesOf(0b1010U), (Indexes{1, 3}));
    EXPECT_EQ(indexesOf(kLastBit), Indexes{63});
    EXPECT_EQ(indexesOf(kLastBit | 1), (Indexes{0, 63}));
    EXPECT_TRUE(Utility::setBits(0U).empty());
    EXPECT_EQ(Utility::setBits(0b1010U).front(), 1U);
}

TYPED_TEST(UtilityBitsTests, GivesTheIndexOfEveryBit)
{
    constexpr unsigned kDigits = std::numeric_limits<TypeParam>::digits;
    EXPECT_TRUE(std::ranges::equal(Utility::setBits(std::numeric_limits<TypeParam>::max()), std::views::iota(0U, kDigits)));
}

TEST(UtilityBitsTests, WorksWithRangesAndAlgorithms)
{
    const auto bits = Utility::setBits(kMask);
    EXPECT_EQ(std::ranges::distance(bits), std::popcount(kMask));
    EXPECT_EQ(Indexes(bits.begin(), bits.end()), (Indexes{1, 2, 4}));   // read a second time

    auto doubled = Utility::setBits(kMask) | std::views::transform([](unsigned index) { return 2 * index; });
    EXPECT_TRUE(std::ranges::equal(doubled, std::array{2U, 4U, 8U}));

    auto next = bits.begin();
    EXPECT_EQ(*next++, 1U);
    EXPECT_EQ(*next, 2U);
}
