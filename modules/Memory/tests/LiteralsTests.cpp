#include <NVLib/Memory/Literals.hpp>

#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <vector>

using NVLib::Memory::Literals::operator""_GiB;
using NVLib::Memory::Literals::operator""_KiB;
using NVLib::Memory::Literals::operator""_MiB;

namespace {

    constexpr unsigned long long kMaxSize = std::numeric_limits<std::size_t>::max();
    constexpr unsigned long long kKibibyte = 1024;

    // Whether `Count` with the suffix compiles: a size that does not fit in std::size_t does not.
    template <unsigned long long Count>
    concept FitsInKiB = requires { typename std::integral_constant<std::size_t, operator""_KiB(Count)>; };

    template <unsigned long long Count>
    concept FitsInMiB = requires { typename std::integral_constant<std::size_t, operator""_MiB(Count)>; };

    template <unsigned long long Count>
    concept FitsInGiB = requires { typename std::integral_constant<std::size_t, operator""_GiB(Count)>; };

}

// ── Compile time: powers of two, std::size_t, an overflow does not compile ──────────────────────

// NOLINTBEGIN(readability-magic-numbers): the sizes are what is tested
static_assert(1_KiB == 1024 && 1_MiB == 1024_KiB && 1_GiB == 1024_MiB && 0_KiB == 0);
static_assert(0_MiB == 0 && 0_GiB == 0 && 4_MiB == 4 * kKibibyte * kKibibyte && 4_GiB == 4096_MiB);
static_assert(std::same_as<decltype(1_KiB), std::size_t> && std::same_as<decltype(1_MiB), std::size_t>);
static_assert(std::same_as<decltype(1_GiB), std::size_t>);
static_assert(FitsInKiB<kMaxSize / kKibibyte> && !FitsInKiB<(kMaxSize / kKibibyte) + 1>);
static_assert(FitsInMiB<kMaxSize / (kKibibyte * kKibibyte)> && !FitsInMiB<(kMaxSize / (kKibibyte * kKibibyte)) + 1>);
static_assert(FitsInGiB<kMaxSize / (kKibibyte * kKibibyte * kKibibyte)> && !FitsInGiB<(kMaxSize / (kKibibyte * kKibibyte * kKibibyte)) + 1>);
static_assert(!FitsInKiB<std::numeric_limits<unsigned long long>::max()>);
// NOLINTEND(readability-magic-numbers)

// ── _KiB, _MiB and _GiB ─────────────────────────────────────────────────────────────────────────

TEST(MemoryLiteralsTests, AreSizesInPowersOfTwo)
{
    const std::vector<std::byte> buffer(64_KiB);

    EXPECT_EQ(buffer.size(), 65'536U);
    EXPECT_EQ(3_MiB, 3U * 1'024 * 1'024);
    EXPECT_EQ(2_GiB, 2'048_MiB);
    EXPECT_EQ(1_GiB / 1_MiB, 1'024U);
}
