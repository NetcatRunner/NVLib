#include <NVLib/Memory/Arena.hpp>

#include <NVLib/Memory/Literals.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory_resource>
#include <new>
#include <print>
#include <ratio>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace Memory = NVLib::Memory;

using Memory::Literals::operator""_KiB;
using Memory::Literals::operator""_MiB;
using std::string_view_literals::operator""sv;

namespace {

    // The death tests of allocate(), createArray() and rewind() need assert(); those of a freed object need AddressSanitizer.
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

    constexpr std::size_t kBlock = 256;   // the first block of most tests
    constexpr std::size_t kSimd = 16;
    constexpr std::size_t kCacheLine = 64;
    constexpr std::size_t kPage = 4096;
    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
    constexpr auto kLargestSize = static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max());
    constexpr int kAnswer = 42;
    constexpr std::byte kFilled{0xFF};   // the memory before an allocation, to check the initialization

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
    concept Creatable = requires(Memory::Arena& arena, Args... arguments) { arena.create<T>(arguments...); };

    template <typename T>
    concept ArrayCreatable = requires(Memory::Arena& arena) { arena.createArray<T>(1); };

    /// The address of `pointer`, to check its alignment.
    std::uintptr_t addressOf(const void* pointer)
    {
        return std::bit_cast<std::uintptr_t>(pointer);
    }

    /// The `size` bytes at `address`.
    std::span<std::byte> bytesAt(void* address, std::size_t size)
    {
        return {static_cast<std::byte*>(address), size};
    }

    /// Reads `value` through a volatile read, which the optimizer cannot drop: AddressSanitizer sees it, and a constant
    /// read this way is no longer a constant.
    template <typename T>
    T readVolatile(const T& value)
    {
        return *static_cast<const volatile T*>(&value);
    }

    /// A frame of an `Arena{kBlock}`: small objects over several blocks, a large one, a text. Returns their addresses.
    std::vector<const void*> work(Memory::Arena& arena)
    {
        constexpr std::size_t kLarge = 8 * kBlock;   // larger than the next block: a block of its own
        return {
            &arena.create<std::uint64_t>(),
            arena.createArray<SimdLane>(kBlock / kSimd).data(),   // a block of bytes: no longer fits in the first block
            arena.allocate(kLarge, kPage),
            arena.copy("the end of the frame").data(),
            &arena.create<CacheLine>(),
        };
    }

}

// ── Compile time: moved but not copied, markers only from mark(), no type with a destructor ─────

static_assert(!std::is_copy_constructible_v<Memory::Arena> && !std::is_copy_assignable_v<Memory::Arena>);
static_assert(std::is_nothrow_move_constructible_v<Memory::Arena> && std::is_nothrow_move_assignable_v<Memory::Arena>);
static_assert(std::is_nothrow_default_constructible_v<Memory::Arena> && !std::is_convertible_v<std::size_t, Memory::Arena>);
static_assert(std::is_trivially_copyable_v<Memory::Arena::Marker> && !std::is_default_constructible_v<Memory::Arena::Marker>);
static_assert(!std::is_constructible_v<Memory::Arena::Marker, std::size_t, std::size_t, std::size_t>);
static_assert(!std::is_copy_constructible_v<Memory::ArenaScope> && !std::is_move_constructible_v<Memory::ArenaScope>);
static_assert(!std::is_constructible_v<Memory::ArenaScope, Memory::Arena> && !std::is_convertible_v<Memory::Arena&, Memory::ArenaScope>);
static_assert(Creatable<int> && Creatable<Point, int, int> && Creatable<Celsius, int> && !Creatable<Celsius>);
static_assert(!Creatable<std::string> && !Creatable<std::string, const char*> && !Creatable<int&>);
static_assert(ArrayCreatable<int> && ArrayCreatable<Point> && !ArrayCreatable<Celsius> && !ArrayCreatable<std::string>);
static_assert(std::same_as<decltype(std::declval<Memory::Arena&>().create<int>()), int&>);
static_assert(std::same_as<decltype(std::declval<Memory::Arena&>().createArray<int>(1)), std::span<int>>);
static_assert(!noexcept(std::declval<Memory::Arena&>().allocate(1)) && !noexcept(std::declval<Memory::Arena&>().copy("")));
static_assert(noexcept(std::declval<Memory::Arena&>().reset()) && noexcept(std::declval<Memory::Arena&>().release()));

