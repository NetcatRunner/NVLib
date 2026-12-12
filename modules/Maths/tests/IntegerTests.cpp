#include <NVLib/Maths/Integer.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <vector>

namespace Maths = NVLib::Maths;

namespace {

    constexpr int kPrime = 97;
    constexpr int kSevenTimesThirteen = 91;
    constexpr std::uint64_t kUint32Max = 4294967295U;
    constexpr std::uint64_t kBinomial67Choose33 = 14226520737620288370U;
    constexpr std::uint64_t kFactorial20 = 2432902008176640000U;
    constexpr unsigned kSieveSize = 10000;
    constexpr unsigned kLargestFittingRow = 66;   // every binomial(n, k) with n <= 66 fits in std::uint64_t
    constexpr std::uint64_t kSquareRoots = 100000;
    constexpr unsigned kRow = 67;                 // binomial(67, 33) is the largest central one of a std::uint64_t
    constexpr unsigned kColumn = 33;
    constexpr unsigned kLargestFactorial = 20;    // of a std::uint64_t
    constexpr unsigned kIntDigits = std::numeric_limits<int>::digits;
    constexpr int kRootOfIntMax = 46340;
    constexpr int kRootOfInt8Max = 11;

    /// The primes below `size`, by the sieve of Eratosthenes: an independent reference for isPrime().
    std::vector<bool> sieve(unsigned size)
    {
        std::vector<bool> prime(size, true);
        prime[0] = false;
        prime[1] = false;
        for (std::size_t i = 2; i * i < size; ++i)
            if (prime[i])
                for (std::size_t multiple = i * i; multiple < size; multiple += i)
                    prime[multiple] = false;
        return prime;
    }

    /// Whether `root` is ⌊√n⌋: root² <= n < (root + 1)², written with divisions so that nothing overflows.
    bool isFloorSqrt(std::uint64_t n, std::uint64_t root)
    {
        const bool notTooBig = root == 0 || root <= n / root;
        const bool notTooSmall = root + 1 > n / (root + 1);
        return notTooBig && notTooSmall;
    }

    /// `base` to the power `exponent` in `std::int64_t`, where no 8-bit base to a power up to 7 overflows.
    std::int64_t power(std::int64_t base, unsigned exponent)
    {
        std::int64_t result = 1;
        for (unsigned i = 0; i < exponent; ++i)
            result *= base;
        return result;
    }

    /// `exact` as an `std::optional<T>`: std::nullopt when it does not fit.
    template <typename T>
    std::optional<T> fitting(std::int64_t exact)
    {
        if (exact < std::numeric_limits<T>::min() || exact > std::numeric_limits<T>::max())
            return std::nullopt;
        return static_cast<T>(exact);
    }

    /// ipow() on every value of `T` and every exponent up to 7, against power() in `std::int64_t`; stops at the first mismatch.
    template <typename T>
    void expectEveryBaseMatches()
    {
        constexpr unsigned kMaxExponent = 7;
        constexpr int kLowest = std::is_signed_v<T> ? -(1 << std::numeric_limits<T>::digits) : 0;
        constexpr int kHighest = (1 << std::numeric_limits<T>::digits) - 1;
        for (int base = kLowest; base <= kHighest; ++base)
            for (unsigned exponent = 0; exponent <= kMaxExponent; ++exponent)
                ASSERT_EQ(Maths::ipow(static_cast<T>(base), exponent), fitting<T>(power(base, exponent))) << base << "^" << exponent;
    }

    /// Whether isPrime() accepts a `T`.
    template <typename T>
    concept HasIsPrime = requires(T value) { Maths::isPrime(value); };

}

// ── Compile time ────────────────────────────────────────────────────────────────────────────────

static_assert(Maths::isPrime(kPrime) && !Maths::isPrime(kSevenTimesThirteen));
static_assert(Maths::isqrt(std::numeric_limits<std::uint64_t>::max()) == kUint32Max);
static_assert(Maths::binomial<std::uint64_t>(kRow, kColumn) == kBinomial67Choose33 && !Maths::binomial<std::uint64_t>(kRow + 1, kColumn + 1));
static_assert(Maths::factorial(0) == 1U && Maths::factorial(kLargestFactorial) == kFactorial20 && !Maths::factorial(kLargestFactorial + 1));
static_assert(Maths::ipow(-2, 3) == (-2) * (-2) * (-2) && Maths::ipow(0, 0) == 1);
static_assert(!Maths::ipow(2, kIntDigits) && Maths::ipow(-2, kIntDigits) == INT_MIN);
static_assert(Maths::isqrt(INT_MAX) == kRootOfIntMax && Maths::isqrt(std::numeric_limits<std::int8_t>::max()) == kRootOfInt8Max);

// Integers only, without bool.
static_assert(HasIsPrime<int> && HasIsPrime<std::uint64_t> && HasIsPrime<char>);
static_assert(!HasIsPrime<bool> && !HasIsPrime<double>);

// ── isPrime() ───────────────────────────────────────────────────────────────────────────────────

