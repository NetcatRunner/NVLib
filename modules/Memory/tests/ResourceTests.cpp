#include <NVLib/Memory/Resource.hpp>

#include <NVLib/Memory/Arena.hpp>
#include <NVLib/Memory/LinearAllocator.hpp>
#include <NVLib/Memory/Literals.hpp>

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <new>
#include <numeric>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace Memory = NVLib::Memory;

using Memory::Literals::operator""_KiB;

namespace {

    // The death test of the upstream needs assert(); those of deallocated memory need AddressSanitizer.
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

    constexpr std::size_t kBlock = 64_KiB;   // the first block of the arenas: large enough for every test
    constexpr std::size_t kCacheLine = 64;
    constexpr std::size_t kPage = 4096;
    constexpr std::size_t kCount = 1000;
    constexpr std::size_t kSmallBuffer = 256;
    constexpr std::size_t kFew = 8;
    constexpr std::string_view kLongText = "a text too long for the small buffer of a std::string";

    struct alignas(kCacheLine) CacheLine final {
        int value;
    };

    struct alignas(kPage) Page final {
        int value;
    };

    /// A resource that counts what it gives and gets back, from std::pmr::new_delete_resource(). A pointer it did not give,
    /// or gets back twice, is a stranger: counted, never freed.
    class CountingResource final : public std::pmr::memory_resource {
    public:
        [[nodiscard]] std::size_t allocations() const noexcept { return _allocations; }
        [[nodiscard]] std::size_t deallocations() const noexcept { return _deallocations; }
        [[nodiscard]] std::size_t strangers() const noexcept { return _strangers; }
        [[nodiscard]] std::size_t living() const noexcept { return _living.size(); }

    private:
        void* do_allocate(std::size_t bytes, std::size_t alignment) override
        {
            void* const pointer = std::pmr::new_delete_resource()->allocate(bytes, alignment);   // NOLINT(misc-const-correctness): returned
            _living.insert(pointer);
            ++_allocations;
            return pointer;
        }

        void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override
        {
            if (_living.erase(pointer) == 0) {
                ++_strangers;
                return;
            }
            ++_deallocations;
            std::pmr::new_delete_resource()->deallocate(pointer, bytes, alignment);
        }

        [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

        std::set<void*> _living;
        std::size_t _allocations = 0;
        std::size_t _deallocations = 0;
        std::size_t _strangers = 0;
    };

    /// Makes `resource` the default memory resource until the end of the scope.
    class DefaultResourceScope final {
    public:
        explicit DefaultResourceScope(std::pmr::memory_resource& resource) noexcept : _previous(std::pmr::set_default_resource(&resource)) {}
        DefaultResourceScope(const DefaultResourceScope&) = delete;
        DefaultResourceScope& operator=(const DefaultResourceScope&) = delete;
        ~DefaultResourceScope() { std::pmr::set_default_resource(_previous); }

    private:
        std::pmr::memory_resource* _previous;
    };

    /// The address of `pointer`, to check its alignment.
    std::uintptr_t addressOf(const void* pointer)
    {
        return std::bit_cast<std::uintptr_t>(pointer);
    }

    /// Whether `bytes` lie between `before` and `after`, two allocations of an arena made around them in the same block.
    bool liesBetween(const void* before, std::span<const std::byte> bytes, const void* after)
    {
        return addressOf(before) < addressOf(bytes.data()) && addressOf(bytes.data()) + bytes.size() <= addressOf(after);
    }