// ── allocate() ──────────────────────────────────────────────────────────────────────────────────

TEST(MemoryArenaTests, KeepsAThousandObjectsOfMixedSizesAndAlignmentsAlignedDistinctAndIntact)
{
    constexpr std::size_t kCount = 1000;
    constexpr std::size_t kLargestObject = 300;   // larger than the first blocks: some get a block of their own
    constexpr std::size_t kSizeStep = 37;
    constexpr std::size_t kAlignments = 7;   // 1 to 64
    Memory::Arena arena{kCacheLine};

    std::vector<std::span<std::byte>> objects;
    for (std::size_t index = 0; index < kCount; ++index) {
        const std::size_t size = ((index * kSizeStep) % kLargestObject) + 1;
        const std::size_t alignment = std::size_t{1} << (index % kAlignments);
        const std::span<std::byte> object = bytesAt(arena.allocate(size, alignment), size);
        ASSERT_EQ(addressOf(object.data()) % alignment, 0U) << index;
        std::ranges::fill(object, std::byte{static_cast<unsigned char>(index)});
        objects.push_back(object);
    }

    for (std::size_t index = 0; index < kCount; ++index) {
        const std::byte pattern{static_cast<unsigned char>(index)};
        EXPECT_TRUE(std::ranges::all_of(objects[index], [pattern](const std::byte byte) { return byte == pattern; })) << index;
    }
    std::ranges::sort(objects, {}, [](const std::span<std::byte> object) { return addressOf(object.data()); });
    for (std::size_t index = 1; index < kCount; ++index)
        EXPECT_LE(addressOf(objects[index - 1].data()) + objects[index - 1].size(), addressOf(objects[index].data())) << index;
}

TEST(MemoryArenaTests, CountsThePaddingAndAlignsOnMaxAlignTByDefault)
{
    Memory::Arena arena{kBlock};

    const void* const first = arena.allocate(1, 1);
    const void* const second = arena.allocate(1);
    EXPECT_EQ(addressOf(second) - addressOf(first), alignof(std::max_align_t));
    EXPECT_EQ(addressOf(second) % alignof(std::max_align_t), 0U);
    EXPECT_EQ(arena.used(), alignof(std::max_align_t) + 1);
}

TEST(MemoryArenaTests, AlignsARequestBeyondTheAlignmentOfTheBlocks)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);   // full

    EXPECT_EQ(addressOf(arena.allocate(2 * kBlock, kPage)) % kPage, 0U);   // the size of the next block: no room for padding
    EXPECT_EQ(addressOf(arena.allocate(1, kPage)) % kPage, 0U);
    EXPECT_EQ(arena.reserved(), 7 * kBlock);
}

TEST(MemoryArenaTests, GivesAPointerForZeroBytesEvenWhenTheBlockIsFull)
{
    Memory::Arena arena{kBlock};

    EXPECT_NE(arena.allocate(0, 1), nullptr);   // in the first block
    EXPECT_EQ(arena.reserved(), kBlock);
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);
    EXPECT_NE(arena.allocate(0, 1), nullptr);   // at the end of the full block, without a new one
    EXPECT_EQ(arena.reserved(), kBlock);
    EXPECT_EQ(arena.used(), kBlock);
}

TEST(MemoryArenaTests, AllocatesNothingBeforeTheFirstRequest)
{
    Memory::Arena arena;

    EXPECT_TRUE(arena.createArray<int>(0).empty());
    EXPECT_TRUE(arena.copy("").empty());
    EXPECT_EQ(arena.reserved(), 0U);
    arena.rewind(arena.mark());
    arena.reset();
    arena.release();
    EXPECT_EQ(arena.used(), 0U);
    EXPECT_EQ(arena.reserved(), 0U);
    ASSERT_NE(arena.allocate(1, 1), nullptr);
    EXPECT_EQ(arena.reserved(), 64_KiB);
    EXPECT_EQ(Memory::Arena::kDefaultBlockSize, 64_KiB);
}

