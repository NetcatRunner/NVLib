#include <NVLib/Maths/Checked.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <climits>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <limits>
#include <optional>

namespace Maths = NVLib::Maths;

namespace {

    constexpr int kTwoHundred = 200;
    constexpr int kHundred = 100;
    constexpr int kAnswer = 42;
    constexpr int kOdd = 7;
    constexpr int kInt8Limit = 128;     // one past std::int8_t
    constexpr int kUint8Limit = 256;    // one past std::uint8_t
    constexpr int kLetterA = 'A';
    constexpr int kNarrowRange = 1000;  // narrow() is checked on [-1000, 1000]

    /// The limits of an 8- or 16-bit `T`, computed as `int` values: no conversion from a `signed char`.
    template <typename T>
    constexpr int kLowest = std::is_signed_v<T> ? -(1 << std::numeric_limits<T>::digits) : 0;
    template <typename T>
    constexpr int kHighest = (1 << std::numeric_limits<T>::digits) - 1;

    /// Whether checkedAdd() accepts an `A` and a `B`: two operands of the same Integer type only.
    template <typename A, typename B>
    concept CanAdd = requires(A a, B b) { Maths::checkedAdd(a, b); };

    /// `exact`, a result computed in `int`, as the checked result in `T`: std::nullopt when it is undefined or does not fit.
    template <typename T>
    std::optional<T> fitting(std::optional<int> exact)
    {
        if (!exact || *exact < std::numeric_limits<T>::min() || *exact > std::numeric_limits<T>::max())
            return std::nullopt;
        return static_cast<T>(*exact);
    }

    /// Runs `checked` on every pair of `T` values, against `exact`, the same operation in `int`; stops at the first mismatch.
    template <typename T, typename Checked, typename Exact>
    void expectEveryPairIsChecked(Checked checked, Exact exact)
    {
        for (int a = kLowest<T>; a <= kHighest<T>; ++a)
            for (int b = kLowest<T>; b <= kHighest<T>; ++b)
                ASSERT_EQ(checked(static_cast<T>(a), static_cast<T>(b)), fitting<T>(exact(a, b))) << a << " and " << b;
    }

    /// Runs `saturating` on every pair of `T` values, against `exact` in `int` clamped to the limits of `T`.
    template <typename T, typename Saturating, typename Exact>
    void expectEveryPairSaturates(Saturating saturating, Exact exact)
    {
        for (int a = kLowest<T>; a <= kHighest<T>; ++a)
            for (int b = kLowest<T>; b <= kHighest<T>; ++b)
                ASSERT_EQ(saturating(static_cast<T>(a), static_cast<T>(b)), static_cast<T>(std::clamp(exact(a, b), kLowest<T>, kHighest<T>)))
                    << a << " and " << b;
    }

    // The operations in int, where no 8-bit operand can overflow.
    constexpr auto kAdd = [](int a, int b) { return a + b; };
    constexpr auto kSub = [](int a, int b) { return a - b; };
    constexpr auto kMul = [](int a, int b) { return a * b; };
    constexpr auto kDiv = [](int a, int b) { return b == 0 ? std::nullopt : std::optional<int>(a / b); };

    constexpr auto kCheckedAdd = [](auto a, auto b) { return Maths::checkedAdd(a, b); };
    constexpr auto kCheckedSub = [](auto a, auto b) { return Maths::checkedSub(a, b); };
    constexpr auto kCheckedMul = [](auto a, auto b) { return Maths::checkedMul(a, b); };
    constexpr auto kCheckedDiv = [](auto a, auto b) { return Maths::checkedDiv(a, b); };
    constexpr auto kSaturatingAdd = [](auto a, auto b) { return Maths::saturatingAdd(a, b); };
    constexpr auto kSaturatingSub = [](auto a, auto b) { return Maths::saturatingSub(a, b); };
    constexpr auto kSaturatingMul = [](auto a, auto b) { return Maths::saturatingMul(a, b); };

