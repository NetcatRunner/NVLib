#include <NVLib/Memory/Pool.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <print>
#include <random>
#include <ratio>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace Memory = NVLib::Memory;

namespace {

    // The death tests of the destructor and of reserve() need assert(); those of a destroyed object need AddressSanitizer.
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

    constexpr std::size_t kCacheLine = 64;
    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
    constexpr auto kLargestSize = static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max());
    constexpr std::size_t kWrapsAround = (kMaxSize / sizeof(std::uint64_t)) + 2;   // times 8 bytes: wraps around to 8
    constexpr int kAnswer = 42;

    struct Point final {
        int x;
        int y;
    };

    struct alignas(kCacheLine) CacheLine final {
        int value;
    };

    /// 12 bytes aligned on 4: a size that is not a multiple of the alignment of a link.
    struct Rgb final {
        explicit Rgb(std::uint8_t value) noexcept : channels{value, value, value} {}
        bool operator==(const Rgb&) const = default;
        std::array<std::uint32_t, 3> channels;
    };

    /// A type without a default constructor.
    struct Celsius final {
        explicit Celsius(int degrees) noexcept : value(degrees) {}
        int value;
    };

    /// A type that neither copies nor moves.
    struct Pinned final {
        explicit Pinned(int number) noexcept : value(number) {}
        Pinned(const Pinned&) = delete;
        Pinned& operator=(const Pinned&) = delete;
        ~Pinned() = default;
        int value;
    };

    /// The constructions and destructions of Counted objects.
    struct Counts final {
        int constructed = 0;
        int destroyed = 0;
    };

    /// A type that counts its constructions and destructions.
    class Counted final {
    public:
        explicit Counted(Counts& counts) noexcept : _counts(counts) { ++_counts.constructed; }
        Counted(const Counted&) = delete;
        Counted& operator=(const Counted&) = delete;
        ~Counted() { ++_counts.destroyed; }

    private:
        Counts& _counts;
    };

    /// A type whose constructor throws std::invalid_argument for a negative value.
    struct Fragile final {
        explicit Fragile(int number) : value(number)
        {
            if (number < 0)
                throw std::invalid_argument{"a negative value"};
        }
        int value;
    };

    template <typename T>
    concept PoolOf = requires { typename Memory::Pool<T>; };

    template <typename T, typename... Args>
    concept Creatable = requires(Memory::Pool<T>& pool, Args... arguments) { pool.create(arguments...); };

    template <typename T, typename... Args>
    concept UniqueCreatable = requires(Memory::Pool<T>& pool, Args... arguments) { pool.makeUnique(arguments...); };

    /// The address of `pointer`, to check its alignment.
    std::uintptr_t addressOf(const void* pointer)
    {
        return std::bit_cast<std::uintptr_t>(pointer);
    }

    /// Reads `value` through a volatile read, which the optimizer cannot drop: AddressSanitizer sees it, and a constant
    /// read this way is no longer a constant.
    template <typename T>
    T readVolatile(const T& value)
    {
        return *static_cast<const volatile T*>(&value);
    }

    /// Creates objects numbered by their index, destroys every other one, and checks that the links written in the free
    /// slots leave their neighbours intact.
    template <typename T>
    void expectIntactBesideFreeSlots()
    {
        constexpr std::size_t kCount = 100;
        Memory::Pool<T> pool{kCount};
        std::vector<T*> objects;
        objects.reserve(kCount);
        for (std::size_t index = 0; index < kCount; ++index)
            objects.push_back(pool.create(static_cast<std::uint8_t>(index)));
        EXPECT_EQ(std::set<const T*>(objects.begin(), objects.end()).size(), kCount);

        for (std::size_t index = 0; index < kCount; index += 2)
            pool.destroy(std::exchange(objects[index], nullptr));
        for (std::size_t index = 1; index < kCount; index += 2)
            EXPECT_EQ(*objects[index], T{static_cast<std::uint8_t>(index)});
        for (T* const object : objects)
            pool.destroy(object);
    }

    /// Destroys `objects` in `pool`: a pool must be empty when it dies.
    template <typename T>
    void destroyAll(Memory::Pool<T>& pool, const std::vector<T*>& objects)
    {
        for (T* const object : objects)
            pool.destroy(object);
    }

}