TEST(MemoryArenaTests, AnAlignmentThatIsNotAPowerOfTwoIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    constexpr std::size_t kNotAPowerOfTwo = 24;
    Memory::Arena arena{kBlock};

    EXPECT_DEATH(static_cast<void>(arena.allocate(1, 0)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(arena.allocate(1, 3)), "not a power of two");
    EXPECT_DEATH(static_cast<void>(arena.allocate(1, kNotAPowerOfTwo)), "not a power of two");
}

TEST(MemoryArenaTests, MemoryTheSystemCannotGiveIsStdBadAllocAndChangesNothing)
{
    if (kAddressSanitizer)
        GTEST_SKIP() << "AddressSanitizer stops the program instead of throwing std::bad_alloc";
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(1, 1), nullptr);

    EXPECT_THROW(static_cast<void>(arena.allocate(readVolatile(kLargestSize), 1)), std::bad_alloc);
    EXPECT_EQ(arena.used(), 1U);
    EXPECT_EQ(arena.reserved(), kBlock);
    EXPECT_NE(arena.allocate(1, 1), nullptr);
}

// ── Blocks ──────────────────────────────────────────────────────────────────────────────────────

TEST(MemoryArenaTests, DoublesTheBlocksUpTo1MiB)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);
    EXPECT_EQ(arena.reserved(), kBlock);
    ASSERT_NE(arena.allocate(2 * kBlock, 1), nullptr);   // a second block, twice the first, filled
    EXPECT_EQ(arena.reserved(), 3 * kBlock);
    ASSERT_NE(arena.allocate(1, 1), nullptr);   // a third, twice the second
    EXPECT_EQ(arena.reserved(), 7 * kBlock);

    constexpr std::size_t kFirst = 768_KiB;
    Memory::Arena large{kFirst};
    ASSERT_NE(large.allocate(kFirst, 1), nullptr);
    ASSERT_NE(large.allocate(1, 1), nullptr);   // twice the first, but 1 MiB at most
    EXPECT_EQ(large.reserved(), kFirst + 1_MiB);
    ASSERT_NE(large.allocate(1_MiB, 1), nullptr);   // 1 MiB again
    EXPECT_EQ(large.reserved(), kFirst + 2_MiB);
}

TEST(MemoryArenaTests, AFirstBlockAbove1MiBKeepsItsSize)
{
    Memory::Arena arena{2_MiB};
    ASSERT_NE(arena.allocate(2_MiB, 1), nullptr);

    ASSERT_NE(arena.allocate(1, 1), nullptr);
    EXPECT_EQ(arena.reserved(), 4_MiB);
}

TEST(MemoryArenaTests, GivesARequestLargerThanTheNextBlockABlockOfItsOwn)
{
    constexpr std::size_t kLarge = 10 * kBlock;
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(1, 1), nullptr);

    void* const large = arena.allocate(kLarge, kPage);
    ASSERT_NE(large, nullptr);
    EXPECT_EQ(addressOf(large) % kPage, 0U);
    EXPECT_EQ(arena.reserved(), kBlock + kLarge);
    std::ranges::fill(bytesAt(large, kLarge), kFilled);   // every byte can be written
    ASSERT_NE(arena.allocate(1, 1), nullptr);   // in the next block, which the large one did not double
    EXPECT_EQ(arena.reserved(), kBlock + kLarge + (2 * kBlock));
    EXPECT_EQ(arena.used(), kLarge + 2);
}

TEST(MemoryArenaTests, ABlockSizeOfOneGrowsFromOneByte)
{
    Memory::Arena arena{1};

    ASSERT_NE(arena.allocate(1, 1), nullptr);
    EXPECT_EQ(arena.reserved(), 1U);
    ASSERT_NE(arena.allocate(2, 1), nullptr);
    EXPECT_EQ(arena.reserved(), 3U);
    const CacheLine& line = arena.create<CacheLine>();   // a block of its own, aligned on 64
    EXPECT_EQ(addressOf(&line) % kCacheLine, 0U);
    EXPECT_EQ(arena.reserved(), 3 + kCacheLine);
}