    /// The limits of a signed type, at compile time: a failure names the check, and its instantiation the type.
    template <std::signed_integral T>
    consteval bool checkSignedLimits()
    {
        constexpr T kMin = std::numeric_limits<T>::min();
        constexpr T kMax = std::numeric_limits<T>::max();

        static_assert(!Maths::checkedAdd(kMax, T{1}) && !Maths::checkedAdd(kMin, T{-1}) && !Maths::checkedAdd(kMax, kMax) && !Maths::checkedAdd(kMin, kMin));
        static_assert(Maths::checkedAdd(kMax, T{0}) == kMax && Maths::checkedAdd(kMin, kMax) == T{-1} && Maths::checkedAdd(kMax, kMin) == T{-1});

        static_assert(!Maths::checkedSub(kMin, T{1}) && !Maths::checkedSub(kMax, T{-1}) && !Maths::checkedSub(T{0}, kMin) && !Maths::checkedSub(kMax, kMin));
        static_assert(Maths::checkedSub(T{-1}, kMin) == kMax && Maths::checkedSub(kMin, kMin) == T{0} && Maths::checkedSub(T{0}, kMax) == -kMax);

        static_assert(!Maths::checkedMul(kMin, T{-1}) && !Maths::checkedMul(T{-1}, kMin) && !Maths::checkedMul(kMax, T{2}) && !Maths::checkedMul(kMin, T{2}));
        static_assert(!Maths::checkedMul(kMax, kMax) && !Maths::checkedMul(kMin, kMin) && !Maths::checkedMul(kMin, kMax) && !Maths::checkedMul(T{-2}, kMax));
        static_assert(Maths::checkedMul(kMax, T{-1}) == -kMax && Maths::checkedMul(kMin, T{1}) == kMin && Maths::checkedMul(T{kMin / 2}, T{2}) == kMin);
        static_assert(Maths::checkedMul(kMin, T{0}) == T{0} && Maths::checkedMul(T{0}, kMin) == T{0} && Maths::checkedMul(T{-1}, kMax) == -kMax);

        static_assert(!Maths::checkedDiv(kMin, T{-1}) && !Maths::checkedDiv(T{1}, T{0}) && !Maths::checkedDiv(kMin, T{0}));
        static_assert(Maths::checkedDiv(kMin, T{1}) == kMin && Maths::checkedDiv(kMax, T{-1}) == -kMax && Maths::checkedDiv(kMin, kMin) == T{1});

        static_assert(Maths::saturatingAdd(kMax, T{1}) == kMax && Maths::saturatingAdd(kMin, T{-1}) == kMin && Maths::saturatingAdd(kMin, kMax) == T{-1});
        static_assert(Maths::saturatingSub(kMin, T{1}) == kMin && Maths::saturatingSub(T{0}, kMin) == kMax && Maths::saturatingSub(kMax, T{-1}) == kMax);
        static_assert(Maths::saturatingMul(kMin, T{-1}) == kMax && Maths::saturatingMul(kMax, T{-2}) == kMin && Maths::saturatingMul(kMin, kMin) == kMax);
        return true;
    }

    /// The limits of an unsigned type, at compile time.
    template <std::unsigned_integral T>
    consteval bool checkUnsignedLimits()
    {
        constexpr T kMax = std::numeric_limits<T>::max();

        static_assert(!Maths::checkedAdd(kMax, T{1}) && !Maths::checkedAdd(T{1}, kMax) && Maths::checkedAdd(kMax, T{0}) == kMax);
        static_assert(!Maths::checkedSub(T{0}, T{1}) && !Maths::checkedSub(T{0}, kMax) && Maths::checkedSub(kMax, kMax) == T{0});
        static_assert(!Maths::checkedMul(kMax, T{2}) && !Maths::checkedMul(kMax, kMax) && Maths::checkedMul(T{kMax / 2}, T{2}) == kMax - 1);
        static_assert(Maths::checkedMul(kMax, T{1}) == kMax && Maths::checkedMul(T{0}, kMax) == T{0});
        static_assert(!Maths::checkedDiv(kMax, T{0}) && Maths::checkedDiv(kMax, kMax) == T{1} && Maths::checkedDiv(kMax, T{2}) == kMax / 2);

        static_assert(Maths::saturatingAdd(kMax, T{1}) == kMax && Maths::saturatingSub(T{0}, T{1}) == T{0} && Maths::saturatingMul(kMax, kMax) == kMax);
        return true;
    }

}

// ── Compile time ────────────────────────────────────────────────────────────────────────────────

static_assert(!Maths::checkedAdd(INT_MAX, 1).has_value());
static_assert(Maths::saturatingAdd<std::uint8_t>(kTwoHundred, kHundred) == UINT8_MAX);
static_assert(!Maths::checkedAdd<std::uint8_t>(kTwoHundred, kHundred) && Maths::saturatingSub<std::int8_t>(-kHundred, kHundred) == INT8_MIN);
static_assert(!Maths::checkedSub(0U, 1U) && !Maths::checkedMul<std::int64_t>(INT64_MIN, -1));
static_assert(Maths::checkedDiv(-kOdd, 2) == -3 && Maths::checkedDiv(kOdd, -2) == -3);   // truncated toward zero, like /

static_assert(checkSignedLimits<std::int32_t>() && checkSignedLimits<std::int64_t>());
static_assert(checkUnsignedLimits<std::uint32_t>() && checkUnsignedLimits<std::uint64_t>());

// narrow(): values, never bits.
static_assert(!Maths::narrow<std::uint8_t>(kUint8Limit) && !Maths::narrow<unsigned>(-1) && !Maths::narrow<std::int8_t>(kInt8Limit));
static_assert(Maths::narrow<int>(unsigned{kAnswer}) == kAnswer && Maths::narrow<std::uint8_t>(kUint8Limit - 1) == UINT8_MAX);
static_assert(Maths::narrow<std::int32_t>(std::int64_t{INT32_MAX}) == INT32_MAX && !Maths::narrow<std::int32_t>(std::int64_t{INT32_MAX} + 1));
static_assert(Maths::narrow<std::int32_t>(std::int64_t{INT32_MIN}) == INT32_MIN && !Maths::narrow<std::int32_t>(std::int64_t{INT32_MIN} - 1));
static_assert(!Maths::narrow<std::uint64_t>(INT64_MIN) && Maths::narrow<std::uint64_t>(INT64_MAX) == std::uint64_t{INT64_MAX});
static_assert(!Maths::narrow<std::int64_t>(UINT64_MAX) && Maths::narrow<std::int64_t>(std::uint64_t{INT64_MAX}) == INT64_MAX);
static_assert(Maths::narrow<char>(kLetterA) == 'A' && !Maths::narrow<char8_t>(-1) && Maths::narrow<int>(u8'A') == kLetterA);
static_assert(Maths::narrow<std::int64_t>(INT64_MIN) == INT64_MIN && Maths::narrow<std::uint64_t>(UINT64_MAX) == UINT64_MAX);