// ── Compile time: neither copied nor moved, any object type, create() never noexcept ────────────

static_assert(!std::is_copy_constructible_v<Memory::Pool<int>> && !std::is_copy_assignable_v<Memory::Pool<int>>);
static_assert(!std::is_move_constructible_v<Memory::Pool<int>> && !std::is_move_assignable_v<Memory::Pool<int>>);
static_assert(std::is_nothrow_default_constructible_v<Memory::Pool<int>> && !std::is_convertible_v<std::size_t, Memory::Pool<int>>);
static_assert(Memory::Pool<int>::kDefaultChunkSize == 64);   // NOLINT(readability-magic-numbers): the documented default
static_assert(PoolOf<int> && PoolOf<std::string> && PoolOf<Pinned> && PoolOf<CacheLine> && PoolOf<int*>);
static_assert(!PoolOf<void> && !PoolOf<int&> && !PoolOf<int()> && !PoolOf<const int> && !PoolOf<volatile int>);
static_assert(!PoolOf<int[2]> && !PoolOf<int[]>);   // NOLINT(cppcoreguidelines-avoid-c-arrays,modernize-avoid-c-arrays): what a pool refuses
static_assert(std::same_as<Memory::Pool<int>::Pointer, std::unique_ptr<int, Memory::Pool<int>::Deleter>>);
static_assert(std::is_nothrow_default_constructible_v<Memory::Pool<int>::Pointer>);   // an empty Pointer
static_assert(Creatable<int> && Creatable<Point, int, int> && Creatable<Celsius, int> && Creatable<Pinned, int>);
static_assert(!Creatable<Celsius> && !Creatable<Pinned, Pinned> && !Creatable<int, std::string>);
static_assert(UniqueCreatable<int> && UniqueCreatable<Celsius, int> && !UniqueCreatable<Celsius>);
static_assert(std::same_as<decltype(std::declval<Memory::Pool<int>&>().create()), int*>);
static_assert(std::same_as<decltype(std::declval<Memory::Pool<int>&>().makeUnique()), Memory::Pool<int>::Pointer>);
static_assert(!noexcept(std::declval<Memory::Pool<int>&>().create()) && !noexcept(std::declval<Memory::Pool<int>&>().makeUnique()));
static_assert(!noexcept(std::declval<Memory::Pool<int>&>().reserve(1)) && noexcept(std::declval<Memory::Pool<int>&>().destroy(nullptr)));
static_assert(noexcept(std::declval<const Memory::Pool<int>&>().size()) && noexcept(std::declval<const Memory::Pool<int>&>().capacity()));

// ── create() and destroy() ──────────────────────────────────────────────────────────────────────

TEST(MemoryPoolTests, RecyclesTheSlotsOfHalfOfAThousandObjectsAndKeepsTheOthersIntact)
{
    constexpr std::size_t kCount = 1000;
    Memory::Pool<int> pool;
    std::vector<int*> objects;
    objects.reserve(kCount);
    for (std::size_t index = 0; index < kCount; ++index)
        objects.push_back(pool.create(static_cast<int>(index)));
    EXPECT_EQ(pool.capacity(), 16 * Memory::Pool<int>::kDefaultChunkSize);

    for (std::size_t index = 0; index < kCount; index += 2)
        pool.destroy(objects[index]);
    EXPECT_EQ(pool.size(), kCount / 2);
    for (std::size_t index = 0; index < kCount; index += 2)
        objects[index] = pool.create(-static_cast<int>(index));

    EXPECT_EQ(pool.size(), kCount);
    EXPECT_EQ(pool.capacity(), 16 * Memory::Pool<int>::kDefaultChunkSize);
    for (std::size_t index = 0; index < kCount; ++index)
        EXPECT_EQ(*objects[index], index % 2 == 0 ? -static_cast<int>(index) : static_cast<int>(index));
    destroyAll(pool, objects);
}

