#include <NVLib/Utility/Flags.hpp>

#include <gtest/gtest.h>

#include <concepts>
#include <cstdint>
#include <functional>
#include <string_view>
#include <type_traits>
#include <unordered_map>

namespace Utility = NVLib::Utility;

namespace {

    enum class Permission : std::uint8_t { Read = 1, Write = 2, Execute = 4, ReadWrite = 3 };
    NVLIB_ENABLE_FLAGS(Permission)

    /// An enum nested in a class, with the operators written after the class.
    struct Window final {
        enum class Style : std::uint16_t { Border = 1, Resizable = 0x8000 };
    };
    NVLIB_ENABLE_FLAGS(Window::Style)

    /// Up to the last bit of 64.
    enum class Component : std::uint64_t { Position = 1, Last = 1ULL << 63 };
    NVLIB_ENABLE_FLAGS(Component)

    /// An enum that did not ask for the operators.
    enum class Plain : std::uint8_t { A = 1, B = 2 };

    /// Two enums that FlagEnum refuses: the default underlying type is int, which is signed.
    enum class Signed { A = 1 };
    enum Unscoped : std::uint8_t { Loose = 1 };   // NOLINT(cppcoreguidelines-use-enum-class): what is tested

    using Permissions = Utility::Flags<Permission>;

    constexpr std::uint8_t kAll = 7;

    /// The bits of a set given by the caller, to prove that one flag is accepted too.
    constexpr std::uint8_t rawOf(Permissions permissions) { return permissions.raw(); }

    template <typename Left, typename Right>
    concept Combinable = requires(Left left, Right right) { left | right; } || requires(Left left, Right right) { left & right; } ||
                         requires(Left left, Right right) { left ^ right; };

    template <typename Left, typename Right>
    concept Comparable = requires(Left left, Right right) { left == right; };

    template <typename T>
    concept Invertible = requires(T value) { ~value; };

}

// ── Compile time: a set costs no more than its integer, and mixes with nothing else ─────────────

static_assert((Permission::Read | Permission::Write).raw() == 3);
static_assert((Permission::Read | Permission::Write | Permission::Execute).raw() == kAll);
static_assert(std::same_as<decltype(Permission::Read | Permission::Write), Permissions>);
static_assert(std::same_as<decltype(~Permission::Read), Permissions>);

static_assert(sizeof(Permissions) == sizeof(Permission));
static_assert(sizeof(Utility::Flags<Component>) == sizeof(Component));
static_assert(std::is_trivially_copyable_v<Permissions>);

static_assert(Utility::FlagEnum<Permission> && Utility::FlagEnum<Window::Style> && Utility::FlagEnum<Plain>);
static_assert(!Utility::FlagEnum<Signed> && !Utility::FlagEnum<Unscoped> && !Utility::FlagEnum<std::uint8_t>);

static_assert(Combinable<Permission, Permission> && Combinable<Permissions, Permission> && Combinable<Permission, Permissions>);
static_assert(!Combinable<Permission, Window::Style> && !Combinable<Permissions, Window::Style>);
static_assert(!Combinable<Permissions, Utility::Flags<Window::Style>>);
static_assert(!Combinable<Permissions, int> && !Combinable<Permissions, std::uint8_t> && !Combinable<Permission, int>);
static_assert(Comparable<Permissions, Permission> && !Comparable<Permissions, Window::Style> && !Comparable<Permissions, int>);
static_assert(Invertible<Permission> && !Invertible<Plain> && !Combinable<Plain, Plain>);

static_assert(std::convertible_to<Permission, Permissions> && !std::constructible_from<Permissions, std::uint8_t>);
static_assert(std::constructible_from<bool, Permissions> && !std::convertible_to<Permissions, bool>);
static_assert(!std::constructible_from<std::uint8_t, Permissions>);

// ── Flags ───────────────────────────────────────────────────────────────────────────────────────

TEST(UtilityFlagsTests, StartsEmpty)
{
    constexpr Permissions kNone;
    EXPECT_TRUE(kNone.empty());
    EXPECT_FALSE(kNone);
    EXPECT_EQ(kNone.raw(), 0);
    EXPECT_EQ(kNone, Permissions{});
}

TEST(UtilityFlagsTests, HoldsOneFlagOrSeveral)
{
    EXPECT_EQ(rawOf(Permission::Write), 2);
    EXPECT_EQ(rawOf(Permission::Read | Permission::Write), 3);
    EXPECT_EQ(rawOf({Permission::Read, Permission::Execute}), 5);
    EXPECT_EQ(rawOf({}), 0);
    EXPECT_TRUE(Permissions(Permission::Read));
    EXPECT_FALSE(Permissions(Permission::Read).empty());
}

TEST(UtilityFlagsTests, TellsWhetherItHasAllOrOneOfTheFlags)
{
    constexpr Permissions kReadExecute = Permission::Read | Permission::Execute;
    EXPECT_TRUE(kReadExecute.has(Permission::Read));
    EXPECT_FALSE(kReadExecute.has(Permission::Write));
    EXPECT_TRUE(kReadExecute.has(Permission::Read | Permission::Execute));
    EXPECT_FALSE(kReadExecute.has(Permission::Read | Permission::Write));   // one of the two

    EXPECT_TRUE(kReadExecute.hasAny(Permission::Read | Permission::Write));
    EXPECT_TRUE(kReadExecute.hasAny(kReadExecute));
    EXPECT_FALSE(kReadExecute.hasAny(Permission::Write));
}

