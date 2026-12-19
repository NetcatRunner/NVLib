/// @file
/// @brief Packing a sort key and an identifier into one integer, with NVLib::Utility.

#include <NVLib/Utility/BitField.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <print>
#include <string_view>

namespace Utility = NVLib::Utility;

namespace {

    enum class RenderLayer : std::uint8_t { Background, Opaque, Transparent };

    // The sort key of a draw: one integer comparison orders by layer, then material, then depth.
    constexpr unsigned kDepthBits = 24;
    constexpr unsigned kMaterialBits = 24;
    constexpr unsigned kLayerBits = 8;
    using Depth = Utility::BitField<std::uint64_t, 0, kDepthBits>;
    using Material = Utility::BitField<std::uint64_t, Depth::kEnd, kMaterialBits>;
    using Layer = Utility::BitField<std::uint64_t, Material::kEnd, kLayerBits, RenderLayer>;
    static_assert((Depth::kMask & Material::kMask) == 0 && (Material::kMask & Layer::kMask) == 0);   // no field overlaps another

    struct Draw final {
        std::string_view name;
        RenderLayer layer{};
        std::uint64_t material = 0;
        std::uint64_t depth = 0;
    };

    constexpr std::uint64_t keyOf(const Draw& draw)
    {
        return Layer::with(Material::with(Depth::with(0, draw.depth), draw.material), draw.layer);
    }

    // An entity identifier: an index and a generation, sent over the network as one integer.
    constexpr unsigned kIndexBits = 24;
    constexpr unsigned kGenerationBits = 8;
    using Index = Utility::BitField<std::uint32_t, 0, kIndexBits>;
    using Generation = Utility::BitField<std::uint32_t, Index::kEnd, kGenerationBits>;

}

int main()
{
    std::array draws = {Draw{.name = "window", .layer = RenderLayer::Transparent, .material = 2, .depth = 1},
                        Draw{.name = "sky", .layer = RenderLayer::Background, .material = 3, .depth = 4},
                        Draw{.name = "far wall", .layer = RenderLayer::Opaque, .material = 1, .depth = 3},
                        Draw{.name = "near wall", .layer = RenderLayer::Opaque, .material = 1, .depth = 2}};
    std::ranges::sort(draws, {}, keyOf);
    for (const Draw& draw : draws)
        std::println("{}", draw.name);   // sky, near wall, far wall, window

    // Reading a field back.
    std::println("{}", Material::get(keyOf(draws.back())));   // 2

    // An identifier: the generation tells a new entity from an old one at the same index.
    constexpr std::uint32_t kIndex = 42;
    constexpr std::uint32_t kGeneration = 3;
    constexpr std::uint32_t kId = Generation::with(Index::with(0, kIndex), kGeneration);
    std::println("{:#010x}: index {}, generation {}", kId, Index::get(kId), Generation::get(kId));   // 0x0300002a: index 42, generation 3

    // External input is checked before it is written.
    constexpr std::uint32_t kReceived = 300;
    std::println("{}", Generation::fits(kReceived));   // false

    return EXIT_SUCCESS;
}