TEST(MemoryPoolTests, CallsOneDestructorForEachConstructor)
{
    Counts counts;
    {
        Memory::Pool<Counted> pool{2};
        Counted* const first = pool.create(counts);
        Counted* const second = pool.create(counts);
        static_cast<void>(pool.makeUnique(counts));   // destroyed at once
        EXPECT_EQ(counts.constructed, 3);
        EXPECT_EQ(counts.destroyed, 1);

        pool.destroy(first);
        EXPECT_EQ(counts.destroyed, 2);
        Memory::Pool<Counted>::Pointer fourth = pool.makeUnique(counts);
        Memory::Pool<Counted>::Pointer fifth = pool.makeUnique(counts);
        fourth = std::move(fifth);   // destroys the fourth
        EXPECT_EQ(counts.destroyed, 3);
        fourth.reset();
        pool.destroy(second);
        EXPECT_EQ(pool.size(), 0U);
    }
    EXPECT_EQ(counts.constructed, 5);
    EXPECT_EQ(counts.destroyed, 5);
}

TEST(MemoryPoolTests, CreatesAnObjectFromItsArgumentsOrValueInitialized)
{
    Memory::Pool<int> numbers;
    int* const answer = numbers.create(kAnswer);
    EXPECT_EQ(*answer, kAnswer);
    numbers.destroy(answer);
    int* const zero = numbers.create();   // the slot of the answer, which held a link meanwhile
    EXPECT_EQ(zero, answer);
    EXPECT_EQ(*zero, 0);
    numbers.destroy(zero);

    Memory::Pool<Point> points;
    Point* const point = points.create(1, 2);
    EXPECT_EQ(point->x, 1);
    EXPECT_EQ(point->y, 2);
    points.destroy(point);

    Memory::Pool<Celsius> temperatures;
    Celsius* const temperature = temperatures.create(kAnswer);
    EXPECT_EQ(temperature->value, kAnswer);
    temperatures.destroy(temperature);
}

TEST(MemoryPoolTests, CreatesATypeThatNeitherCopiesNorMoves)
{
    static_assert(!std::is_copy_constructible_v<Pinned> && !std::is_move_constructible_v<Pinned>);
    Memory::Pool<Pinned> pool;
    Pinned* const created = pool.create(kAnswer);
    const Memory::Pool<Pinned>::Pointer unique = pool.makeUnique(kAnswer + 1);
    EXPECT_EQ(created->value, kAnswer);
    EXPECT_EQ(unique->value, kAnswer + 1);
    pool.destroy(created);
}

TEST(MemoryPoolTests, KeepsObjectsOfOneByteOrOfAnOddSizeIntactBesideFreeSlots)
{
    expectIntactBesideFreeSlots<std::uint8_t>();
    expectIntactBesideFreeSlots<Rgb>();
}

TEST(MemoryPoolTests, AlignsATypeAlignedOn64Bytes)
{
    constexpr std::size_t kCount = 10;   // over 4 chunks
    Memory::Pool<CacheLine> pool{3};
    std::vector<CacheLine*> objects;
    objects.reserve(kCount);
    for (std::size_t index = 0; index < kCount; ++index)
        objects.push_back(pool.create(static_cast<int>(index)));
    const Memory::Pool<CacheLine>::Pointer unique = pool.makeUnique(kAnswer);

    for (std::size_t index = 0; index < kCount; ++index) {
        EXPECT_EQ(addressOf(objects[index]) % kCacheLine, 0U);
        EXPECT_EQ(objects[index]->value, static_cast<int>(index));
    }
    EXPECT_EQ(addressOf(unique.get()) % kCacheLine, 0U);
    EXPECT_EQ(unique->value, kAnswer);
    destroyAll(pool, objects);
}

