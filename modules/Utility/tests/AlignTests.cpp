#include <NVLib/Utility/Align.hpp>

#include <gtest/gtest.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace Utility = NVLib::Utility;

namespace {

    // The death tests need assert(): without it, a wrong alignment gives a wrong result, and alignUp() wraps around.
#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif

    constexpr unsigned kEight = 8;
    constexpr std::size_t kCacheLine = 64;

    template <typename T>
    concept Alignable = requires(T value) { Utility::alignUp(value, 1); } || requires(T value) { Utility::alignDown(value, 1); } ||
                        requires(T value) { Utility::paddingTo(value, 1); } || requires(T value) { Utility::isAligned(value, 1); };

    template <typename T>
    class UtilityAlignTests : public testing::Test {};

    using Integers = testing::Types<std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t>;
    TYPED_TEST_SUITE(UtilityAlignTests, Integers);

}

// ── Compile time: everything is constexpr, and the alignment takes the type of the value ────────

// NOLINTBEGIN(readability-magic-numbers): the values of the issue, written as they read
static_assert(Utility::alignUp(13U, 8) == 16 && Utility::alignUp(16U, 8) == 16 && Utility::alignUp(0U, 8) == 0);
static_assert(Utility::alignDown(13U, 8) == 8 && Utility::alignDown(16U, 8) == 16 && Utility::alignDown(7U, 8) == 0);
static_assert(Utility::paddingTo(13U, 8) == 3 && Utility::paddingTo(16U, 8) == 0 && Utility::paddingTo(0U, 8) == 0);
static_assert(Utility::isAligned(16U, 8) && !Utility::isAligned(13U, 8) && Utility::isAligned(0U, 8));
// NOLINTEND(readability-magic-numbers)

static_assert(std::same_as<decltype(Utility::alignUp(std::uint8_t{1}, 4)), std::uint8_t>);
static_assert(std::same_as<decltype(Utility::alignDown(std::uint64_t{1}, kEight)), std::uint64_t>);
static_assert(std::same_as<decltype(Utility::paddingTo(std::uint16_t{1}, 2)), std::uint16_t>);

static_assert(Alignable<std::uint8_t> && Alignable<unsigned> && Alignable<std::size_t>);
static_assert(!Alignable<int> && !Alignable<bool> && !Alignable<double>);

// ── alignUp(), alignDown(), paddingTo() and isAligned() ─────────────────────────────────────────

TEST(UtilityAlignTests, AgreesWithTheDivisionForEveryValueAndAlignment)
{
    constexpr unsigned kLastValue = 1024;
    constexpr unsigned kLastAlignment = 256;

    for (unsigned alignment = 1; alignment <= kLastAlignment; alignment *= 2) {
        for (unsigned value = 0; value <= kLastValue; ++value) {
            const unsigned up = Utility::alignUp(value, alignment);
            ASSERT_EQ(up, (value + alignment - 1) / alignment * alignment) << value << " to " << alignment;
            ASSERT_EQ(up, value + Utility::paddingTo(value, alignment)) << value << " to " << alignment;
            ASSERT_EQ(Utility::alignDown(value, alignment), value / alignment * alignment) << value << " to " << alignment;
            ASSERT_EQ(Utility::isAligned(value, alignment), value % alignment == 0) << value << " to " << alignment;
        }
    }
}

TEST(UtilityAlignTests, KeepsTheHighBitsOfAnOffsetAbove4GiB)
{
    constexpr std::uint64_t kOffset = 0x1'2345'6789;

    EXPECT_EQ(Utility::alignUp(kOffset, kEight), 0x1'2345'6790U);
    EXPECT_EQ(Utility::alignDown(kOffset, kEight), 0x1'2345'6788U);
    EXPECT_EQ(Utility::paddingTo(kOffset, kEight), 7U);
    EXPECT_FALSE(Utility::isAligned(kOffset, kEight));
}

TYPED_TEST(UtilityAlignTests, AlignsUpToTheLargestValue)
{
    constexpr TypeParam kMax = std::numeric_limits<TypeParam>::max();
    constexpr TypeParam kLargestAligned = kMax - (kEight - 1);   // the largest multiple of 8

    EXPECT_EQ(Utility::alignUp(static_cast<TypeParam>(kLargestAligned - kEight + 1), kEight), kLargestAligned);
    EXPECT_EQ(Utility::alignUp(kLargestAligned, kEight), kLargestAligned);
    EXPECT_EQ(Utility::alignDown(kMax, kEight), kLargestAligned);
    EXPECT_EQ(Utility::paddingTo(kMax, kEight), 1U);   // above kMax - kMax, so alignUp(kMax, 8) would not fit

    EXPECT_EQ(Utility::alignUp(kMax, 1), kMax);
    EXPECT_EQ(Utility::alignDown(kMax, 1), kMax);
    EXPECT_EQ(Utility::paddingTo(kMax, 1), 0U);
    EXPECT_TRUE(Utility::isAligned(kMax, 1));
}

TYPED_TEST(UtilityAlignTests, AlignsToTheHighestBit)
{
    constexpr TypeParam kMax = std::numeric_limits<TypeParam>::max();
    constexpr auto kHighest = static_cast<TypeParam>(kMax - (kMax >> 1U));

    EXPECT_EQ(Utility::alignUp(TypeParam{1}, kHighest), kHighest);
    EXPECT_EQ(Utility::alignUp(TypeParam{0}, kHighest), 0U);
    EXPECT_EQ(Utility::alignDown(kMax, kHighest), kHighest);
    EXPECT_EQ(Utility::paddingTo(TypeParam{1}, kHighest), static_cast<TypeParam>(kHighest - 1));
    EXPECT_TRUE(Utility::isAligned(kHighest, kHighest));
    EXPECT_FALSE(Utility::isAligned(kMax, kHighest));
}

TEST(UtilityAlignTests, TellsWhetherAPointerIsAligned)
{
    alignas(kCacheLine) std::array<std::byte, 2 * kCacheLine> buffer{};

    for (std::size_t alignment = 1; alignment <= kCacheLine; alignment *= 2)
        EXPECT_TRUE(Utility::isAligned(buffer.data(), alignment)) << alignment;
    EXPECT_FALSE(Utility::isAligned(&buffer.at(1), kCacheLine));
    EXPECT_FALSE(Utility::isAligned(&buffer.at(1), 2));
    EXPECT_TRUE(Utility::isAligned(&buffer.at(1), 1));
    EXPECT_TRUE(Utility::isAligned(&buffer.at(kCacheLine), kCacheLine));
}

TEST(UtilityAlignTests, AWrongAlignmentOrAnOverflowIsAnAssert)
{
    constexpr unsigned kNotAPowerOfTwo = 24;

    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(static_cast<void>(Utility::alignUp(13U, 0)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(Utility::alignUp(13U, 3)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(Utility::alignDown(13U, kNotAPowerOfTwo)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(Utility::paddingTo(13U, 0)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(Utility::isAligned(13U, 3)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(Utility::isAligned(&kEight, 0)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(Utility::alignUp(std::numeric_limits<unsigned>::max(), kEight)), "beyond the largest value");
    EXPECT_DEATH(static_cast<void>(Utility::alignUp(std::uint8_t{249}, 8)), "beyond the largest value");
}
