#include <NVLib/Memory/LinearAllocator.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <utility>

namespace Memory = NVLib::Memory;

namespace {

    using Allocator = Memory::LinearAllocator;

    // The death tests of allocate() and rewind() need assert(); those of a freed object need AddressSanitizer.
#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif
#ifdef __SANITIZE_ADDRESS__
    constexpr bool kAddressSanitizer = true;
#else
    constexpr bool kAddressSanitizer = false;
#endif

    constexpr std::size_t kSize = 256;   // the buffer of most tests
    constexpr std::size_t kSimd = 16;
    constexpr std::size_t kCacheLine = 64;
    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
    constexpr std::byte kFilled{0xFF};   // the buffer before an allocation, to check the initialization

    struct Point final {
        int x;
        int y;
    };

    /// An SSE register: 16 bytes, aligned on 16.
    struct alignas(kSimd) SimdLane final {
        std::array<float, 4> lanes;
    };

    struct alignas(kCacheLine) CacheLine final {
        std::array<std::byte, kCacheLine> bytes;
    };

    /// A type without a default constructor, whose constructor may throw.
    struct Celsius final {
        explicit Celsius(int degrees) : value(degrees) {}
        int value;
    };

    template <typename T, typename... Args>
    concept Creatable = requires(Allocator& allocator, Args... arguments) { allocator.create<T>(arguments...); };

    template <typename T>
    concept ArrayCreatable = requires(Allocator& allocator) { allocator.createArray<T>(1); };

    /// The address of `pointer`, to check its alignment.
    std::uintptr_t addressOf(const void* pointer)
    {
        return std::bit_cast<std::uintptr_t>(pointer);
    }

    /// Reads `value` through a volatile read, which the optimizer cannot drop, so AddressSanitizer sees it.
    template <typename T>
    T readVolatile(const T& value)
    {
        return *static_cast<const volatile T*>(&value);
    }

}

// ── Compile time: not copied or moved, markers only from mark(), no type with a destructor ──────

static_assert(!std::is_copy_constructible_v<Allocator> && !std::is_move_constructible_v<Allocator>);
static_assert(!std::is_copy_assignable_v<Allocator> && !std::is_move_assignable_v<Allocator>);
static_assert(sizeof(Allocator) == 3 * sizeof(std::size_t));
static_assert(std::is_trivially_copyable_v<Allocator::Marker> && !std::is_default_constructible_v<Allocator::Marker>);
static_assert(!std::is_constructible_v<Allocator::Marker, std::size_t>);
static_assert(Memory::ArenaObject<Point> && !Memory::ArenaObject<std::string> && !Memory::ArenaObject<int&>);
static_assert(Creatable<int> && Creatable<Point, int, int> && Creatable<Celsius, int> && !Creatable<Celsius>);
static_assert(!Creatable<std::string> && !Creatable<std::string, const char*> && !Creatable<int&>);
static_assert(ArrayCreatable<int> && ArrayCreatable<Point> && !ArrayCreatable<Celsius> && !ArrayCreatable<std::string>);
static_assert(noexcept(std::declval<Allocator&>().allocate(1)) && noexcept(std::declval<Allocator&>().create<int>()));
static_assert(!noexcept(std::declval<Allocator&>().create<Celsius>(1)));

// ── allocate() ──────────────────────────────────────────────────────────────────────────────────

TEST(MemoryLinearAllocatorTests, AlignsEveryObjectInABufferThatStartsAtAnOddAddress)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{std::span{storage}.subspan(1)};

    const char* const letter = allocator.create<char>();
    const std::uint64_t* const number = allocator.create<std::uint64_t>();
    const SimdLane* const lane = allocator.create<SimdLane>();
    const CacheLine* const line = allocator.create<CacheLine>();
    EXPECT_EQ(letter, static_cast<const void*>(&storage.at(1)));
    EXPECT_EQ(addressOf(number) % alignof(std::uint64_t), 0U);
    EXPECT_EQ(addressOf(lane) % kSimd, 0U);
    EXPECT_EQ(addressOf(line) % kCacheLine, 0U);
    EXPECT_EQ(line, static_cast<const void*>(&storage.at(kCacheLine)));   // no more padding than needed
    EXPECT_EQ(allocator.used(), (2 * kCacheLine) - 1);                     // from the odd address, padding included
}