    /// Reads `value` through a volatile read, which the optimizer cannot drop: AddressSanitizer sees it.
    template <typename T>
    T readVolatile(const T& value)
    {
        return *static_cast<const volatile T*>(&value);
    }

}

// ── Compile time: memory resources, neither copied nor made from a temporary ────────────────────

static_assert(std::derived_from<Memory::ArenaResource, std::pmr::memory_resource> && std::is_final_v<Memory::ArenaResource>);
static_assert(std::derived_from<Memory::LinearResource, std::pmr::memory_resource> && std::is_final_v<Memory::LinearResource>);
static_assert(!std::is_copy_constructible_v<Memory::ArenaResource> && !std::is_copy_assignable_v<Memory::ArenaResource>);
static_assert(!std::is_copy_constructible_v<Memory::LinearResource> && !std::is_copy_assignable_v<Memory::LinearResource>);
static_assert(std::is_nothrow_constructible_v<Memory::ArenaResource, Memory::Arena&> && !std::is_convertible_v<Memory::Arena&, Memory::ArenaResource>);
static_assert(!std::is_constructible_v<Memory::ArenaResource, Memory::Arena> && !std::is_constructible_v<Memory::ArenaResource, const Memory::Arena&>);
static_assert(std::is_nothrow_constructible_v<Memory::LinearResource, Memory::LinearAllocator&, std::pmr::memory_resource*>);
static_assert(std::is_nothrow_constructible_v<Memory::LinearResource, Memory::LinearAllocator&>);
static_assert(!std::is_convertible_v<Memory::LinearAllocator&, Memory::LinearResource>);
static_assert(!std::is_constructible_v<Memory::LinearResource, Memory::LinearAllocator>);

// ── ArenaResource ───────────────────────────────────────────────────────────────────────────────

TEST(MemoryResourceTests, PutsAVectorOfAThousandElementsInTheArenaWithoutTheDefaultResource)
{
    CountingResource fallback;
    const DefaultResourceScope scope{fallback};
    Memory::Arena arena{kBlock};
    Memory::ArenaResource resource{arena};
    const void* const before = arena.allocate(1, 1);

    std::pmr::vector<int> numbers{&resource};
    numbers.resize(kCount);
    std::ranges::iota(numbers, 0);
    const void* const after = arena.allocate(1, 1);

    EXPECT_TRUE(liesBetween(before, std::as_bytes(std::span{numbers}), after));
    EXPECT_EQ(numbers.get_allocator().resource(), &resource);
    EXPECT_EQ(numbers.back(), static_cast<int>(kCount) - 1);
    EXPECT_EQ(arena.reserved(), kBlock);
    EXPECT_EQ(fallback.allocations(), 0U);
}

TEST(MemoryResourceTests, PutsTheStringsOfAVectorInTheArenaToo)
{
    CountingResource fallback;
    const DefaultResourceScope scope{fallback};
    Memory::Arena arena{kBlock};
    Memory::ArenaResource resource{arena};
    const void* const before = arena.allocate(1, 1);

    std::pmr::vector<std::pmr::string> texts{&resource};
    texts.reserve(3);
    texts.emplace_back(kLongText);
    texts.emplace_back(kLongText);
    texts.push_back(texts.front());   // a copy, in the arena of the vector
    const void* const after = arena.allocate(1, 1);

    for (const std::pmr::string& text : texts) {
        EXPECT_EQ(text, kLongText);
        EXPECT_EQ(text.get_allocator().resource(), &resource);
        EXPECT_TRUE(liesBetween(before, std::as_bytes(std::span{text}), after));
    }
    EXPECT_EQ(fallback.allocations(), 0U);
}

TEST(MemoryResourceTests, DeallocateGivesNothingBackToTheArena)
{
    Memory::Arena arena{kBlock};
    Memory::ArenaResource resource{arena};
    std::size_t used = 0;
    {
        std::pmr::vector<int> numbers{&resource};
        numbers.reserve(kCount);
        used = arena.used();
        numbers.clear();
        numbers.shrink_to_fit();
    }
    EXPECT_EQ(used, kCount * sizeof(int));
    EXPECT_EQ(arena.used(), used);
}

TEST(MemoryResourceTests, AGrowingContainerLeavesItsOldArraysInTheArena)
{
    Memory::Arena reservedArena{kBlock};
    Memory::ArenaResource reservedResource{reservedArena};
    std::pmr::vector<int> reserved{&reservedResource};
    reserved.reserve(kCount);
    Memory::Arena grownArena{kBlock};
    Memory::ArenaResource grownResource{grownArena};
    std::pmr::vector<int> grown{&grownResource};

    for (std::size_t index = 0; index < kCount; ++index) {
        reserved.push_back(static_cast<int>(index));
        grown.push_back(static_cast<int>(index));   // NOLINT(performance-inefficient-vector-operation): the growth is what is tested
    }
    EXPECT_EQ(reservedArena.used(), kCount * sizeof(int));
    EXPECT_GT(grownArena.used(), grown.capacity() * sizeof(int));
}

TEST(MemoryResourceTests, AllocatesZeroBytes)
{
    Memory::Arena arena{kBlock};
    Memory::ArenaResource resource{arena};
    void* const nothing = resource.allocate(0, 1);
    EXPECT_NE(nothing, nullptr);
    resource.deallocate(nothing, 0, 1);
    EXPECT_EQ(arena.used(), 0U);
}

// ── LinearResource ──────────────────────────────────────────────────────────────────────────────

TEST(MemoryResourceTests, PutsAVectorInTheBufferWithoutTheDefaultResource)
{
    CountingResource fallback;
    const DefaultResourceScope scope{fallback};
    alignas(std::max_align_t) std::array<std::byte, 4_KiB> storage{};
    Memory::LinearAllocator allocator{storage};
    Memory::LinearResource resource{allocator};

    std::pmr::vector<int> numbers{&resource};
    numbers.resize(kCount);
    std::ranges::iota(numbers, 0);

    EXPECT_TRUE(allocator.owns(&numbers.front()));
    EXPECT_TRUE(allocator.owns(&numbers.back()));
    EXPECT_EQ(allocator.used(), kCount * sizeof(int));
    EXPECT_EQ(numbers.back(), static_cast<int>(kCount) - 1);
    EXPECT_EQ(fallback.allocations(), 0U);
}

TEST(MemoryResourceTests, AFullBufferAsksTheUpstreamAndGivesBackExactlyWhatCameFromIt)
{
    alignas(std::max_align_t) std::array<std::byte, kSmallBuffer> storage{};
    Memory::LinearAllocator allocator{storage};
    CountingResource upstream;
    {
        Memory::LinearResource resource{allocator, &upstream};
        std::pmr::vector<std::uint64_t> numbers{&resource};
        for (std::size_t index = 0; index < kCount; ++index)
            numbers.push_back(index);   // NOLINT(performance-inefficient-vector-operation): the growth is what is tested
        std::pmr::vector<std::pmr::string> texts{&resource};
        texts.emplace_back(kLongText);

        EXPECT_FALSE(allocator.owns(numbers.data()));
        EXPECT_EQ(numbers.back(), kCount - 1);
        EXPECT_EQ(texts.back(), kLongText);
        EXPECT_GT(allocator.used(), 0U);   // the first arrays
        EXPECT_GT(upstream.allocations(), 0U);
    }
    EXPECT_EQ(upstream.deallocations(), upstream.allocations());
    EXPECT_EQ(upstream.living(), 0U);
    EXPECT_EQ(upstream.strangers(), 0U);
}

TEST(MemoryResourceTests, WithTheDefaultUpstreamAFullBufferIsStdBadAllocAndChangesNothing)
{
    alignas(std::max_align_t) std::array<std::byte, kSmallBuffer> storage{};
    Memory::LinearAllocator allocator{storage};
    Memory::LinearResource resource{allocator};
    std::pmr::vector<int> numbers{&resource};
    numbers.reserve(kFew);

    EXPECT_THROW(numbers.reserve(kCount), std::bad_alloc);
    EXPECT_EQ(numbers.capacity(), kFew);
    EXPECT_EQ(allocator.used(), kFew * sizeof(int));
    numbers.push_back(1);
    EXPECT_EQ(numbers.front(), 1);
}

TEST(MemoryResourceTests, AZeroByteRequestGoesBackToWhereItCameFrom)
{
    alignas(std::max_align_t) std::array<std::byte, kSmallBuffer> storage{};
    Memory::LinearAllocator allocator{storage};
    CountingResource upstream;
    Memory::LinearResource resource{allocator, &upstream};

    void* const inBuffer = resource.allocate(0, 1);
    EXPECT_TRUE(allocator.owns(inBuffer));
    resource.deallocate(inBuffer, 0, 1);
    EXPECT_EQ(upstream.allocations(), 0U);

    ASSERT_NE(allocator.allocate(allocator.capacity() - allocator.used(), 1), nullptr);   // full to the last byte
    void* const fromUpstream = resource.allocate(0, 1);
    EXPECT_FALSE(allocator.owns(fromUpstream));
    resource.deallocate(fromUpstream, 0, 1);
    EXPECT_EQ(upstream.allocations(), 1U);
    EXPECT_EQ(upstream.deallocations(), 1U);
    EXPECT_EQ(upstream.strangers(), 0U);
}

TEST(MemoryResourceTests, DeallocateGivesNothingBackToTheBuffer)
{
    alignas(std::max_align_t) std::array<std::byte, 4_KiB> storage{};
    Memory::LinearAllocator allocator{storage};
    Memory::LinearResource resource{allocator};
    {
        std::pmr::vector<int> numbers{&resource};
        numbers.reserve(kCount);
    }
    EXPECT_EQ(allocator.used(), kCount * sizeof(int));
}

TEST(MemoryResourceTests, AnUpstreamThatIsNullptrIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    alignas(std::max_align_t) std::array<std::byte, kSmallBuffer> storage{};
    Memory::LinearAllocator allocator{storage};
    EXPECT_DEATH({ const Memory::LinearResource resource(allocator, nullptr); }, "the upstream resource is nullptr");
}

// ── Both ────────────────────────────────────────────────────────────────────────────────────────

TEST(MemoryResourceTests, AlignsOverAlignedElements)
{
    Memory::Arena arena{kBlock};
    Memory::ArenaResource inArena{arena};
    alignas(std::max_align_t) std::array<std::byte, 1_KiB> storage{};
    Memory::LinearAllocator allocator{storage};
    CountingResource upstream;
    Memory::LinearResource inBuffer{allocator, &upstream};
    ASSERT_NE(arena.allocate(1, 1), nullptr);       // the next elements need padding,
    ASSERT_NE(allocator.allocate(1, 1), nullptr);   // whatever the alignment of the buffer

    std::pmr::vector<CacheLine> lines{3, &inArena};
    std::pmr::vector<CacheLine> buffered{3, &inBuffer};
    std::pmr::vector<Page> pages{2, &inBuffer};   // larger than the buffer: from the upstream
    EXPECT_EQ(addressOf(lines.data()) % kCacheLine, 0U);
    EXPECT_EQ(addressOf(buffered.data()) % kCacheLine, 0U);
    EXPECT_TRUE(allocator.owns(buffered.data()));
    EXPECT_EQ(addressOf(pages.data()) % kPage, 0U);
    EXPECT_FALSE(allocator.owns(pages.data()));

    const void* const page = inArena.allocate(1, kPage);
    EXPECT_EQ(addressOf(page) % kPage, 0U);
}

TEST(MemoryResourceTests, AMoveBetweenTwoArenasCopiesTheElements)
{
    Memory::Arena first{kBlock};
    Memory::ArenaResource inFirst{first};
    Memory::Arena second{kBlock};
    Memory::ArenaResource inSecond{second};
    std::pmr::vector<int> source{{1, 2, 3}, &inFirst};
    const int* const original = source.data();

    std::pmr::vector<int> target{&inSecond};
    target = std::move(source);
    EXPECT_NE(target.data(), original);
    EXPECT_EQ(target.get_allocator().resource(), &inSecond);
    EXPECT_EQ(target, (std::pmr::vector<int>{1, 2, 3}));
    EXPECT_EQ(first.used(), 3 * sizeof(int));
    EXPECT_EQ(second.used(), 3 * sizeof(int));

    const int* const moved = target.data();
    const std::pmr::vector<int> stolen{std::move(target), &inSecond};   // the same resource: the array is taken
    EXPECT_EQ(stolen.data(), moved);
}

TEST(MemoryResourceTests, AResourceIsEqualOnlyToItself)
{
    Memory::Arena arena{kBlock};
    const Memory::ArenaResource inArena{arena};
    const Memory::ArenaResource sameArena{arena};
    alignas(std::max_align_t) std::array<std::byte, kSmallBuffer> storage{};
    Memory::LinearAllocator allocator{storage};
    const Memory::LinearResource inBuffer{allocator};
    const Memory::LinearResource sameBuffer{allocator};

    EXPECT_TRUE(inArena.is_equal(inArena));
    EXPECT_FALSE(inArena.is_equal(sameArena));
    EXPECT_FALSE(inArena.is_equal(inBuffer));
    EXPECT_FALSE(inArena.is_equal(*std::pmr::new_delete_resource()));
    EXPECT_TRUE(inBuffer.is_equal(inBuffer));
    EXPECT_FALSE(inBuffer.is_equal(sameBuffer));
    EXPECT_FALSE(inBuffer.is_equal(inArena));
}

// ── AddressSanitizer ────────────────────────────────────────────────────────────────────────────

TEST(MemoryResourceTests, ReadingTheOldArrayOfAGrownContainerStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "deallocated memory is poisoned only under AddressSanitizer: the asan preset";
    Memory::Arena arena{kBlock};
    Memory::ArenaResource inArena{arena};
    std::pmr::vector<std::uint64_t> numbers{{1, 2, 3, 4}, &inArena};
    const std::uint64_t* const oldInArena = numbers.data();
    alignas(std::max_align_t) std::array<std::byte, 1_KiB> storage{};
    Memory::LinearAllocator allocator{storage};
    Memory::LinearResource inBuffer{allocator};
    std::pmr::vector<std::uint64_t> buffered{{1, 2, 3, 4}, &inBuffer};
    const std::uint64_t* const oldInBuffer = buffered.data();

    numbers.reserve(2 * numbers.capacity());
    buffered.reserve(2 * buffered.capacity());
    EXPECT_EQ(readVolatile(numbers.front()), 1U);
    EXPECT_EQ(readVolatile(buffered.front()), 1U);
    EXPECT_DEATH(static_cast<void>(readVolatile(*oldInArena)), "use-after-poison");
    EXPECT_DEATH(static_cast<void>(readVolatile(*oldInBuffer)), "use-after-poison");
}