TEST(MemoryPoolTests, TheNextCreationTakesTheSlotOfTheLastDestroyedObject)
{
    Memory::Pool<int> pool;
    int* const first = pool.create(1);
    int* const second = pool.create(2);
    int* const third = pool.create(3);

    pool.destroy(first);
    pool.destroy(third);
    int* const fourth = pool.create(4);
    int* const fifth = pool.create(5);
    EXPECT_EQ(fourth, third);
    EXPECT_EQ(fifth, first);
    EXPECT_EQ(*second, 2);
    destroyAll(pool, {second, fourth, fifth});
}

TEST(MemoryPoolTests, DestroyingNullptrDoesNothing)
{
    Memory::Pool<int> pool;
    int* const answer = pool.create(kAnswer);
    pool.destroy(nullptr);
    EXPECT_EQ(pool.size(), 1U);
    EXPECT_EQ(pool.capacity(), Memory::Pool<int>::kDefaultChunkSize);
    EXPECT_EQ(*answer, kAnswer);

    const Memory::Pool<int>::Pointer empty;
    EXPECT_EQ(empty, nullptr);
    EXPECT_EQ(empty.get_deleter().pool, nullptr);
    pool.destroy(answer);
}

TEST(MemoryPoolTests, AConstructorThatThrowsLeavesItsSlotFree)
{
    Memory::Pool<Fragile> pool{2};
    Fragile* const first = pool.create(1);

    EXPECT_THROW(static_cast<void>(pool.create(-1)), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(pool.makeUnique(-1)), std::invalid_argument);
    EXPECT_EQ(pool.size(), 1U);
    Fragile* const second = pool.create(2);   // the slot the constructor left: no growth
    EXPECT_EQ(pool.capacity(), 2U);
    EXPECT_EQ(first->value, 1);
    EXPECT_EQ(second->value, 2);
    destroyAll(pool, {first, second});
}

// ── makeUnique() ────────────────────────────────────────────────────────────────────────────────

TEST(MemoryPoolTests, MakeUniqueGivesItsObjectBackAtTheEndOfTheScope)
{
    Memory::Pool<int> pool;
    const int* address = nullptr;
    {
        const Memory::Pool<int>::Pointer answer = pool.makeUnique(kAnswer);
        EXPECT_EQ(*answer, kAnswer);
        EXPECT_EQ(answer.get_deleter().pool, &pool);
        EXPECT_EQ(pool.size(), 1U);
        address = answer.get();
    }
    EXPECT_EQ(pool.size(), 0U);
    int* const next = pool.create();
    EXPECT_EQ(next, address);   // its slot is free again
    pool.destroy(next);
}

// ── Capacity ────────────────────────────────────────────────────────────────────────────────────

TEST(MemoryPoolTests, AllocatesNothingBeforeTheFirstObject)
{
    Memory::Pool<int> pool;
    EXPECT_EQ(pool.size(), 0U);
    EXPECT_EQ(pool.capacity(), 0U);
    pool.reserve(0);
    EXPECT_EQ(pool.capacity(), 0U);
}

TEST(MemoryPoolTests, GrowsByAChunkWhenNoSlotIsFree)
{
    Memory::Pool<int> pool{3};
    std::vector<int*> objects{pool.create()};
    EXPECT_EQ(pool.capacity(), 3U);
    objects.push_back(pool.create());
    objects.push_back(pool.create());
    EXPECT_EQ(pool.capacity(), 3U);
    objects.push_back(pool.create());
    EXPECT_EQ(pool.capacity(), 6U);
    EXPECT_EQ(pool.size(), 4U);
    destroyAll(pool, objects);
}