TEST(MemoryArenaTests, ABlockSizeOfZeroIsOne)
{
    Memory::Arena arena{0};

    ASSERT_NE(arena.allocate(1, 1), nullptr);
    EXPECT_EQ(arena.reserved(), 1U);
    ASSERT_NE(arena.allocate(1, 1), nullptr);
    EXPECT_EQ(arena.reserved(), 3U);
}

// ── create(), createArray() and copy() ──────────────────────────────────────────────────────────

TEST(MemoryArenaTests, CreatesAnObjectFromItsArgumentsOrValueInitialized)
{
    constexpr int kDegrees = 21;
    Memory::Arena arena{kBlock};
    std::ranges::fill(bytesAt(arena.allocate(kBlock), kBlock), kFilled);
    arena.reset();

    const Point& point = arena.create<Point>(3, 4);
    const int& zero = arena.create<int>();
    const Celsius& temperature = arena.create<Celsius>(kDegrees);
    const CacheLine& line = arena.create<CacheLine>();
    EXPECT_EQ(point.x, 3);
    EXPECT_EQ(point.y, 4);
    EXPECT_EQ(zero, 0);
    EXPECT_EQ(temperature.value, kDegrees);
    EXPECT_EQ(addressOf(&line) % kCacheLine, 0U);
    EXPECT_TRUE(std::ranges::all_of(line.bytes, [](const std::byte byte) { return byte == std::byte{0}; }));
}

TEST(MemoryArenaTests, CreatesAnArrayOfZerosInMemoryUsedBefore)
{
    constexpr std::size_t kCount = 8;
    Memory::Arena arena{kBlock};
    std::ranges::fill(bytesAt(arena.allocate(kBlock), kBlock), kFilled);
    arena.reset();

    const std::span<int> numbers = arena.createArray<int>(kCount);
    EXPECT_EQ(numbers.size(), kCount);
    EXPECT_EQ(addressOf(numbers.data()) % alignof(int), 0U);
    EXPECT_TRUE(std::ranges::all_of(numbers, [](const int number) { return number == 0; }));
}

TEST(MemoryArenaTests, CreatesAnEmptyArrayWithoutAllocating)
{
    Memory::Arena arena{kBlock + 1};
    ASSERT_NE(arena.allocate(kBlock + 1, 1), nullptr);   // full, at an offset where no std::uint64_t is aligned

    EXPECT_TRUE(arena.createArray<std::uint64_t>(0).empty());
    EXPECT_EQ(arena.used(), kBlock + 1);
    EXPECT_EQ(arena.reserved(), kBlock + 1);
}

TEST(MemoryArenaTests, ASizeThatOverflowsIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    Memory::Arena arena{kBlock};

    EXPECT_DEATH(static_cast<void>(arena.createArray<std::uint64_t>(kMaxSize / 4)), "the size overflows");
    EXPECT_DEATH(static_cast<void>(arena.createArray<std::uint64_t>((kMaxSize / sizeof(std::uint64_t)) + 2)), "the size overflows");   // 8 bytes, wrapped
    EXPECT_DEATH(static_cast<void>(arena.createArray<char>(kMaxSize)), "the size overflows");
}

TEST(MemoryArenaTests, WithoutAssertsASizeThatOverflowsIsStdBadAlloc)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() stops this createArray() in this build";
    if (kAddressSanitizer)
        GTEST_SKIP() << "AddressSanitizer stops the program instead of throwing std::bad_alloc";
    constexpr std::size_t kWrapsAround = (kMaxSize / sizeof(std::uint64_t)) + 2;   // 8 bytes, wrapped
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(1, 1), nullptr);

    EXPECT_THROW(static_cast<void>(arena.createArray<std::uint64_t>(readVolatile(kWrapsAround))), std::bad_alloc);
    EXPECT_THROW(static_cast<void>(arena.createArray<char>(readVolatile(kMaxSize))), std::bad_alloc);
    EXPECT_EQ(arena.used(), 1U);
    EXPECT_EQ(arena.reserved(), kBlock);
}