TEST(MemoryLinearAllocatorTests, IsFullAtTheExactByteAndAFailedRequestChangesNothing)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};

    ASSERT_NE(allocator.allocate(kSize - 3, 1), nullptr);
    EXPECT_EQ(allocator.allocate(4, 1), nullptr);
    EXPECT_EQ(allocator.used(), kSize - 3);
    EXPECT_EQ(allocator.allocate(3, 1), &storage.at(kSize - 3));
    EXPECT_EQ(allocator.used(), allocator.capacity());
    EXPECT_EQ(allocator.allocate(1, 1), nullptr);
    EXPECT_EQ(allocator.used(), kSize);
}

TEST(MemoryLinearAllocatorTests, CountsThePaddingAndAlignsOnMaxAlignTByDefault)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};

    EXPECT_EQ(allocator.allocate(1, 1), &storage.at(0));
    EXPECT_EQ(allocator.allocate(1), &storage.at(alignof(std::max_align_t)));
    EXPECT_EQ(allocator.used(), alignof(std::max_align_t) + 1);
}

TEST(MemoryLinearAllocatorTests, GivesAPointerForZeroBytesEvenWhenFull)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};

    EXPECT_EQ(allocator.allocate(0, 1), &storage.at(0));
    EXPECT_EQ(allocator.used(), 0U);
    ASSERT_NE(allocator.allocate(kSize, 1), nullptr);
    EXPECT_NE(allocator.allocate(0, 1), nullptr);
    EXPECT_EQ(allocator.used(), kSize);
}

TEST(MemoryLinearAllocatorTests, RefusesASizeOrAnAlignmentBeyondTheBuffer)
{
    constexpr std::size_t kHighestAlignment = kMaxSize - (kMaxSize >> 1U);
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{std::span{storage}.subspan(1)};

    EXPECT_EQ(allocator.allocate(kSize, 1), nullptr);
    EXPECT_EQ(allocator.allocate(kMaxSize, 1), nullptr);
    EXPECT_EQ(allocator.allocate(1, kHighestAlignment), nullptr);
    EXPECT_EQ(allocator.allocate(0, kHighestAlignment), nullptr);
    EXPECT_EQ(allocator.used(), 0U);
    EXPECT_NE(allocator.allocate(kSize - 1, 1), nullptr);
}