TEST(MemoryPoolTests, AChunkSizeOfZeroIsOne)
{
    Memory::Pool<int> pool{0};
    std::vector<int*> objects{pool.create()};
    EXPECT_EQ(pool.capacity(), 1U);
    objects.push_back(pool.create());
    EXPECT_EQ(pool.capacity(), 2U);
    destroyAll(pool, objects);
}

TEST(MemoryPoolTests, ReserveThenAsManyObjectsGrowsOnlyOnce)
{
    constexpr std::size_t kCount = 100;
    Memory::Pool<int> pool;
    pool.reserve(kCount);
    EXPECT_EQ(pool.capacity(), kCount);

    std::vector<int*> objects;
    objects.reserve(kCount + 1);
    for (std::size_t index = 0; index < kCount; ++index)
        objects.push_back(pool.create());
    EXPECT_EQ(pool.capacity(), kCount);
    objects.push_back(pool.create());   // the next chunk
    EXPECT_EQ(pool.capacity(), kCount + Memory::Pool<int>::kDefaultChunkSize);
    destroyAll(pool, objects);
}

TEST(MemoryPoolTests, ReserveAddsOnlyTheMissingSlots)
{
    constexpr std::size_t kCount = 100;
    Memory::Pool<int> pool;
    int* const answer = pool.create(kAnswer);
    pool.reserve(kCount);
    EXPECT_EQ(pool.capacity(), kCount);
    pool.reserve(kCount);
    pool.reserve(kCount / 2);
    EXPECT_EQ(pool.capacity(), kCount);
    EXPECT_EQ(*answer, kAnswer);
    pool.destroy(answer);
}

TEST(MemoryPoolTests, AReserveWhoseSizeOverflowsIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    Memory::Pool<std::uint64_t> pool;
    EXPECT_DEATH(pool.reserve(kMaxSize), "the size overflows");
    EXPECT_DEATH(pool.reserve((kLargestSize / sizeof(std::uint64_t)) + 1), "the size overflows");
    EXPECT_DEATH(pool.reserve(kWrapsAround), "the size overflows");
}

TEST(MemoryPoolTests, WithoutAssertsAReserveWhoseSizeOverflowsIsStdBadAlloc)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() stops this reserve() in this build";
    if (kAddressSanitizer)
        GTEST_SKIP() << "AddressSanitizer stops the program instead of throwing std::bad_alloc";
    Memory::Pool<std::uint64_t> pool;
    EXPECT_THROW(pool.reserve(readVolatile(kMaxSize)), std::bad_alloc);
    EXPECT_THROW(pool.reserve(readVolatile(kWrapsAround)), std::bad_alloc);
    EXPECT_EQ(pool.capacity(), 0U);
}

TEST(MemoryPoolTests, MemoryTheSystemCannotGiveIsStdBadAllocAndChangesNothing)
{
    if (kAddressSanitizer)
        GTEST_SKIP() << "AddressSanitizer stops the program instead of throwing std::bad_alloc";
    Memory::Pool<std::uint64_t> pool;
    std::uint64_t* const answer = pool.create(kAnswer);
    constexpr std::size_t kLargestCount = Memory::Pool<std::uint64_t>::kDefaultChunkSize + (kLargestSize / sizeof(std::uint64_t));
    EXPECT_THROW(pool.reserve(readVolatile(kLargestCount)), std::bad_alloc);   // the most whose size fits
    EXPECT_EQ(pool.size(), 1U);
    EXPECT_EQ(pool.capacity(), Memory::Pool<std::uint64_t>::kDefaultChunkSize);
    EXPECT_EQ(*answer, kAnswer);
    pool.destroy(answer);

    Memory::Pool<std::uint64_t> huge{readVolatile(kMaxSize)};   // chunks the system cannot give
    EXPECT_THROW(static_cast<void>(huge.create()), std::bad_alloc);
    EXPECT_EQ(huge.size(), 0U);
    EXPECT_EQ(huge.capacity(), 0U);
    Memory::Pool<std::uint64_t> wrapped{readVolatile(kWrapsAround)};
    EXPECT_THROW(static_cast<void>(wrapped.create()), std::bad_alloc);
    EXPECT_EQ(wrapped.capacity(), 0U);
}