// Two operands of the same Integer type, nothing else.
static_assert(CanAdd<int, int> && CanAdd<std::uint8_t, std::uint8_t> && CanAdd<char, char>);
static_assert(!CanAdd<int, long> && !CanAdd<int, unsigned> && !CanAdd<bool, bool> && !CanAdd<double, double>);

// ── Every pair of 8-bit values, against the same computation in int ─────────────────────────────

TEST(MathsCheckedTests, CheckedMatchesIntOnEveryInt8Pair)
{
    expectEveryPairIsChecked<std::int8_t>(kCheckedAdd, kAdd);
    expectEveryPairIsChecked<std::int8_t>(kCheckedSub, kSub);
    expectEveryPairIsChecked<std::int8_t>(kCheckedMul, kMul);
    expectEveryPairIsChecked<std::int8_t>(kCheckedDiv, kDiv);
}

TEST(MathsCheckedTests, CheckedMatchesIntOnEveryUint8Pair)
{
    expectEveryPairIsChecked<std::uint8_t>(kCheckedAdd, kAdd);
    expectEveryPairIsChecked<std::uint8_t>(kCheckedSub, kSub);
    expectEveryPairIsChecked<std::uint8_t>(kCheckedMul, kMul);
    expectEveryPairIsChecked<std::uint8_t>(kCheckedDiv, kDiv);
}

TEST(MathsCheckedTests, SaturatingMatchesIntOnEveryInt8Pair)
{
    expectEveryPairSaturates<std::int8_t>(kSaturatingAdd, kAdd);
    expectEveryPairSaturates<std::int8_t>(kSaturatingSub, kSub);
    expectEveryPairSaturates<std::int8_t>(kSaturatingMul, kMul);
}

TEST(MathsCheckedTests, SaturatingMatchesIntOnEveryUint8Pair)
{
    expectEveryPairSaturates<std::uint8_t>(kSaturatingAdd, kAdd);
    expectEveryPairSaturates<std::uint8_t>(kSaturatingSub, kSub);
    expectEveryPairSaturates<std::uint8_t>(kSaturatingMul, kMul);
}

TEST(MathsCheckedTests, NarrowMatchesTheRangeOfEveryValue)
{
    for (int value = -kNarrowRange; value <= kNarrowRange; ++value) {
        ASSERT_EQ(Maths::narrow<std::int8_t>(value), fitting<std::int8_t>(value)) << value;
        ASSERT_EQ(Maths::narrow<std::uint8_t>(value), fitting<std::uint8_t>(value)) << value;
        ASSERT_EQ(Maths::narrow<std::int16_t>(value), fitting<std::int16_t>(value)) << value;
    }
}

// ── Examples ────────────────────────────────────────────────────────────────────────────────────

TEST(MathsCheckedTests, CheckedGivesTheResultWhenItFits)
{
    EXPECT_EQ(Maths::checkedAdd(2, 3), 5);
    EXPECT_EQ(Maths::checkedSub(2U, 3U), std::nullopt);
    EXPECT_EQ(Maths::checkedMul(-4, 5), -20);
    EXPECT_EQ(Maths::checkedDiv(7, 0), std::nullopt);
    EXPECT_EQ(Maths::checkedDiv(-7, 2), -3);
}

TEST(MathsCheckedTests, SmallTypesUseTheirOwnRange)
{
    EXPECT_EQ(Maths::checkedAdd<std::uint8_t>(200, 100), std::nullopt);
    EXPECT_EQ(Maths::checkedMul<std::int16_t>(300, 300), std::nullopt);
    EXPECT_EQ(Maths::saturatingAdd<std::uint8_t>(200, 100), 255);
    EXPECT_EQ(Maths::saturatingSub<std::int8_t>(-100, 100), -128);
}

TEST(MathsCheckedTests, SizesFromUntrustedInput)
{
    const std::size_t count = std::numeric_limits<std::size_t>::max() / 2;
    EXPECT_EQ(Maths::checkedMul(count, std::size_t{4}), std::nullopt);
    EXPECT_EQ(Maths::saturatingMul(count, std::size_t{4}), std::numeric_limits<std::size_t>::max());
    EXPECT_EQ(Maths::narrow<std::uint16_t>(std::size_t{65536}), std::nullopt);
    EXPECT_EQ(Maths::narrow<std::uint16_t>(std::size_t{8080}), 8080);
}