TEST(MemoryArenaTests, CopiesATextWithItsZerosAndNoTerminator)
{
    constexpr std::string_view kText = "frame\0 42"sv;
    std::string text{kText};
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(1, 1), nullptr);

    const std::string_view copied = arena.copy(text);
    text.front() = 'F';
    EXPECT_EQ(copied, kText);
    EXPECT_EQ(arena.used(), 1 + text.size());   // no padding, no '\0' added
    EXPECT_TRUE(arena.copy(std::string_view{}).empty());
    EXPECT_EQ(arena.used(), 1 + text.size());
}

TEST(MemoryArenaTests, CopiesItsOwnMemoryIntoTheNextBlock)
{
    Memory::Arena arena{kSimd};
    const std::string_view first = arena.copy("sixteen bytes...");   // the first block, full

    const std::string_view second = arena.copy(first);
    EXPECT_EQ(second, "sixteen bytes...");
    EXPECT_NE(second.data(), first.data());
    EXPECT_EQ(first, "sixteen bytes...");   // blocks never move
    EXPECT_EQ(arena.reserved(), 3 * kSimd);
}

// ── mark(), rewind(), reset() and release() ─────────────────────────────────────────────────────

TEST(MemoryArenaTests, RewindGivesTheSameAddressAgain)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(1, 1), nullptr);

    const Memory::Arena::Marker marker = arena.mark();
    const void* const first = arena.allocate(kSimd);
    ASSERT_NE(arena.allocate(kSimd), nullptr);
    arena.rewind(marker);
    EXPECT_EQ(arena.used(), 1U);
    EXPECT_EQ(arena.allocate(kSimd), first);
}

TEST(MemoryArenaTests, RewindsLikeAStack)
{
    Memory::Arena arena{kBlock};

    const Memory::Arena::Marker outer = arena.mark();
    ASSERT_NE(arena.allocate(kSimd), nullptr);
    const Memory::Arena::Marker inner = arena.mark();
    ASSERT_NE(arena.allocate(kBlock), nullptr);   // in the next block
    arena.rewind(inner);
    EXPECT_EQ(arena.used(), kSimd);
    arena.rewind(inner);   // nothing after it: nothing to free
    EXPECT_EQ(arena.used(), kSimd);
    arena.rewind(outer);
    EXPECT_EQ(arena.used(), 0U);
}

TEST(MemoryArenaTests, RewindsAcrossBlocksAndKeepsThem)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(1, 1), nullptr);
    const Memory::Arena::Marker marker = arena.mark();
    const void* const second = arena.allocate(kBlock, 1);   // a second block
    ASSERT_NE(arena.allocate(4 * kBlock, 1), nullptr);      // a third
    const std::size_t reserved = arena.reserved();

    arena.rewind(marker);
    EXPECT_EQ(arena.used(), 1U);
    EXPECT_EQ(arena.reserved(), reserved);
    EXPECT_EQ(arena.allocate(kBlock, 1), second);
    EXPECT_EQ(arena.used(), kBlock + 1);
    EXPECT_EQ(arena.reserved(), reserved);
}

TEST(MemoryArenaTests, RewindsToAMarkerTakenInALaterBlock)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);
    ASSERT_NE(arena.allocate(1, 1), nullptr);   // a second block
    const Memory::Arena::Marker marker = arena.mark();
    const void* const next = arena.allocate(kBlock, 1);
    ASSERT_NE(arena.allocate(4 * kBlock, 1), nullptr);   // a third block

    arena.rewind(marker);
    EXPECT_EQ(arena.used(), kBlock + 1);
    EXPECT_EQ(arena.allocate(kBlock, 1), next);
}

TEST(MemoryArenaTests, TheSameWorkAfterResetReservesNothingMoreAndGivesTheSameAddresses)
{
    Memory::Arena arena{kBlock};
    const std::vector<const void*> first = work(arena);
    const std::size_t used = arena.used();
    const std::size_t reserved = arena.reserved();

    arena.reset();
    EXPECT_EQ(arena.used(), 0U);
    EXPECT_EQ(work(arena), first);
    EXPECT_EQ(arena.used(), used);
    EXPECT_EQ(arena.reserved(), reserved);
}