// ── Lifetime ────────────────────────────────────────────────────────────────────────────────────

TEST(MemoryPoolTests, APoolDestroyedWithLivingObjectsIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(
        {
            Memory::Pool<int> pool;
            static_cast<void>(pool.create());
        },
        "objects are still alive");
}

TEST(MemoryPoolTests, WithoutAssertsAPoolDestroyedWithLivingObjectsNeverCallsTheirDestructors)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() stops this pool in this build";
    Counts counts;
    {
        Memory::Pool<Counted> pool;
        static_cast<void>(pool.create(counts));
    }
    EXPECT_EQ(counts.constructed, 1);
    EXPECT_EQ(counts.destroyed, 0);
}

// ── AddressSanitizer ────────────────────────────────────────────────────────────────────────────

TEST(MemoryPoolTests, ReadingADestroyedObjectStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "a free slot is poisoned only under AddressSanitizer: the asan preset";
    Memory::Pool<int> pool;
    int* const living = pool.create(kAnswer);
    int* const destroyed = pool.create(kAnswer);
    const int* released = nullptr;
    {
        const Memory::Pool<int>::Pointer answer = pool.makeUnique(kAnswer);
        released = answer.get();
    }
    pool.destroy(destroyed);

    EXPECT_EQ(readVolatile(*living), kAnswer);
    EXPECT_DEATH(static_cast<void>(readVolatile(*destroyed)), "use-after-poison");
    EXPECT_DEATH(static_cast<void>(readVolatile(*released)), "use-after-poison");
    pool.destroy(living);
}

TEST(MemoryPoolTests, ReadingASlotNotHandedOutStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "a free slot is poisoned only under AddressSanitizer: the asan preset";
    Memory::Pool<std::uint64_t> pool{2};
    std::uint64_t* const first = pool.create(kAnswer);
    const std::span<const std::uint64_t> chunk{first, 2};   // slots of 8 bytes, handed out in address order

    EXPECT_EQ(readVolatile(chunk[0]), static_cast<std::uint64_t>(kAnswer));
    EXPECT_DEATH(static_cast<void>(readVolatile(chunk[1])), "use-after-poison");
    pool.destroy(first);
}

TEST(MemoryPoolTests, DestroyingAnObjectTwiceStopsTheProgram)
{
    if (!kAddressSanitizer)
        GTEST_SKIP() << "a free slot is poisoned only under AddressSanitizer: the asan preset";
    Memory::Pool<int> pool;
    int* const answer = pool.create(kAnswer);
    pool.destroy(answer);
    EXPECT_DEATH(pool.destroy(answer), "use-after-poison");
}

// ── Speed ───────────────────────────────────────────────────────────────────────────────────────

namespace {

    constexpr std::size_t kLiving = 100'000;
    constexpr std::size_t kRounds = 20;   // each destroys half of the living objects at random, then creates as many
    constexpr std::size_t kWalks = 10;

    /// A particle: 32 bytes.
    struct Particle final {
        explicit Particle(std::uint32_t number) noexcept : id(number) {}

        std::array<float, 3> position{};
        std::array<float, 3> velocity{};
        float life = 1.0F;
        std::uint32_t id;
    };

    /// Nanoseconds per object.
    struct Timings final {
        double replacement;   // a destruction and a creation
        double walk;          // a visit in a walk over the living objects
    };

