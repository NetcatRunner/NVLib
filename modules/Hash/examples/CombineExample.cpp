/// @file
/// @brief Using a type with several fields as a key, and combining hashes, with NVLib::Hash.

#include <NVLib/Hash/Combine.hpp>
#include <NVLib/Hash/Fnv1a.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <print>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Hash = NVLib::Hash;
using NVLib::Hash::Literals::operator""_hash;

namespace {

    /// A tile of a game world.
    struct Tile final {
        int x = 0;
        int y = 0;

        bool operator==(const Tile&) const = default;
    };

    /// A recipe: a list, and a number.
    struct Recipe final {
        std::vector<std::string> ingredients;
        int portions = 0;

        bool operator==(const Recipe&) const = default;
    };

}

template <>
struct std::hash<Tile> {
    std::size_t operator()(const Tile& tile) const noexcept { return Hash::hashValues(tile.x, tile.y); }
};

template <>
struct std::hash<Recipe> {
    std::size_t operator()(const Recipe& recipe) const noexcept { return Hash::hashValues(Hash::hashRange(recipe.ingredients), recipe.portions); }
};

int main()
{
    // A key of two fields: the order counts, so {1, 2} and {2, 1} are two tiles.
    const std::unordered_map<Tile, std::string_view> world = {{{.x = 1, .y = 2}, "grass"}, {{.x = 2, .y = 1}, "water"}};
    for (const Tile tile : {Tile{.x = 1, .y = 2}, Tile{.x = 2, .y = 1}, Tile{.x = 0, .y = 0}}) {
        const auto found = world.find(tile);
        std::println("{}", found != world.end() ? found->second : "nothing");   // grass, water, nothing
    }

    // A key that holds a list.
    const std::unordered_map<Recipe, std::string_view> menu = {{{.ingredients = {"flour", "milk", "eggs"}, .portions = 4}, "pancakes"}};
    std::println("{}", menu.contains({.ingredients = {"flour", "milk", "eggs"}, .portions = 4}));   // true
    std::println("{}", menu.contains({.ingredients = {"flour", "milk"}, .portions = 4}));           // false

    // A hash to store, the same on every platform: stable hashes and integers, without std::hash.
    constexpr std::uint64_t kSprite = Hash::hashCombine("hero.png"_hash, 3);
    std::println("{:#018x}", kSprite);   // 0x5b9da3581e9e6575

    // The seed of each chunk of a world: neighbours get unrelated seeds.
    constexpr std::uint64_t kWorldSeed = 42;
    for (const std::uint64_t chunk : {0U, 1U})
        std::println("{:#018x}", Hash::mix(kWorldSeed + chunk));   // 0xa759ea27d4727622, then 0x4f0a61d9c798d8ca

    return EXIT_SUCCESS;
}