TEST(MemoryArenaTests, AfterResetSkipsAKeptBlockTooSmallForTheRequest)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);
    const void* const second = arena.allocate(2 * kBlock, 1);

    arena.reset();
    EXPECT_EQ(arena.allocate(2 * kBlock, 1), second);
    EXPECT_EQ(arena.reserved(), 3 * kBlock);
    EXPECT_EQ(arena.used(), 2 * kBlock);   // the skipped block is not used
}

TEST(MemoryArenaTests, RewindingToAFreedMarkerIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kSimd), nullptr);
    const Memory::Arena::Marker inFirstBlock = arena.mark();
    ASSERT_NE(arena.allocate(kBlock), nullptr);
    const Memory::Arena::Marker inSecondBlock = arena.mark();

    arena.rewind(inFirstBlock);
    EXPECT_DEATH(arena.rewind(inSecondBlock), "freed by an earlier rewind\\(\\), reset\\(\\) or release\\(\\)");
    arena.reset();
    EXPECT_DEATH(arena.rewind(inFirstBlock), "freed by an earlier rewind\\(\\), reset\\(\\) or release\\(\\)");
    arena.release();
    EXPECT_DEATH(arena.rewind(inFirstBlock), "freed by an earlier rewind\\(\\), reset\\(\\) or release\\(\\)");
}

TEST(MemoryArenaTests, WithoutAssertsAFreedMarkerFreesNothing)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() stops this rewind() in this build";
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kSimd, 1), nullptr);
    const Memory::Arena::Marker inFirstBlock = arena.mark();
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);
    const Memory::Arena::Marker inSecondBlock = arena.mark();
    arena.reset();
    ASSERT_NE(arena.allocate(1, 1), nullptr);

    arena.rewind(inFirstBlock);
    arena.rewind(inSecondBlock);
    EXPECT_EQ(arena.used(), 1U);
    arena.release();
    arena.rewind(inFirstBlock);
    EXPECT_EQ(arena.reserved(), 0U);
}

TEST(MemoryArenaTests, ReleaseGivesTheBlocksBackAndStartsAgainFromTheFirstSize)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);
    ASSERT_NE(arena.allocate(2 * kBlock, 1), nullptr);

    arena.release();
    EXPECT_EQ(arena.used(), 0U);
    EXPECT_EQ(arena.reserved(), 0U);
    const Memory::Arena::Marker start = arena.mark();
    const int& first = arena.create<int>(kAnswer);
    EXPECT_EQ(first, kAnswer);
    EXPECT_EQ(arena.reserved(), kBlock);
    ASSERT_NE(arena.allocate(kBlock, 1), nullptr);
    EXPECT_EQ(arena.reserved(), 3 * kBlock);
    arena.rewind(start);   // a marker of the empty arena: back to the start of the first block
    EXPECT_EQ(arena.used(), 0U);
    EXPECT_EQ(&arena.create<int>(), &first);
}

// ── Moves ───────────────────────────────────────────────────────────────────────────────────────

TEST(MemoryArenaTests, AMoveTakesTheBlocksAndLeavesAnEmptyUsableArena)
{
    Memory::Arena source{kBlock};
    const int& answer = source.create<int>(kAnswer);

    Memory::Arena target{std::move(source)};
    EXPECT_EQ(answer, kAnswer);   // blocks never move
    EXPECT_EQ(target.used(), sizeof(int));
    EXPECT_EQ(target.reserved(), kBlock);
    EXPECT_EQ(source.used(), 0U);   // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move): empty and usable
    EXPECT_EQ(source.reserved(), 0U);
    ASSERT_NE(source.allocate(1, 1), nullptr);
    EXPECT_EQ(source.reserved(), kBlock);   // the same first block
    ASSERT_NE(target.allocate(1, 1), nullptr);
    EXPECT_EQ(target.used(), sizeof(int) + 1);
}

TEST(MemoryArenaTests, AMoveAssignmentGivesItsBlocksBackAndTakesThoseOfTheOther)
{
    Memory::Arena source{kBlock};
    const int& answer = source.create<int>(kAnswer);
    Memory::Arena target{kPage};
    ASSERT_NE(target.allocate(1, 1), nullptr);

    target = std::move(source);
    EXPECT_EQ(answer, kAnswer);
    EXPECT_EQ(target.used(), sizeof(int));
    EXPECT_EQ(target.reserved(), kBlock);
    EXPECT_EQ(source.reserved(), 0U);   // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move): empty and usable
    ASSERT_NE(source.allocate(1, 1), nullptr);
    EXPECT_EQ(source.reserved(), kBlock);

    Memory::Arena& same = target;
    target = std::move(same);   // changes nothing
    EXPECT_EQ(answer, kAnswer);
    EXPECT_EQ(target.used(), sizeof(int));
    EXPECT_EQ(target.reserved(), kBlock);
}

