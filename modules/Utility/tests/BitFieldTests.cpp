#include <NVLib/Utility/BitField.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <limits>
#include <tuple>
#include <vector>

namespace Utility = NVLib::Utility;

namespace {

    // The death tests need assert(); without it, a value that does not fit is cut to its field.
#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif

    // NOLINTBEGIN(readability-magic-numbers): a layout is its numbers, and naming each one adds nothing

    enum class RenderLayer : std::uint8_t { Background, Opaque, Transparent, Overlay };

    // The sort key of a renderer: layer, then material, then depth.
    using Depth = Utility::BitField<std::uint64_t, 0, 24>;
    using Material = Utility::BitField<std::uint64_t, Depth::kEnd, 24>;
    using Layer = Utility::BitField<std::uint64_t, Material::kEnd, 8, RenderLayer>;

    // An entity identifier: an index, a generation and a flag in 32 bits.
    using Index = Utility::BitField<std::uint32_t, 0, 20>;
    using Generation = Utility::BitField<std::uint32_t, Index::kEnd, 11, std::uint16_t>;
    using Alive = Utility::BitField<std::uint32_t, Generation::kEnd, 1, bool>;

    using Whole = Utility::BitField<std::uint16_t, 0, 16>;

    constexpr std::uint32_t kLargestDepth = 0xFFFFFF;

    // NOLINTEND(readability-magic-numbers)

    /// The key of a draw, built field by field.
    std::uint64_t keyOf(RenderLayer layer, std::uint64_t material, std::uint64_t depth)
    {
        return Layer::with(Material::with(Depth::with(0, depth), material), layer);
    }

    template <typename Storage, unsigned Offset, unsigned Width, typename Value = Storage>
    concept ValidField = requires { typename Utility::BitField<Storage, Offset, Width, Value>; };

}

// ── Compile time: the layout is in the types ────────────────────────────────────────────────────

// NOLINTBEGIN(readability-magic-numbers): the layouts above, checked bit by bit

static_assert(Depth::kOffset == 0 && Depth::kWidth == 24 && Depth::kEnd == 24 && Depth::kMax == kLargestDepth && Depth::kMask == kLargestDepth);
static_assert(Material::kEnd == 48 && Material::kMask == 0xFFFFFF000000);
static_assert(Layer::kEnd == 56 && Layer::kMax == 0xFF && Layer::kMask == 0xFF000000000000);
static_assert((Depth::kMask & Material::kMask) == 0 && (Material::kMask & Layer::kMask) == 0);
static_assert(Alive::kEnd == 32 && Alive::kMask == 0x80000000 && Alive::kMax == 1);
static_assert(Whole::kMask == 0xFFFF && Whole::kMax == 0xFFFF);

static_assert(Layer::get(Layer::with(0, RenderLayer::Overlay)) == RenderLayer::Overlay);
static_assert(Alive::get(Alive::with(0, true)) && !Alive::get(Alive::with(0xFFFFFFFF, false)));

static_assert(ValidField<std::uint8_t, 0, 8> && ValidField<std::uint8_t, 7, 1, bool> && ValidField<std::uint64_t, 63, 1>);
static_assert(!ValidField<std::uint8_t, 0, 9> && !ValidField<std::uint8_t, 7, 2> && !ValidField<std::uint8_t, 8, 1>);
static_assert(!ValidField<std::uint8_t, 0, 0> && !ValidField<int, 0, 4> && !ValidField<bool, 0, 1>);
static_assert(!ValidField<std::uint32_t, std::numeric_limits<unsigned>::max(), 2>);   // Offset + Width wraps to 1
static_assert(!ValidField<std::uint32_t, 0, 8, float> && !ValidField<std::uint32_t, 0, 8, int>);
static_assert(!ValidField<std::uint32_t, 0, 2, bool> && !ValidField<std::uint32_t, 0, 9, RenderLayer>);   // wider than the value

// NOLINTEND(readability-magic-numbers)

// ── BitField ────────────────────────────────────────────────────────────────────────────────────