TEST(MemoryLinearAllocatorTests, AnAlignmentThatIsNotAPowerOfTwoIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    constexpr std::size_t kNotAPowerOfTwo = 24;
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};

    EXPECT_DEATH(static_cast<void>(allocator.allocate(1, 0)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(allocator.allocate(1, 3)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(allocator.allocate(1, kNotAPowerOfTwo)), "not a power of two");
}

// ── create() and createArray() ──────────────────────────────────────────────────────────────────

TEST(MemoryLinearAllocatorTests, CreatesAnObjectFromItsArgumentsOrValueInitialized)
{
    constexpr int kDegrees = 21;
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    storage.fill(kFilled);
    Allocator allocator{storage};

    const Point* const point = allocator.create<Point>(3, 4);
    const int* const zero = allocator.create<int>();
    const Celsius* const temperature = allocator.create<Celsius>(kDegrees);
    ASSERT_NE(point, nullptr);
    ASSERT_NE(zero, nullptr);
    ASSERT_NE(temperature, nullptr);
    EXPECT_EQ(point->x, 3);
    EXPECT_EQ(point->y, 4);
    EXPECT_EQ(*zero, 0);
    EXPECT_EQ(temperature->value, kDegrees);
}

TEST(MemoryLinearAllocatorTests, CreatesNothingWhenFullAndASmallerObjectStillFits)
{
    alignas(kCacheLine) std::array<std::byte, sizeof(std::uint32_t)> storage{};
    Allocator allocator{storage};

    EXPECT_EQ(allocator.create<std::uint64_t>(), nullptr);
    EXPECT_EQ(allocator.used(), 0U);
    EXPECT_NE(allocator.create<std::uint32_t>(), nullptr);
    EXPECT_EQ(allocator.create<char>(), nullptr);
}

TEST(MemoryLinearAllocatorTests, CreatesAnArrayOfZeros)
{
    constexpr std::size_t kCount = 8;
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    storage.fill(kFilled);
    Allocator allocator{std::span{storage}.subspan(1)};

    const std::span<int> numbers = allocator.createArray<int>(kCount).value_or(std::span<int>{});
    EXPECT_EQ(numbers.size(), kCount);
    EXPECT_EQ(addressOf(numbers.data()) % alignof(int), 0U);
    EXPECT_TRUE(std::ranges::all_of(numbers, [](const int number) { return number == 0; }));
}

TEST(MemoryLinearAllocatorTests, CreatesAnEmptyArrayEvenWhenFull)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{std::span{storage}.subspan(1, kSize - 2)};   // full, and ending at an odd address
    ASSERT_NE(allocator.allocate(kSize - 2, 1), nullptr);

    const std::optional<std::span<std::uint64_t>> none = allocator.createArray<std::uint64_t>(0);
    EXPECT_TRUE(none.has_value());
    EXPECT_TRUE(none.value_or(std::span<std::uint64_t>{}).empty());
    EXPECT_EQ(allocator.used(), kSize - 2);
    EXPECT_EQ(allocator.createArray<char>(1), std::nullopt);
}

TEST(MemoryLinearAllocatorTests, RefusesACountWhoseSizeOverflows)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};

    EXPECT_EQ(allocator.createArray<std::uint64_t>(kMaxSize / 4), std::nullopt);
    EXPECT_EQ(allocator.createArray<std::uint64_t>((kMaxSize / sizeof(std::uint64_t)) + 2), std::nullopt);   // wraps around to 8 bytes
    EXPECT_EQ(allocator.createArray<char>(kMaxSize), std::nullopt);
    EXPECT_EQ(allocator.used(), 0U);
    EXPECT_NE(allocator.createArray<std::uint64_t>(kSize / sizeof(std::uint64_t)), std::nullopt);
}

// ── mark(), rewind() and reset() ────────────────────────────────────────────────────────────────

TEST(MemoryLinearAllocatorTests, RewindGivesTheSameAddressAgain)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};
    ASSERT_NE(allocator.allocate(1, 1), nullptr);

    const Allocator::Marker marker = allocator.mark();
    const void* const first = allocator.allocate(kSimd);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(allocator.allocate(kSimd), nullptr);
    allocator.rewind(marker);
    EXPECT_EQ(allocator.used(), 1U);
    EXPECT_EQ(allocator.allocate(kSimd), first);
}

TEST(MemoryLinearAllocatorTests, RewindsLikeAStack)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};

    const Allocator::Marker outer = allocator.mark();
    ASSERT_NE(allocator.allocate(kSimd), nullptr);
    const Allocator::Marker inner = allocator.mark();
    ASSERT_NE(allocator.allocate(kSimd), nullptr);
    allocator.rewind(inner);
    EXPECT_EQ(allocator.used(), kSimd);
    allocator.rewind(inner);   // nothing after it: nothing to free
    EXPECT_EQ(allocator.used(), kSimd);
    allocator.rewind(outer);
    EXPECT_EQ(allocator.used(), 0U);
}

TEST(MemoryLinearAllocatorTests, ResetFreesEverything)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};
    ASSERT_NE(allocator.allocate(kSimd), nullptr);
    ASSERT_NE(allocator.create<CacheLine>(), nullptr);

    allocator.reset();
    EXPECT_EQ(allocator.used(), 0U);
    EXPECT_EQ(allocator.allocate(kSize, 1), &storage.at(0));
}

