#include <NVLib/Utility/StrongType.hpp>

#include <gtest/gtest.h>

#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <ranges>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Utility = NVLib::Utility;

namespace {

    // The tags are never defined: a strong type only names them.
    using UserId = Utility::StrongType<std::uint64_t, struct UserTag>;
    using OrderId = Utility::StrongType<std::uint64_t, struct OrderTag>;
    using UserName = Utility::StrongType<std::string, struct UserNameTag>;

    /// A value that compares, but has no order and no `std::hash`.
    struct Point final {
        int x = 0;
        int y = 0;
        bool operator==(const Point&) const = default;
    };
    using PointId = Utility::StrongType<Point, struct PointTag>;

    constexpr UserId kAlice{42};
    constexpr UserId kBob{7};
    constexpr UserId kDefaultInitialized;   // without braces: 0 only because the value is initialized inside

    template <typename T>
    concept Hashable = requires(const T& value) { std::hash<T>{}(value); };

    template <typename T>
    concept Arithmetic = requires(T value) { value + value; } || requires(T value) { value - value; } || requires(T value) { value * 2; } ||
                         requires(T value) { ++value; };

}

// ── Compile time: no cost, nothing implicit, compared and ordered like the value ─────────────────

static_assert(sizeof(UserId) == sizeof(std::uint64_t) && std::is_trivially_copyable_v<UserId>);
static_assert(std::is_nothrow_constructible_v<UserId, std::uint64_t> && std::is_nothrow_constructible_v<UserName, std::string>);

static_assert(UserId{}.raw() == 0 && UserId{} == UserId{0} && kDefaultInitialized.raw() == 0);
static_assert(UserId{1} == UserId{1} && UserId{1} != UserId{2});
static_assert(UserId{1} < UserId{2} && UserId{2} >= UserId{2} && (UserId{1} <=> UserId{2}) == std::strong_ordering::less);
static_assert(UserName{"ann"} < UserName{"bob"} && UserName{}.raw().empty());
static_assert(std::same_as<decltype(UserName{}.raw()), const std::string&> && std::same_as<UserId::Raw, std::uint64_t>);

static_assert(std::constructible_from<UserId, std::uint64_t> && !std::convertible_to<std::uint64_t, UserId>);
static_assert(!std::convertible_to<UserId, std::uint64_t> && !std::constructible_from<std::uint64_t, UserId>);
static_assert(!std::convertible_to<UserId, OrderId> && !std::constructible_from<OrderId, UserId>);
static_assert(!std::equality_comparable_with<UserId, OrderId> && !std::equality_comparable_with<UserId, std::uint64_t>);
static_assert(!std::convertible_to<const char*, UserName> && !std::convertible_to<UserName, std::string>);
static_assert(!Arithmetic<UserId>);

static_assert(std::regular<UserId> && std::totally_ordered<UserId> && std::totally_ordered<UserName>);
static_assert(std::equality_comparable<PointId> && !std::totally_ordered<PointId> && !std::three_way_comparable<PointId>);
static_assert(Hashable<UserId> && Hashable<UserName> && !Hashable<PointId>);

// ── StrongType ──────────────────────────────────────────────────────────────────────────────────

TEST(UtilityStrongTypeTests, IsAKeyOfAnUnorderedMapAndOfAMap)
{
    const std::unordered_map<UserId, UserName> names = {{kAlice, UserName{"alice"}}, {kBob, UserName{"bob"}}};
    ASSERT_TRUE(names.contains(kAlice));
    EXPECT_EQ(names.find(kAlice)->second, UserName{"alice"});
    EXPECT_FALSE(names.contains(UserId{1}));

    const std::map<OrderId, UserId> owners = {{OrderId{2}, kAlice}, {OrderId{1}, kBob}};
    EXPECT_EQ(std::ranges::to<std::vector>(std::views::keys(owners)), (std::vector{OrderId{1}, OrderId{2}}));
}

TEST(UtilityStrongTypeTests, HashesLikeItsValue)
{
    EXPECT_EQ(std::hash<UserId>{}(kAlice), std::hash<std::uint64_t>{}(kAlice.raw()));
    EXPECT_EQ(std::hash<UserName>{}(UserName{"alice"}), std::hash<std::string>{}("alice"));
}

TEST(UtilityStrongTypeTests, HoldsAStringMovedInWithoutACopy)
{
    constexpr std::size_t kLength = 100;   // longer than the small-string buffer, so the text is on the heap
    std::string text(kLength, 'x');
    const auto buffer = std::bit_cast<std::uintptr_t>(text.data());

    const UserName name{std::move(text)};
    EXPECT_EQ(std::bit_cast<std::uintptr_t>(name.raw().data()), buffer);
}

TEST(UtilityStrongTypeTests, CopiesAssignsAndComparesLikeItsValue)
{
    UserId user{1};
    const UserId copy = user;
    user = UserId{2};
    EXPECT_EQ(copy, UserId{1});
    EXPECT_EQ(user, UserId{2});
    EXPECT_LT(copy, user);

    EXPECT_EQ(PointId(Point{.x = 1, .y = 2}), PointId(Point{.x = 1, .y = 2}));
    EXPECT_NE(PointId(Point{.x = 1, .y = 2}), PointId{});
}