TEST(MathsIntegerTests, IsPrimeAgreesWithASieve)
{
    const std::vector<bool> prime = sieve(kSieveSize);
    for (unsigned value = 0; value < kSieveSize; ++value) {
        ASSERT_EQ(Maths::isPrime(value), prime[value]) << value;
        ASSERT_EQ(Maths::isPrime(static_cast<std::int64_t>(value)), prime[value]) << value;
    }
}

TEST(MathsIntegerTests, IsPrimeOfSmallAndNegativeValues)
{
    EXPECT_FALSE(Maths::isPrime(0));
    EXPECT_FALSE(Maths::isPrime(1));
    EXPECT_TRUE(Maths::isPrime(2));
    EXPECT_TRUE(Maths::isPrime(3));
    EXPECT_FALSE(Maths::isPrime(4));
    EXPECT_FALSE(Maths::isPrime(-7));
    EXPECT_FALSE(Maths::isPrime(std::numeric_limits<int>::min()));
}

TEST(MathsIntegerTests, IsPrimeAtTheLimitsOfEveryType)
{
    EXPECT_TRUE(Maths::isPrime(std::numeric_limits<std::int8_t>::max()));     // 127
    EXPECT_TRUE(Maths::isPrime(std::uint8_t{251}));
    EXPECT_FALSE(Maths::isPrime(std::numeric_limits<std::uint8_t>::max()));   // 255 = 3 × 5 × 17
    EXPECT_TRUE(Maths::isPrime(std::numeric_limits<std::int32_t>::max()));    // 2^31 - 1
    EXPECT_TRUE(Maths::isPrime(std::uint32_t{4294967291}));                   // the largest 32-bit prime
    EXPECT_FALSE(Maths::isPrime(std::numeric_limits<std::uint32_t>::max()));
    EXPECT_FALSE(Maths::isPrime(std::numeric_limits<std::int64_t>::max()));   // 7² × …
    EXPECT_FALSE(Maths::isPrime(std::numeric_limits<std::uint64_t>::max()));  // 3 × …
}

TEST(MathsIntegerTests, IsPrimeOfLargeValues)
{
    EXPECT_TRUE(Maths::isPrime(std::uint64_t{999999999989}));     // the largest prime below 10^12
    EXPECT_FALSE(Maths::isPrime(std::uint64_t{999962000357}));    // 999979 × 999983, two large primes
    EXPECT_FALSE(Maths::isPrime(std::uint64_t{1000000000000}));
}

// ── isqrt() ─────────────────────────────────────────────────────────────────────────────────────

TEST(MathsIntegerTests, IsqrtIsExactOnEveryUint16)
{
    for (std::uint64_t n = 0; n <= std::numeric_limits<std::uint16_t>::max(); ++n)
        ASSERT_TRUE(isFloorSqrt(n, Maths::isqrt(static_cast<std::uint16_t>(n)))) << n;
}

TEST(MathsIntegerTests, IsqrtIsExactAroundEverySquare)
{
    for (std::uint64_t k = 1; k <= kSquareRoots; ++k) {
        ASSERT_EQ(Maths::isqrt((k * k) - 1), k - 1) << k;
        ASSERT_EQ(Maths::isqrt(k * k), k) << k;
        ASSERT_EQ(Maths::isqrt((k * k) + 1), k) << k;
    }
}

TEST(MathsIntegerTests, IsqrtAtTheLimitsOfEveryType)
{
    constexpr std::uint64_t kRoot = 4294967295U;   // the largest root of a std::uint64_t
    EXPECT_EQ(Maths::isqrt(std::numeric_limits<std::uint64_t>::max()), kRoot);
    EXPECT_EQ(Maths::isqrt(kRoot * kRoot), kRoot);
    EXPECT_EQ(Maths::isqrt((kRoot * kRoot) - 1), kRoot - 1);
    EXPECT_TRUE(isFloorSqrt(std::numeric_limits<std::int64_t>::max(), static_cast<std::uint64_t>(Maths::isqrt(std::numeric_limits<std::int64_t>::max()))));
    EXPECT_EQ(Maths::isqrt(std::numeric_limits<std::uint32_t>::max()), 65535U);
    EXPECT_EQ(Maths::isqrt(std::numeric_limits<std::uint8_t>::max()), 15);
    EXPECT_EQ(Maths::isqrt(0), 0);
    EXPECT_EQ(Maths::isqrt(1), 1);
}

TEST(MathsIntegerTests, IsqrtOfANegativeValueIsAProgrammingError)
{
    EXPECT_DEBUG_DEATH(static_cast<void>(Maths::isqrt(-1)), "must not be negative");
}

// ── ipow() ──────────────────────────────────────────────────────────────────────────────────────

TEST(MathsIntegerTests, IpowMatchesInt64OnEvery8BitBase)
{
    expectEveryBaseMatches<std::int8_t>();
    expectEveryBaseMatches<std::uint8_t>();
}