TEST(UtilityFlagsTests, WantsEveryBitOfAValueOfSeveralBits)
{
    EXPECT_FALSE(Permissions(Permission::Read).has(Permission::ReadWrite));
    EXPECT_TRUE(Permissions(Permission::Read).hasAny(Permission::ReadWrite));
    EXPECT_TRUE((Permission::Read | Permission::Write).has(Permission::ReadWrite));
    EXPECT_EQ(Permission::Read | Permission::Write, Permission::ReadWrite);
}

TEST(UtilityFlagsTests, HasAllOfTheEmptySetButNotAny)
{
    EXPECT_TRUE(Permissions(Permission::Read).has({}));
    EXPECT_FALSE(Permissions(Permission::Read).hasAny({}));
    EXPECT_TRUE(Permissions().has({}));
    EXPECT_FALSE(Permissions().hasAny({}));
    EXPECT_FALSE(Permissions().has(Permission::Read));
}

TEST(UtilityFlagsTests, SetsClearsAndToggles)
{
    Permissions permissions;
    EXPECT_EQ(permissions.set(Permission::Read | Permission::Write), Permission::ReadWrite);
    EXPECT_EQ(permissions.set(Permission::Read), Permission::ReadWrite);   // already there

    EXPECT_EQ(permissions.clear(Permission::Execute), Permission::ReadWrite);   // absent
    EXPECT_EQ(permissions.clear(Permission::Write | Permission::Execute), Permission::Read);

    EXPECT_EQ(permissions.toggle(Permission::ReadWrite), Permission::Write);
    EXPECT_EQ(permissions.toggle(Permission::ReadWrite), Permission::Read);   // twice changes nothing

    EXPECT_EQ(&permissions.set(Permission::Write).clear(Permission::Read).toggle(Permission::Execute), &permissions);
    EXPECT_EQ(permissions, Permission::Write | Permission::Execute);
}

TEST(UtilityFlagsTests, CombinesTwoSets)
{
    constexpr Permissions kReadWrite = Permission::ReadWrite;
    constexpr Permissions kWriteExecute = Permission::Write | Permission::Execute;
    EXPECT_EQ((kReadWrite | kWriteExecute).raw(), kAll);
    EXPECT_EQ(kReadWrite & kWriteExecute, Permission::Write);
    EXPECT_EQ(kReadWrite ^ kWriteExecute, Permission::Read | Permission::Execute);
    EXPECT_NE(kReadWrite, kWriteExecute);

    Permissions permissions = kReadWrite;
    EXPECT_EQ(permissions |= Permission::Execute, kReadWrite | kWriteExecute);
    EXPECT_EQ(permissions &= kWriteExecute, kWriteExecute);
    EXPECT_EQ(permissions ^= Permission::Write, Permission::Execute);
}

TEST(UtilityFlagsTests, RemovesWithTheComplement)
{
    constexpr Permissions kReadWrite = Permission::ReadWrite;
    EXPECT_EQ(kReadWrite & ~Permission::Write, Permission::Read);
    EXPECT_EQ(kReadWrite & ~(Permission::Read | Permission::Write), Permissions());
    EXPECT_EQ((~Permission::Read).raw(), 0xFE);   // every bit of the type, those without a name included
    EXPECT_EQ(~~kReadWrite, kReadWrite);
}

TEST(UtilityFlagsTests, KeepsTheBitsWithoutAName)
{
    constexpr std::uint8_t kUnknown = 0x81;

    const Permissions permissions = Permissions::fromRaw(kUnknown);
    EXPECT_EQ(permissions.raw(), kUnknown);
    EXPECT_TRUE(permissions.has(Permission::Read));
    EXPECT_EQ((permissions | Permission::Write).raw(), kUnknown | 2);
    EXPECT_TRUE(Permissions::fromRaw(kUnknown).clear(Permission::Read));   // 0x80 is left
}

// ── NVLIB_ENABLE_FLAGS ──────────────────────────────────────────────────────────────────────────

TEST(UtilityFlagsTests, WorksForAnEnumInAClass)
{
    constexpr Utility::Flags<Window::Style> kStyle = Window::Style::Border | Window::Style::Resizable;
    EXPECT_EQ(kStyle.raw(), 0x8001);
    EXPECT_EQ(kStyle & ~Window::Style::Border, Window::Style::Resizable);
}

TEST(UtilityFlagsTests, WorksUpToTheLastOf64Bits)
{
    constexpr Utility::Flags<Component> kBoth = Component::Position | Component::Last;
    EXPECT_EQ(kBoth.raw(), 0x8000000000000001);
    EXPECT_EQ(kBoth & ~Component::Position, Component::Last);
    EXPECT_EQ((~Component::Last).raw(), 0x7FFFFFFFFFFFFFFF);
}

TEST(UtilityFlagsTests, WorksWithoutTheMacro)
{
    constexpr Utility::Flags kBoth{Plain::A, Plain::B};   // a Flags<Plain>, deduced
    EXPECT_EQ(kBoth.raw(), 3);
    EXPECT_EQ(kBoth & Plain::A, Plain::A);
}

// ── std::hash ───────────────────────────────────────────────────────────────────────────────────

TEST(UtilityFlagsTests, MakesTheKeyOfAnUnorderedMap)
{
    const std::unordered_map<Permissions, std::string_view> names = {{Permission::Read, "read only"}, {Permission::ReadWrite, "read and write"}};
    EXPECT_EQ(names.at(Permission::Read | Permission::Write), "read and write");
    EXPECT_TRUE(names.contains(Permission::Read));
    EXPECT_FALSE(names.contains(Permission::Execute));
    EXPECT_EQ(std::hash<Permissions>{}(Permission::Write), std::hash<std::uint8_t>{}(2));
}