TEST(MemoryLinearAllocatorTests, RewindingToAFreedMarkerIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};
    ASSERT_NE(allocator.allocate(kSimd), nullptr);
    const Allocator::Marker marker = allocator.mark();
    allocator.reset();

    EXPECT_DEATH(allocator.rewind(marker), "freed by an earlier rewind\\(\\) or reset\\(\\)");
}

TEST(MemoryLinearAllocatorTests, WithoutAssertsAFreedMarkerFreesNothing)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() stops this rewind() in this build";
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};
    ASSERT_NE(allocator.allocate(kSimd, 1), nullptr);
    const Allocator::Marker marker = allocator.mark();
    allocator.reset();
    ASSERT_NE(allocator.allocate(1, 1), nullptr);

    allocator.rewind(marker);
    EXPECT_EQ(allocator.used(), 1U);
}

// ── used(), capacity() and owns() ───────────────────────────────────────────────────────────────

TEST(MemoryLinearAllocatorTests, OwnsEveryAddressOfTheBufferAndNoOther)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    const std::span<std::byte> buffer = std::span{storage}.subspan(1, kSize - 2);
    const Allocator allocator{buffer};
    const int outside = 0;

    EXPECT_EQ(allocator.capacity(), kSize - 2);
    EXPECT_TRUE(allocator.owns(&buffer.front()));
    EXPECT_TRUE(allocator.owns(&buffer.back()));   // in the free part
    EXPECT_FALSE(allocator.owns(&storage.front()));
    EXPECT_FALSE(allocator.owns(&storage.back()));   // the end of the buffer
    EXPECT_FALSE(allocator.owns(&outside));
    EXPECT_FALSE(allocator.owns(nullptr));
}

TEST(MemoryLinearAllocatorTests, AnEmptyBufferIsAlwaysFull)
{
    Allocator allocator{std::span<std::byte>{}};

    EXPECT_EQ(allocator.capacity(), 0U);
    EXPECT_EQ(allocator.allocate(1, 1), nullptr);
    EXPECT_EQ(allocator.allocate(0, 1), nullptr);   // no address to give
    EXPECT_EQ(allocator.create<char>(), nullptr);
    EXPECT_EQ(allocator.createArray<char>(1), std::nullopt);
    EXPECT_TRUE(allocator.createArray<char>(0).has_value());
    EXPECT_FALSE(allocator.owns(nullptr));
    allocator.reset();
    EXPECT_EQ(allocator.used(), 0U);
}

// ── AddressSanitizer ────────────────────────────────────────────────────────────────────────────

TEST(MemoryLinearAllocatorTests, ReadingAnObjectAfterResetOrRewindStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "the free part of the buffer is poisoned only under AddressSanitizer: the asan preset";
    constexpr int kAnswer = 42;
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    Allocator allocator{storage};
    const int* const kept = allocator.create<int>(kAnswer);
    const Allocator::Marker marker = allocator.mark();
    const int* const rewound = allocator.create<int>(kAnswer);
    ASSERT_NE(kept, nullptr);
    ASSERT_NE(rewound, nullptr);

    allocator.rewind(marker);
    EXPECT_EQ(readVolatile(*kept), kAnswer);
    EXPECT_DEATH(static_cast<void>(readVolatile(*rewound)), "use-after-poison");
    allocator.reset();
    EXPECT_DEATH(static_cast<void>(readVolatile(*kept)), "use-after-poison");
}

TEST(MemoryLinearAllocatorTests, GivesTheBufferBackUnpoisoned)
{
    alignas(kCacheLine) std::array<std::byte, kSize> storage{};
    {
        Allocator allocator{storage};
        ASSERT_NE(allocator.allocate(1, 1), nullptr);
    }
    EXPECT_EQ(readVolatile(storage.back()), std::byte{0});   // under AddressSanitizer, a poisoned byte would stop the test
}