TEST(MathsIntegerTests, IpowOfSpecialBases)
{
    EXPECT_EQ(Maths::ipow(0, 0), 1);
    EXPECT_EQ(Maths::ipow(0, 5), 0);
    EXPECT_EQ(Maths::ipow(1, UINT_MAX), 1);
    EXPECT_EQ(Maths::ipow(-1, UINT_MAX), -1);
    EXPECT_EQ(Maths::ipow(-1, UINT_MAX - 1), 1);
}

TEST(MathsIntegerTests, IpowDetectsOverflowAtTheLimits)
{
    EXPECT_EQ(Maths::ipow(2, 30), 1 << 30);
    EXPECT_EQ(Maths::ipow(2, 31), std::nullopt);
    EXPECT_EQ(Maths::ipow(-2, 31), INT_MIN);
    EXPECT_EQ(Maths::ipow(-2, 32), std::nullopt);
    EXPECT_EQ(Maths::ipow(std::uint64_t{10}, 19), 10000000000000000000U);
    EXPECT_EQ(Maths::ipow(std::uint64_t{10}, 20), std::nullopt);
    EXPECT_EQ(Maths::ipow(std::uint64_t{3}, 40), 12157665459056928801U);
    EXPECT_EQ(Maths::ipow(std::uint64_t{3}, 41), std::nullopt);
    EXPECT_EQ(Maths::ipow(std::int16_t{-32}, 3), std::numeric_limits<std::int16_t>::min());
}

// ── factorial() ─────────────────────────────────────────────────────────────────────────────────

TEST(MathsIntegerTests, FactorialUntilItOverflows)
{
    EXPECT_EQ(Maths::factorial(0), 1U);
    EXPECT_EQ(Maths::factorial(1), 1U);
    EXPECT_EQ(Maths::factorial(5), 120U);
    EXPECT_EQ(Maths::factorial(20), kFactorial20);
    EXPECT_EQ(Maths::factorial(21), std::nullopt);
    EXPECT_EQ(Maths::factorial(UINT_MAX), std::nullopt);
}

TEST(MathsIntegerTests, FactorialInSmallerTypes)
{
    EXPECT_EQ(Maths::factorial<int>(12), 479001600);
    EXPECT_EQ(Maths::factorial<int>(13), std::nullopt);
    EXPECT_EQ(Maths::factorial<std::uint8_t>(5), 120);
    EXPECT_EQ(Maths::factorial<std::uint8_t>(6), std::nullopt);
    EXPECT_EQ(Maths::factorial<std::int8_t>(5), 120);
}

// ── binomial() ──────────────────────────────────────────────────────────────────────────────────

TEST(MathsIntegerTests, BinomialEdges)
{
    EXPECT_EQ(Maths::binomial(0, 0), 1U);
    EXPECT_EQ(Maths::binomial(10, 0), 1U);
    EXPECT_EQ(Maths::binomial(10, 10), 1U);
    EXPECT_EQ(Maths::binomial(5, 7), 0U);
    EXPECT_EQ(Maths::binomial(5, 2), 10U);
    EXPECT_EQ(Maths::binomial(49, 6), 13983816U);
}

TEST(MathsIntegerTests, BinomialFollowsPascalsRule)
{
    for (unsigned n = 1; n <= kLargestFittingRow; ++n)
        for (unsigned k = 1; k < n; ++k) {
            const std::optional<std::uint64_t> left = Maths::binomial(n - 1, k - 1);
            const std::optional<std::uint64_t> right = Maths::binomial(n - 1, k);
            const std::optional<std::uint64_t> sum = left && right ? std::optional<std::uint64_t>(*left + *right) : std::nullopt;
            ASSERT_TRUE(sum.has_value()) << n << " " << k;
            ASSERT_EQ(Maths::binomial(n, k), sum) << n << " " << k;
            ASSERT_EQ(Maths::binomial(n, k), Maths::binomial(n, n - k)) << n << " " << k;
        }
}

TEST(MathsIntegerTests, BinomialHasNoIntermediateOverflow)
{
    EXPECT_EQ(Maths::binomial(67, 33), kBinomial67Choose33);
    EXPECT_EQ(Maths::binomial(67, 34), kBinomial67Choose33);
    EXPECT_EQ(Maths::binomial(68, 34), std::nullopt);
    EXPECT_EQ(Maths::binomial(UINT_MAX, 1), std::uint64_t{UINT_MAX});
    EXPECT_EQ(Maths::binomial(UINT_MAX, 2), 9223372030412324865U);   // (2^32 - 1) × (2^31 - 1)
    EXPECT_EQ(Maths::binomial(UINT_MAX, UINT_MAX / 2), std::nullopt);
}

TEST(MathsIntegerTests, BinomialInSmallerTypes)
{
    EXPECT_EQ(Maths::binomial<int>(33, 16), 1166803110);
    EXPECT_EQ(Maths::binomial<int>(34, 17), std::nullopt);
    EXPECT_EQ(Maths::binomial<std::uint8_t>(200, 1), 200);
    EXPECT_EQ(Maths::binomial<std::int8_t>(200, 1), std::nullopt);
}