    /// For each round, the index of each object to destroy among those still alive, from a fixed seed.
    std::vector<std::size_t> randomIndexes()
    {
        constexpr std::uint_fast32_t kSeed = 2026;
        std::minstd_rand engine{kSeed};
        std::vector<std::size_t> indexes;
        indexes.reserve(kRounds * (kLiving / 2));
        for (std::size_t round = 0; round < kRounds; ++round)
            for (std::size_t living = kLiving; living > kLiving / 2; --living)
                indexes.push_back(engine() % living);
        return indexes;
    }

    /// The best of several runs over `kLiving` objects from `create(id)`: `kRounds` rounds that `destroy()` half of them at
    /// random and create as many, then `kWalks` walks over them.
    template <typename Create, typename Destroy>
    Timings measure(Create create, Destroy destroy)
    {
        constexpr int kRuns = 5;
        constexpr std::size_t kHalf = kLiving / 2;
        using Nanoseconds = std::chrono::duration<double, std::nano>;
        const std::vector<std::size_t> indexes = randomIndexes();
        std::vector<Particle*> living;
        living.reserve(kLiving);
        std::uint64_t sum = 0;
        auto replacements = Nanoseconds::max();
        auto walks = Nanoseconds::max();
        for (int run = 0; run < kRuns; ++run) {
            std::uint32_t id = 0;
            while (living.size() < kLiving)
                living.push_back(create(id++));
            const auto start = std::chrono::steady_clock::now();
            for (std::size_t round = 0; round < kRounds; ++round) {
                for (const std::size_t victim : std::span{indexes}.subspan(round * kHalf, kHalf)) {
                    destroy(living[victim]);
                    living[victim] = living.back();
                    living.pop_back();
                }
                while (living.size() < kLiving)
                    living.push_back(create(id++));
            }
            const auto replaced = std::chrono::steady_clock::now();
            for (std::size_t walk = 0; walk < kWalks; ++walk)
                for (const Particle* const particle : living)
                    sum += particle->id;
            const auto walked = std::chrono::steady_clock::now();
            replacements = std::min<Nanoseconds>(replacements, replaced - start);
            walks = std::min<Nanoseconds>(walks, walked - replaced);
            std::ranges::for_each(living, destroy);
            living.clear();
        }
        EXPECT_NE(sum, 0U);   // the walks are used, so they run
        return {.replacement = replacements.count() / static_cast<double>(kRounds * kHalf),
                .walk = walks.count() / static_cast<double>(kWalks * kLiving)};
    }

}

// build/release/bin/NVLibMemoryTests --gtest_also_run_disabled_tests --gtest_filter='*DISABLED_*'
TEST(MemoryPoolTests, DISABLED_MeasuresRandomReplacementsAndWalksAgainstPmrAndNew)
{
    Memory::Pool<Particle> pool;
    std::pmr::unsynchronized_pool_resource resource;
    std::pmr::polymorphic_allocator<Particle> allocator{&resource};
    const Timings fromPool = measure([&](std::uint32_t id) { return pool.create(id); }, [&](Particle* particle) { pool.destroy(particle); });
    const Timings fromResource = measure([&](std::uint32_t id) { return allocator.new_object<Particle>(id); },
                                         [&](Particle* particle) { allocator.delete_object(particle); });
    const Timings fromNew = measure([](std::uint32_t id) { return new Particle{id}; }, [](const Particle* particle) { delete particle; });

    std::println("{} living particles of {} bytes, {} rounds that replace half of them at random, then {} walks, per object:", kLiving,
                 sizeof(Particle), kRounds, kWalks);
    std::println("{:<32} {:>14} {:>10}", "", "replacement", "walk");
    std::println("{:<32} {:>11.2f} ns {:>7.2f} ns", "Memory::Pool", fromPool.replacement, fromPool.walk);
    std::println("{:<32} {:>11.2f} ns {:>7.2f} ns", "unsynchronized_pool_resource", fromResource.replacement, fromResource.walk);
    std::println("{:<32} {:>11.2f} ns {:>7.2f} ns", "new and delete", fromNew.replacement, fromNew.walk);
}