// ── ArenaScope ──────────────────────────────────────────────────────────────────────────────────

TEST(MemoryArenaTests, NestedScopesEachGiveBackOnlyTheirPart)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(kSimd), nullptr);
    {
        const Memory::ArenaScope outer{arena};
        ASSERT_NE(arena.allocate(kSimd), nullptr);
        {
            const Memory::ArenaScope inner{arena};
            ASSERT_NE(arena.allocate(kSimd), nullptr);
            EXPECT_EQ(arena.used(), 3 * kSimd);
        }
        EXPECT_EQ(arena.used(), 2 * kSimd);
    }
    EXPECT_EQ(arena.used(), kSimd);
}

TEST(MemoryArenaTests, AScopeAcrossBlocksKeepsThem)
{
    Memory::Arena arena{kBlock};
    ASSERT_NE(arena.allocate(1, 1), nullptr);
    std::size_t reserved = 0;
    {
        const Memory::ArenaScope scratch{arena};
        ASSERT_NE(arena.allocate(4 * kBlock, 1), nullptr);
        ASSERT_NE(arena.allocate(4 * kBlock, 1), nullptr);
        reserved = arena.reserved();
    }
    EXPECT_EQ(arena.used(), 1U);
    EXPECT_EQ(arena.reserved(), reserved);
}

// ── AddressSanitizer ────────────────────────────────────────────────────────────────────────────

TEST(MemoryArenaTests, ReadingMemoryNotHandedOutStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "freed memory is poisoned only under AddressSanitizer: the asan preset";
    Memory::Arena arena{kBlock};
    const std::span<std::byte> block = bytesAt(arena.allocate(1, 1), kBlock);   // the first byte is handed out

    block.front() = kFilled;
    EXPECT_EQ(readVolatile(block.front()), kFilled);
    EXPECT_DEATH(static_cast<void>(readVolatile(block[1])), "use-after-poison");
    EXPECT_DEATH(static_cast<void>(readVolatile(block.back())), "use-after-poison");
}

TEST(MemoryArenaTests, ReadingAnObjectAfterResetOrReleaseStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "freed memory is poisoned only under AddressSanitizer: the asan preset";
    Memory::Arena arena{kBlock};
    const int& first = arena.create<int>(kAnswer);
    ASSERT_NE(arena.allocate(kBlock), nullptr);
    const int& inSecondBlock = arena.create<int>(kAnswer);

    arena.reset();
    EXPECT_DEATH(static_cast<void>(readVolatile(first)), "use-after-poison");
    EXPECT_DEATH(static_cast<void>(readVolatile(inSecondBlock)), "use-after-poison");
    arena.release();
    EXPECT_DEATH(static_cast<void>(readVolatile(first)), "heap-use-after-free");
}

TEST(MemoryArenaTests, ReadingAnObjectAfterItsScopeStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "freed memory is poisoned only under AddressSanitizer: the asan preset";
    Memory::Arena arena{kBlock};
    const int& kept = arena.create<int>(kAnswer);
    const int* scoped = &kept;
    const int* inSecondBlock = &kept;
    {
        const Memory::ArenaScope scratch{arena};
        scoped = &arena.create<int>(kAnswer);
        ASSERT_NE(arena.allocate(kBlock), nullptr);
        inSecondBlock = &arena.create<int>(kAnswer);
    }

    EXPECT_EQ(readVolatile(kept), kAnswer);
    EXPECT_DEATH(static_cast<void>(readVolatile(*scoped)), "use-after-poison");
    EXPECT_DEATH(static_cast<void>(readVolatile(*inSecondBlock)), "use-after-poison");
}

// ── Speed ───────────────────────────────────────────────────────────────────────────────────────