TEST(UtilityBitFieldTests, WritesAndReadsEachFieldWithoutTouchingTheOthers)
{
    constexpr std::uint64_t kMaterial = 0xABCDEF;
    constexpr std::uint64_t kDepth = 0x123456;

    const std::uint64_t key = keyOf(RenderLayer::Transparent, kMaterial, kDepth);
    EXPECT_EQ(key, 0x02ABCDEF123456U);
    EXPECT_EQ(Layer::get(key), RenderLayer::Transparent);
    EXPECT_EQ(Material::get(key), kMaterial);
    EXPECT_EQ(Depth::get(key), kDepth);

    const std::uint64_t other = Depth::with(Layer::with(Material::with(0, kMaterial), RenderLayer::Transparent), kDepth);
    EXPECT_EQ(other, key);   // in another order

    const std::uint64_t moved = Material::with(key, 0);
    EXPECT_EQ(Layer::get(moved), RenderLayer::Transparent);
    EXPECT_EQ(Material::get(moved), 0U);
    EXPECT_EQ(Depth::get(moved), kDepth);
    EXPECT_EQ(Material::with(std::numeric_limits<std::uint64_t>::max(), 0), ~Material::kMask);
}

TEST(UtilityBitFieldTests, SortsByTheHighestFieldFirst)
{
    constexpr std::array kLayers = {RenderLayer::Background, RenderLayer::Opaque, RenderLayer::Overlay};
    constexpr std::array<std::uint64_t, 3> kMaterials = {0, 1, 0xFFFFFF};
    constexpr std::array<std::uint64_t, 3> kDepths = {0, 7, kLargestDepth};

    std::vector<std::tuple<RenderLayer, std::uint64_t, std::uint64_t>> draws;
    for (const RenderLayer layer : kLayers)
        for (const std::uint64_t material : kMaterials)
            for (const std::uint64_t depth : kDepths)
                draws.emplace_back(layer, material, depth);
    for (const auto& [layer, material, depth] : draws)
        for (const auto& [otherLayer, otherMaterial, otherDepth] : draws)
            EXPECT_EQ(keyOf(layer, material, depth) < keyOf(otherLayer, otherMaterial, otherDepth),
                      std::tuple(layer, material, depth) < std::tuple(otherLayer, otherMaterial, otherDepth));
}

TEST(UtilityBitFieldTests, HoldsABoolTheWholeIntegerAndTheLastBit)
{
    std::uint32_t id = 0;
    id = Index::with(id, Index::kMax);
    id = Generation::with(id, Generation::kMax);
    id = Alive::with(id, true);
    EXPECT_EQ(id, 0xFFFFFFFFU);
    EXPECT_TRUE(Alive::get(id));
    EXPECT_EQ(Alive::with(id, false), 0x7FFFFFFFU);
    EXPECT_EQ(Generation::get(Alive::with(id, false)), Generation::kMax);

    EXPECT_EQ(Whole::get(0xBEEF), 0xBEEF);
    EXPECT_EQ(Whole::with(0, 0xBEEF), 0xBEEF);
}

TEST(UtilityBitFieldTests, TellsWhetherAValueFits)
{
    EXPECT_TRUE(Depth::fits(0));
    EXPECT_TRUE(Depth::fits(kLargestDepth));
    EXPECT_FALSE(Depth::fits(kLargestDepth + 1));
    EXPECT_FALSE(Depth::fits(std::numeric_limits<std::uint64_t>::max()));
    EXPECT_TRUE(Generation::fits(0x7FF));
    EXPECT_FALSE(Generation::fits(0x800));
    EXPECT_TRUE(Alive::fits(true));
    EXPECT_TRUE(Whole::fits(std::numeric_limits<std::uint16_t>::max()));
}

TEST(UtilityBitFieldTests, ReadsAnEnumValueWithoutAName)
{
    constexpr std::uint64_t kUnnamed = 200;

    const RenderLayer layer = Layer::get(kUnnamed << Layer::kOffset);   // from a file or the network
    EXPECT_EQ(static_cast<std::uint8_t>(layer), kUnnamed);
    EXPECT_GT(layer, RenderLayer::Overlay);
}

TEST(UtilityBitFieldTests, AValueThatDoesNotFitIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(static_cast<void>(Depth::with(0, kLargestDepth + 1)), "does not fit");
    EXPECT_DEATH(static_cast<void>(Generation::with(0, 0x800)), "does not fit");
}

TEST(UtilityBitFieldTests, WithoutAssertsAValueThatDoesNotFitLeavesTheOtherFields)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() is enabled in this build";
    const std::uint64_t key = Depth::with(keyOf(RenderLayer::Overlay, 0, 0), kLargestDepth + 2);
    EXPECT_EQ(Depth::get(key), 1U);       // the low 24 bits of 0x1000001
    EXPECT_EQ(Material::get(key), 0U);    // its bit 24 did not spill
    EXPECT_EQ(Layer::get(key), RenderLayer::Overlay);

    const std::uint32_t id = Generation::with(0, 0x800);
    EXPECT_EQ(Generation::get(id), 0U);
    EXPECT_FALSE(Alive::get(id));
}
