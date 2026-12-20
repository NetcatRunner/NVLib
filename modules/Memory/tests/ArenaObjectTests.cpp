#include <NVLib/Memory/ArenaObject.hpp>

#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Memory = NVLib::Memory;

namespace {

    struct Point final {
        int x;
        int y;
    };

    /// An aggregate with a member that owns memory: its destructor frees it.
    struct Named final {
        std::string name;
        int id;
    };

}

// ── Compile time: a destructor that does nothing, not a reference ───────────────────────────────

static_assert(Memory::ArenaObject<int> && Memory::ArenaObject<const int> && Memory::ArenaObject<int*>);
static_assert(Memory::ArenaObject<Point> && Memory::ArenaObject<std::array<Point, 4>> && Memory::ArenaObject<std::string_view>);
static_assert(!Memory::ArenaObject<std::string> && !Memory::ArenaObject<std::vector<int>> && !Memory::ArenaObject<std::unique_ptr<int>>);
static_assert(!Memory::ArenaObject<Named>);
static_assert(!Memory::ArenaObject<int&> && !Memory::ArenaObject<const int&> && !Memory::ArenaObject<int&&> && !Memory::ArenaObject<void>);

// ── ArenaObject ─────────────────────────────────────────────────────────────────────────────────

TEST(MemoryArenaObjectTests, AcceptsOnlyTypesWhoseDestructorDoesNothing)
{
    EXPECT_TRUE(Memory::ArenaObject<Point>);
    EXPECT_TRUE(Memory::ArenaObject<std::string_view>);
    EXPECT_FALSE(Memory::ArenaObject<Named>);
    EXPECT_FALSE(Memory::ArenaObject<int&>);
}