namespace {

    constexpr std::size_t kFrames = 100;
    constexpr std::size_t kObjectsPerFrame = 10'000;

    /// The sizes of the objects of a frame, 16 to 256 bytes, in an order that looks random.
    std::vector<std::size_t> objectSizes()
    {
        constexpr std::size_t kSmallest = 16;
        constexpr std::size_t kSizes = 241;   // 16 to 256
        constexpr std::size_t kStep = 7919;   // a prime
        std::vector<std::size_t> sizes(kObjectsPerFrame);
        for (std::size_t index = 0; index < sizes.size(); ++index)
            sizes[index] = kSmallest + ((index * kStep) % kSizes);
        return sizes;
    }

    /// The nanoseconds per object of `kFrames` frames, the best of several runs: `allocate(size)` gives an object, which is
    /// written, and `endFrame()` frees them all.
    template <typename Allocate, typename EndFrame>
    double nanosecondsPerObject(Allocate allocate, EndFrame endFrame)
    {
        constexpr int kRuns = 5;
        const std::vector<std::size_t> sizes = objectSizes();
        std::size_t sum = 0;
        auto best = std::chrono::duration<double, std::nano>::max();
        for (int run = 0; run < kRuns; ++run) {
            const auto start = std::chrono::steady_clock::now();
            for (std::size_t frame = 0; frame < kFrames; ++frame) {
                for (const std::size_t size : sizes) {
                    auto* const object = static_cast<std::byte*>(allocate(size));
                    *object = static_cast<std::byte>(size);
                    sum += std::to_integer<std::size_t>(*object);
                }
                endFrame();
            }
            best = std::min<std::chrono::duration<double, std::nano>>(best, std::chrono::steady_clock::now() - start);
        }
        EXPECT_NE(sum, 0U);   // the objects are used: they are allocated
        return best.count() / static_cast<double>(kFrames * kObjectsPerFrame);
    }

}

// build/release/bin/NVLibMemoryTests --gtest_also_run_disabled_tests --gtest_filter='*DISABLED_*'
TEST(MemoryArenaTests, DISABLED_MeasuresAFrameAgainstPmrAndNew)
{
    Memory::Arena arena;
    std::pmr::monotonic_buffer_resource monotonic;
    std::vector<std::byte> smallBuffer(Memory::Arena::kDefaultBlockSize);   // the first block of the arena
    std::pmr::monotonic_buffer_resource onSmallBuffer{smallBuffer.data(), smallBuffer.size()};
    std::vector<std::byte> frameBuffer(4_MiB);   // larger than a frame
    std::pmr::monotonic_buffer_resource onFrameBuffer{frameBuffer.data(), frameBuffer.size()};
    std::vector<void*> objects;
    objects.reserve(kObjectsPerFrame);

    std::println("{} frames of {} objects of 16 to 256 bytes, per object:", kFrames, kObjectsPerFrame);
    std::println("{:<40} {:>6.2f} ns", "Memory::Arena, reset()",
                 nanosecondsPerObject([&](std::size_t size) { return arena.allocate(size); }, [&] { arena.reset(); }));
    std::println("{:<40} {:>6.2f} ns", "monotonic_buffer_resource, release()",
                 nanosecondsPerObject([&](std::size_t size) { return monotonic.allocate(size); }, [&] { monotonic.release(); }));
    std::println("{:<40} {:>6.2f} ns", "  on a buffer of 64 KiB",
                 nanosecondsPerObject([&](std::size_t size) { return onSmallBuffer.allocate(size); }, [&] { onSmallBuffer.release(); }));
    std::println("{:<40} {:>6.2f} ns", "  on a buffer of 4 MiB, the whole frame",
                 nanosecondsPerObject([&](std::size_t size) { return onFrameBuffer.allocate(size); }, [&] { onFrameBuffer.release(); }));
    std::println("{:<40} {:>6.2f} ns", "new and delete", nanosecondsPerObject(
                                                             [&](std::size_t size) { return objects.emplace_back(::operator new(size)); },
                                                             [&] {
                                                                 for (void* const object : objects)
                                                                     ::operator delete(object);
                                                                 objects.clear();
                                                             }));
}
